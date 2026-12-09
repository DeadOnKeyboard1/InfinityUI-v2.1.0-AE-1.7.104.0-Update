#pragma once
#include "FullAPI.h"
#include "GFxDisplayObject.h"
#include "GFxLoggers.h"
#include "PatchFiles.h"

namespace IUI {
class GFxMoviePatcher : protected GFxMemberLogger<logger::level::trace> {
public:
    GFxMoviePatcher(RE::IMenu*, RE::GFxMovieRoot*);
    int LoadInstancePatches();
    std::string_view MovieName() const { return movieRootFileBasename; }
private:
    std::optional<GFxDisplayObject> LoadClip(const std::string&, GFxDisplayObject&, const std::string&);
    void NotifyPatched(GFxDisplayObject&);
    std::optional<GFxDisplayObject> ReplaceInstance(const std::string&, GFxDisplayObject&, GFxDisplayObject&, const std::string&);
    void DiscardClip(GFxDisplayObject&, GFxDisplayObject&) noexcept;
    void AbortReplaceInstance(const std::string&, RE::GFxValue&, const std::string&) const;
    RE::IMenu* menu{};
    RE::GFxMovieRoot* movieRoot{};
    std::string movieRootFileBasename;
    std::filesystem::path movieRootFilePath{"Data/Interface"};
    std::filesystem::path startPath;
};
}
