#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <deque>
#include <fstream>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace IUI::PatchFiles {
inline std::string Utf8(const std::filesystem::path& path)
{
    const auto text=path.generic_u8string();
    return {text.begin(),text.end()};
}
inline std::string MovieName(std::string_view url)
{
    const auto separator=url.find_last_of("/\\");
    auto name=url.substr(separator==url.npos ? 0 : separator+1);
    name = name.substr(0, name.rfind('.'));
    if (name.empty() || name.ends_with('.') || name.ends_with(' ') ||
        name.find_first_of(":<>|\"?*") != name.npos) return {};
    return std::string(name);
}
inline std::filesystem::path MovieDirectory(std::string_view url)
{
    const std::filesystem::path root("Data/Interface");
    std::string_view directorySuffix;
    bool foundInterface{};
    bool foundDataInterface{};
    bool afterData{};
    for (auto separator = url.find_first_of("/\\"); separator != url.npos;
        separator = url.find_first_of("/\\")) {
        const auto part = url.substr(0, separator);
        url.remove_prefix(separator + 1);
        if (part.empty() || part == ".") continue;
        const auto equals = [&](std::string_view lower) {
            return std::ranges::equal(part, lower, [](char a, char b) {
                return (a >= 'A' && a <= 'Z' ? a + ('a' - 'A') : a) == b;
            });
        };
        if (equals("interface") && (!foundInterface || (afterData && !foundDataInterface))) {
            directorySuffix = url;
            foundInterface = true;
            foundDataInterface = afterData;
        }
        afterData = equals("data");
    }

    auto directory = root;
    for (auto separator = directorySuffix.find_first_of("/\\"); separator != directorySuffix.npos;
        separator = directorySuffix.find_first_of("/\\")) {
        const auto part = directorySuffix.substr(0, separator);
        directorySuffix.remove_prefix(separator + 1);
        if (part.empty() || part == ".") continue;
        if (part.ends_with('.') || part.ends_with(' ') || part.find_first_of(":<>|\"?*") != part.npos)
            return root;
        directory /= std::u8string(part.begin(), part.end());
    }
    return directory;
}
inline bool IsSwf(const std::filesystem::path& path)
{
    auto extension=Utf8(path.extension());
    for (auto& c:extension) if (c>='A' && c<='Z') c+= 'a'-'A';
    return extension==".swf";
}
inline std::uint32_t ReadU32(const unsigned char* bytes)
{
    return static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8) | (static_cast<std::uint32_t>(bytes[2]) << 16) |
        (static_cast<std::uint32_t>(bytes[3]) << 24);
}
inline bool ValidMovieHeader(std::span<const unsigned char> bytes, std::uintmax_t fileSize)
{
    if (bytes.size() < 8 || bytes.size() > fileSize) return false;
    const std::string_view magic(reinterpret_cast<const char*>(bytes.data()), 3);
    const auto length = ReadU32(bytes.data() + 4);
    if (!bytes[3] || length <= 8 || fileSize <= 8) return false;
    if (magic == "GFX") return fileSize >= length;
    if (magic == "CFX") return fileSize >= 14;
    // The movie header, shortest frame rectangle, frame fields and End tag need at least 15 bytes.
    if (length < 15) return false;
    if (magic == "FWS") return fileSize >= length;
    if (magic == "CWS") {
        if (bytes[3] < 6 || bytes.size() < 10 || fileSize < 14) return false;
        const auto cmf = bytes[8];
        const auto flg = bytes[9];
        return (cmf & 0x0f) == 8 && (cmf >> 4) <= 7 && (flg & 0x20) == 0 &&
            (cmf * 256 + flg) % 31 == 0;
    }
    if (magic != "ZWS" || bytes[3] < 13 || bytes.size() < 17 || fileSize < 22 || bytes[12] >= 225)
        return false;
    const auto compressedLength = ReadU32(bytes.data() + 8);
    // Writers disagree on whether the count includes the five LZMA property bytes.
    return compressedLength >= 5 && compressedLength <= fileSize - 12;
}
inline bool HasMovieHeader(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary | std::ios::ate);
    const std::streamoff size = stream.tellg();
    if (size <= 8) return false;
    std::array<unsigned char, 17> bytes{};
    const auto prefix = std::min(static_cast<std::uintmax_t>(size), static_cast<std::uintmax_t>(bytes.size()));
    stream.seekg(0);
    return stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(prefix)) &&
        ValidMovieHeader(std::span(bytes).first(static_cast<std::size_t>(prefix)), static_cast<std::uintmax_t>(size));
}
inline std::string MemberPath(const std::filesystem::path& root,const std::filesystem::path& file)
{
    const auto relative=file.lexically_relative(root);
    if (relative.empty() || !IsSwf(relative)) return {};
    for (const auto& part:relative) if (part=="..") return {};
    auto path=relative; path.replace_extension();
    auto name=Utf8(path);
    std::replace(name.begin(),name.end(),'/','.');
    if (name.starts_with("_root.")) name.erase(0, 6);
    if (name.empty() || name == "_root" || name.starts_with('.') || name.ends_with('.') ||
        name.find("..") != name.npos) return {};
    return name;
}
inline std::string MemberName(std::string_view path)
{
    const auto dot=path.rfind('.');
    return std::string(path.substr(dot==path.npos ? 0 : dot+1));
}
inline std::string ParentName(std::string_view path)
{
    const auto dot=path.rfind('.');
    return dot==path.npos ? "_root" : std::string(path.substr(0,dot));
}
template<class File,class Error>
void Visit(const std::filesystem::path& root,File&& file,Error&& report)
{
    struct Ancestor {
        std::filesystem::path canonical;
        std::shared_ptr<const Ancestor> parent;
    };
    struct Entry {
        std::filesystem::path path;
        std::filesystem::file_status status;
        std::shared_ptr<const Ancestor> ancestors;
    };
    std::error_code error;
    const auto rootStatus = std::filesystem::status(root, error);
    if (error) { report(error); return; }
    if (std::filesystem::is_regular_file(rootStatus) && IsSwf(root)) { file(root); return; }
    if (!std::filesystem::is_directory(rootStatus)) return;
    std::deque<Entry> pending;
    pending.push_back({root, rootStatus, {}});
    while (!pending.empty()) {
        auto entry=std::move(pending.front()); pending.pop_front();
        if (std::filesystem::is_directory(entry.status)) {
            auto canonical=std::filesystem::weakly_canonical(entry.path,error);
            if (error) { report(error); continue; }
            auto* ancestor = entry.ancestors.get();
            while (ancestor && ancestor->canonical != canonical) ancestor = ancestor->parent.get();
            if (ancestor) {
                report(std::make_error_code(std::errc::too_many_symbolic_link_levels)); continue;
            }
            auto chain = std::make_shared<const Ancestor>(std::move(canonical), std::move(entry.ancestors));
            std::filesystem::directory_iterator it(entry.path,std::filesystem::directory_options::skip_permission_denied,error),end;
            if (error) { report(error); continue; }
            std::vector<Entry> children;
            while (it!=end) {
                const auto status = it->status(error);
                if (error) {
                    report(error);
                } else if (std::filesystem::is_directory(status) ||
                    (std::filesystem::is_regular_file(status) && IsSwf(it->path()))) {
                    children.push_back({it->path(), status, chain});
                }
                it.increment(error);
                if (error) { report(error); break; }
            }
            // Preserve a deterministic order within the same directory.
            std::ranges::sort(children, {}, &Entry::path);
            for (auto& child : children) pending.push_back(std::move(child));
        } else {
            file(std::move(entry.path));
        }
    }
}

struct Patch
{
    std::filesystem::path file;
    std::string target;
    std::size_t depth;
};

template<class Error>
std::vector<Patch> Collect(const std::filesystem::path& root, Error&& report)
{
    std::vector<Patch> patches;
    Visit(root, [&](std::filesystem::path file) {
        auto target = MemberPath(root, file);
        if (target.empty()) return;
        const auto depth = static_cast<std::size_t>(std::ranges::count(target, '.'));
        patches.push_back({std::move(file), std::move(target), depth});
    }, report);
    // Dots in file or directory names can add levels to the ActionScript path.
    // Keep discovery order for targets with the same depth.
    if (!std::ranges::is_sorted(patches, {}, &Patch::depth))
        std::ranges::stable_sort(patches, {}, &Patch::depth);
    return patches;
}
}
