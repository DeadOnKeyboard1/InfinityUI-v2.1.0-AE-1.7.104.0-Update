#pragma once

#include <charconv>
#include <optional>
#include <string>
#include <string_view>

#include "ValuePolicy.h"

namespace IUI::SettingsFile {
inline constexpr std::size_t MaxSize = 64 * 1024;

inline std::string_view Trim(std::string_view text)
{
    const auto first = text.find_first_not_of(" \t\r");
    if (first == text.npos) return {};
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

inline bool Matches(std::string_view input, std::string_view lower)
{
    if (input.size() != lower.size()) return false;
    for (std::size_t i = 0; i < input.size(); ++i) {
        const char c = input[i];
        if ((c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c) != lower[i]) return false;
    }
    return true;
}

inline std::optional<unsigned> LogLevel(std::string_view bytes, unsigned off)
{
    if (bytes.size() > MaxSize || bytes.empty()) return std::nullopt;
    std::string decoded;
    const bool littleEndian = bytes.starts_with("\xFF\xFE");
    if (littleEndian || bytes.starts_with("\xFE\xFF")) {
        if (bytes.size() % 2 != 0) return std::nullopt;
        bytes.remove_prefix(2);
        decoded.reserve(bytes.size() / 2);
        const std::size_t low = littleEndian ? 0 : 1;
        for (std::size_t i = 0; i < bytes.size(); i += 2) {
            // Only the ASCII section, key and numeric value participate in parsing.
            const auto code = static_cast<unsigned char>(bytes[i + low]);
            decoded.push_back(bytes[i + 1 - low] == 0 && code <= 0x7f ? static_cast<char>(code) : '\x7f');
        }
        bytes = decoded;
    } else if (bytes.starts_with("\xEF\xBB\xBF")) {
        bytes.remove_prefix(3);
    }
    bool debug{};
    std::optional<unsigned> result;
    while (!bytes.empty()) {
        const auto end = bytes.find_first_of("\r\n");
        auto line = bytes.substr(0, end);
        bytes.remove_prefix(end == bytes.npos ? bytes.size() : end + 1);
        line = Trim(line.substr(0, line.find_first_of(";#")));
        if (line.starts_with('[')) {
            debug = line.ends_with(']') && Matches(Trim(line.substr(1, line.size() - 2)), "debug");
            continue;
        }
        const auto equals = line.find('=');
        if (!debug || equals == line.npos || !Matches(Trim(line.substr(0, equals)), "uloglevel")) continue;
        auto value = Trim(line.substr(equals + 1));
        if (value.starts_with('+')) value.remove_prefix(1);
        result.reset();
        if (value.empty()) continue;
        unsigned level{};
        const auto [tail, error] = std::from_chars(value.data(), value.data() + value.size(), level);
        if (error == std::errc{} && tail == value.data() + value.size() && ValidLogLevel(level, off))
            result = level;
    }
    return result;
}
}
