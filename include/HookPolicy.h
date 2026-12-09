#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <span>

namespace hooks::policy {
struct Sites { std::size_t advance, invoke; };
constexpr Sites Offsets(bool se) { return se ? Sites{0x39B, 0x3C2} : Sites{0x399, 0x3C0}; }
inline constexpr std::size_t AdvanceSize = 6;
inline constexpr std::size_t InvokeSize = 5;
inline constexpr std::size_t BranchSpan = Offsets(false).invoke - Offsets(false).advance + InvokeSize;
static_assert(BranchSpan == Offsets(true).invoke - Offsets(true).advance + InvokeSize);

constexpr std::optional<std::int32_t> Displacement(std::uintptr_t next, std::uintptr_t target)
{
    constexpr auto maxForward = static_cast<std::uintptr_t>((std::numeric_limits<std::int32_t>::max)());
    if (target >= next) {
        const auto distance = target - next;
        if (distance <= maxForward) return static_cast<std::int32_t>(distance);
    } else {
        const auto distance = next - target;
        if (distance <= maxForward) return -static_cast<std::int32_t>(distance);
        if (distance == maxForward + 1) return (std::numeric_limits<std::int32_t>::min)();
    }
    return std::nullopt;
}

inline std::optional<std::array<std::uint8_t, BranchSpan>> BuildBranches(
    const std::array<std::uint8_t, BranchSpan>& original, std::uintptr_t source,
    std::uintptr_t advanceSlot, std::uintptr_t invokeStub)
{
    if (source > (std::numeric_limits<std::uintptr_t>::max)() - BranchSpan) return std::nullopt;
    const auto advance = Displacement(source + AdvanceSize, advanceSlot);
    const auto invoke = Displacement(source + BranchSpan, invokeStub);
    if (!advance || !invoke) return std::nullopt;
    auto patched = original;
    patched[0] = 0xff;
    patched[1] = 0x25;
    std::memcpy(patched.data() + 2, &*advance, sizeof(*advance));
    const auto invokeIndex = BranchSpan - InvokeSize;
    patched[invokeIndex] = 0xe9;
    std::memcpy(patched.data() + invokeIndex + 1, &*invoke, sizeof(*invoke));
    return patched;
}

constexpr bool Contains(std::uintptr_t base, std::size_t size, std::uintptr_t address, std::size_t length)
{
    return address>=base && address-base<=size && length<=size-(address-base);
}
inline bool Matches(std::span<const std::uint8_t> data, std::size_t offset, std::span<const std::uint8_t> expected)
{
    return offset<=data.size() && expected.size()<=data.size()-offset &&
        std::equal(expected.begin(),expected.end(),data.begin()+offset);
}
inline bool Valid(std::span<const std::uint8_t> code, Sites sites)
{
    constexpr std::array<std::uint8_t,6> advance{0xff,0x90,0x28,0x01,0,0};
    constexpr std::array<std::uint8_t,3> receiver{0x48,0x8b,0xcb}, zeroFloat{0x0f,0x57,0xc9}, seFloat{0x0f,0x28,0xce}, zeroFormat{0x45,0x33,0xc0};
    constexpr std::array<std::uint8_t,3> loadName{0x48,0x8d,0x15};
    constexpr std::array<std::uint8_t,7> loadMenu{0x48,0x8b,0xbd,0x58,0x01,0,0};
    constexpr std::array<std::uint8_t,4> saveMenu{0x48,0x89,0x50,0x10};
    constexpr std::array<std::uint8_t,7> frameBase{0x48,0x8d,0xa8,0xb8,0xfe,0xff,0xff};
    const auto containsInPrologue = [code](auto& instruction, std::size_t end) {
        return code.size() >= end && std::ranges::search(code.first(end), instruction).begin() != code.begin() + end;
    };
    return sites.advance>=6 && sites.invoke>=13 && sites.invoke<=code.size() && code.size()-sites.invoke>=5 &&
        Matches(code, 0x37d, loadMenu) && containsInPrologue(saveMenu, 0x10) && containsInPrologue(frameBase, 0x30) &&
        Matches(code,sites.advance,advance) && Matches(code,sites.advance-3,receiver) &&
        Matches(code,sites.advance-6,sites.advance==Offsets(true).advance ? seFloat : zeroFloat) && code[sites.invoke]==0xe8 &&
        Matches(code,sites.invoke-13,zeroFormat) && Matches(code,sites.invoke-10,loadName) &&
        Matches(code,sites.invoke-3,receiver);
}
}
