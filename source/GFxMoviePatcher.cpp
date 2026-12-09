#include "GFxMoviePatcher.h"
#include "RE/G/GPtr.h"

namespace IUI {
GFxMoviePatcher::GFxMoviePatcher(RE::IMenu* a_menu, RE::GFxMovieRoot* a_movieRoot) :
    menu(a_menu), movieRoot(a_movieRoot)
{
    const auto definition=movieRoot ? movieRoot->GetMovieDef() : nullptr;
    const auto url=definition ? definition->GetFileURL() : nullptr;
    if (!url) return;
    movieRootFileBasename=PatchFiles::MovieName(url);
    if (movieRootFileBasename.empty()) return;
    movieRootFilePath=PatchFiles::MovieDirectory(url);
    startPath=std::filesystem::path("Data/Interface/InfinityUI")/
        std::u8string(movieRootFileBasename.begin(),movieRootFileBasename.end());
    logger::trace("Detected {} movie load",movieRootFileBasename);
}

int GFxMoviePatcher::LoadInstancePatches()
{
    if (!menu || !movieRoot || movieRootFileBasename.empty()) return 0;
    std::error_code error;
    if (!std::filesystem::is_directory(startPath,error)) {
        if (error && error!=std::errc::no_such_file_or_directory)
            logger::warn("Optional patch folder unavailable (system error {})",error.value());
        return 0;
    }
    int count{};
    API::DispatchMessage(API::StartLoadInstancesMessage{menu,movieRoot});
    try {
        const auto patches = PatchFiles::Collect(startPath, [](std::error_code err) {
            logger::warn("Optional patch traversal skipped an unavailable/cyclic path (system error {})",err.value());
        });
        std::unordered_set<std::string_view> loadedTargets;
        const auto load = [&](const PatchFiles::Patch& patch) {
            const auto& file = patch.file;
            const auto& instancePath = patch.target;
            if (loadedTargets.contains(instancePath)) {
                logger::warn("Duplicate patch target {} skipped", instancePath);
                return;
            }
            const auto parentPath=PatchFiles::ParentName(instancePath);
            RE::GFxValue parentValue;
            if (!movieRoot->GetVariable(&parentValue,parentPath.c_str())) return;
            const auto relative=PatchFiles::Utf8(file.lexically_relative(movieRootFilePath));
            const auto instanceName=PatchFiles::MemberName(instancePath);
            if (instanceName.empty() || relative.empty()) return;
            if (!parentValue.IsDisplayObject()) {
                AbortReplaceInstance(PatchFiles::MemberName(parentPath),parentValue,relative);
                return;
            }
            GFxDisplayObject parent(std::move(parentValue));
            RE::GFxValue member;
            const bool replace = parent.RE::GFxValue::GetMember(instanceName.c_str(), &member);
            if (replace && !member.IsDisplayObject()) {
                AbortReplaceInstance(instanceName,member,relative);
                return;
            }
            if (!PatchFiles::HasMovieHeader(file)) {
                logger::warn("Unreadable or invalid SWF header skipped: {}", PatchFiles::Utf8(file.filename()));
                return;
            }
            const auto target = loadedTargets.insert(instancePath).first;
            SKSE::stl::scope_exit retryFailedTarget{[&]() noexcept { loadedTargets.erase(target); }};
            GFxDisplayObject original(std::move(member));
            auto instance = replace ? ReplaceInstance(instanceName,original,parent,relative) :
                LoadClip(instanceName,parent,relative);
            if (!instance) return;
            retryFailedTarget.release();
            if (count < (std::numeric_limits<int>::max)()) ++count;
            NotifyPatched(*instance);
        };
        for (const auto& patch : patches) {
            try {
                load(patch);
            } catch (const std::exception& error) {
                logger::error("Scaleform patch failed for {}: {}", PatchFiles::Utf8(patch.file.filename()), error.what());
            } catch (...) {
                logger::error("Scaleform patch failed for {}", PatchFiles::Utf8(patch.file.filename()));
            }
        }
    } catch (const std::exception& error) {
        logger::error("Patch traversal stopped for {}: {}", movieRootFileBasename, error.what());
    } catch (...) {
        logger::error("Patch traversal stopped for {}", movieRootFileBasename);
    }
    API::DispatchMessage(API::FinishLoadInstancesMessage{menu,movieRoot,count});
    return count;
}

std::optional<GFxDisplayObject> GFxMoviePatcher::LoadClip(const std::string& name, GFxDisplayObject& parent,
    const std::string& path)
{
    const auto depth=parent.GetNextHighestDepth();
    if (!depth) return std::nullopt;
    auto instance=parent.CreateEmptyMovieClip(name.c_str(),*depth);
    if (!instance.IsDisplayObject()) {
        logger::warn("Movie clip creation failed for {}",name);
        return std::nullopt;
    }
    // Scaleform can replace the display handle when the loaded SWF takes over.
    GFxDisplayObject active{RE::GFxValue{}};
    auto* pending = &instance;
    SKSE::stl::scope_exit rollback{[&]() noexcept { DiscardClip(*pending, parent); }};
    const RE::GPtr<RE::GFxMovieDefImpl> placeholderDefinition(instance.GetMovieDefinition());
    if (!instance.LoadMovie(path.c_str())) {
        logger::warn("Movie clip load failed for {}",name);
        return std::nullopt;
    }
    movieRoot->Advance(0);
    active = GFxDisplayObject{parent.GetMember(name.c_str())};
    const auto nameValue = active.GetMember("_name");
    const char* activeName = nameValue.IsString() ? nameValue.GetString() : nullptr;
    auto* loadedDefinition = active.GetMovieDefinition();
    const bool isRequestedClip = activeName && activeName == name && active.GetDepth() == depth;
    if (isRequestedClip) pending = &active;
    if (!isRequestedClip || !loadedDefinition || loadedDefinition == placeholderDefinition.get() ||
        loadedDefinition == movieRoot->GetMovieDef()) {
        logger::warn("Scaleform did not finish loading movie clip {}", name);
        return std::nullopt;
    }
    rollback.release();
    return active;
}

void GFxMoviePatcher::DiscardClip(GFxDisplayObject& instance, GFxDisplayObject& parent) noexcept
{
    if (!instance.IsAttached()) return;
    try {
        const auto depth = instance.GetDepth();
        if (depth && *depth < 0) {
            const auto freeDepth = parent.GetNextHighestDepth();
            if (freeDepth) instance.SwapDepths(*freeDepth);
        }
    } catch (...) {
        logger::error("Scaleform failed to move a discarded clip to a removable depth");
    }
    try {
        if (!instance.UnloadMovie()) logger::warn("Scaleform refused to unload a discarded clip");
    } catch (...) {
        logger::error("Scaleform failed to unload a discarded clip");
    }
    try {
        if (!instance.RemoveMovieClip()) logger::warn("Scaleform refused to remove a discarded clip");
        movieRoot->Advance(0);
    } catch (...) {
        logger::error("Scaleform failed to remove a discarded clip");
    }
}

void GFxMoviePatcher::NotifyPatched(GFxDisplayObject& instance)
{
    try {
        LogMembersOf(instance);
    } catch (...) {
        logger::warn("Could not log the patched Scaleform clip");
    }
    const auto [definition,sprite]=instance.GetDefs();
    const RE::GPtr<RE::GFxMovieDefImpl> movieLifetime(definition);
    const RE::GPtr<RE::GFxSpriteDef> spriteLifetime(sprite);
    API::DispatchMessage(API::PostPatchInstanceMessage{menu,movieRoot,instance,movieLifetime.get(),spriteLifetime.get()});
}

std::optional<GFxDisplayObject> GFxMoviePatcher::ReplaceInstance(const std::string& name,GFxDisplayObject& original,
    GFxDisplayObject& parent,const std::string& path)
{
    {
        RE::GFxValue listenerValue(original);
        API::DispatchMessage(API::PreReplaceInstanceMessage{menu,movieRoot,listenerValue});
    }
    SKSE::stl::scope_exit abort{[&]() noexcept {
        try {
            AbortReplaceInstance(name, original, path);
        } catch (...) {
            logger::error("Could not report the failed replacement of {}", name);
        }
    }};
    LogMembersOf(original);
    const auto backupName = "__InfinityUI_Original_" + name;
    const auto nameValue = original.GetMember("_name");
    const auto* originalName = nameValue.IsString() ? nameValue.GetString() : nullptr;
    const auto originalDepth = original.GetDepth();
    if (!originalName || !*originalName || !originalDepth || !original.IsAttached() ||
        parent.GetMember(name.c_str()) != original || parent.HasMember(backupName.c_str())) {
        return std::nullopt;
    }
    const std::string savedName(originalName);
    std::optional<GFxDisplayObject> instance;
    bool depthTouched{};
    SKSE::stl::scope_exit rollback{[&]() noexcept {
        if (!original.IsAttached()) {
            logger::warn("Original clip disappeared during replacement of {}", name);
            return;
        }
        if (depthTouched && instance && instance->IsAttached()) {
            try {
                if (instance->GetDepth() == originalDepth) original.SwapDepths(*instance);
            } catch (...) {
                logger::warn("Could not undo the clip depth swap for {}", name);
            }
        }
        if (instance) DiscardClip(*instance, parent);
        if (depthTouched) {
            try {
                if (original.GetDepth() != originalDepth &&
                    (!original.SwapDepths(*originalDepth) || original.GetDepth() != originalDepth))
                    logger::error("Could not restore the original depth of {}", name);
            } catch (...) {
                logger::error("Could not restore the original depth of {}", name);
            }
        }
        try {
            if (!original.SetMember("_name", savedName.c_str()) || parent.GetMember(savedName.c_str()) != original)
                logger::error("Could not restore the original name of {}", name);
        } catch (...) {
            logger::error("Could not restore the original name of {}", name);
        }
    }};
    if (!original.SetMember("_name", backupName.c_str()) || parent.GetMember(backupName.c_str()) != original) {
        return std::nullopt;
    }
    instance = LoadClip(name, parent, path);
    const auto depth = instance ? instance->GetDepth() : std::nullopt;
    if (!depth || *depth < 0 || depth == originalDepth || !original.IsAttached() ||
        original.GetDepth() != originalDepth || parent.GetMember(backupName.c_str()) != original) return std::nullopt;
    depthTouched = true;
    // Keep the new clip at the original stacking depth and remove the old one at the dynamic depth.
    if (!original.SwapDepths(*instance) || original.GetDepth() != depth ||
        instance->GetDepth() != originalDepth || !original.RemoveMovieClip())
        return std::nullopt;
    if (original.IsAttached()) {
        try {
            movieRoot->Advance(0);
        } catch (...) {
            if (original.IsAttached()) throw;
        }
        if (original.IsAttached()) return std::nullopt;
    }
    if (!instance->IsAttached() || parent.GetMember(name.c_str()) != *instance) return std::nullopt;
    rollback.release();
    abort.release();
    return instance;
}

void GFxMoviePatcher::AbortReplaceInstance(const std::string& name,RE::GFxValue& value,const std::string& path) const
{
    logger::warn("Could not replace {} with {}",name,path);
    API::DispatchMessage(API::AbortPatchInstanceMessage{menu,movieRoot,value});
}
}
