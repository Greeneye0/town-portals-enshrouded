#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace portal::casting::hooks {
inline constexpr char inputPattern[] =
    "89 ?? 24 28 48 89 44 24 20 E8 ?? ?? ?? ?? 48 8B 9C 24 98 01 00 00";  // the saved register changed on 2026-12-01
inline constexpr uint32_t inputCallRva = 0x3b2303, inputTargetRva = 0x2477d0;
inline constexpr size_t inputCallOffset = 9;
// The pose adapter: the animation graph's call into its node evaluation (both ABIs unchanged by
// the 2026-11-02 and 2026-11-03 patches), the component lookup and the pose stack reader it uses.
inline constexpr char evaluatePattern[] =
    "48 8D 95 80 00 00 00 E8 ?? ?? ?? ?? 48 8B B5 80 00 00 00 48 C7 85 A0 00 00 00 00 00 00 00 80 BE 51 0F 00 00 00";
inline constexpr size_t evaluateCallOffset = 7;
inline constexpr uint32_t evaluateCallRva = 0x92f07a, evaluateTargetRva = 0x926dc0;
inline constexpr uint32_t componentRva = 0x9b2f20, stackRva = 0x937810;
using Read = void (*)(const void*, void*, size_t);

inline bool CallsTarget(const uint8_t* bytes, uintptr_t site, uintptr_t target) {
    int32_t displacement{};
    std::memcpy(&displacement, bytes + 1, sizeof(displacement));
    return bytes[0] == 0xe8 && int64_t(site) + 5 + displacement == int64_t(target);
}

// Always inspect the loader's original bytes. Live calls may already point to
// another mod's thunk, including on our first generation after a game restart.
inline bool CheckCall(Read read, const uint8_t* site, const uint8_t* target) {
    if (!read) return false;
    uint8_t bytes[5]{};
    read(site, bytes, sizeof(bytes));
    return CallsTarget(bytes, uintptr_t(site), uintptr_t(target));
}

inline bool CheckInputCall(Read read, const uint8_t* site, const uint8_t* target) {
    if (!read) return false;
    // mov [rsp+28h], reg (any register: r13 up to 11-04, rsi since the 2026-12-01 patch); mov [rsp+20h], rax
    constexpr uint8_t before[]{0x4c,0x89,0x6c,0x24,0x28,0x48,0x89,0x44,0x24,0x20};
    constexpr uint8_t after[]{0x48,0x8b,0x9c,0x24,0x98,0x01,0x00,0x00};
    uint8_t bytes[sizeof(before) + 5 + sizeof(after)]{};
    read(site - sizeof(before), bytes, sizeof(bytes));
    const bool store = (bytes[0] == 0x48 || bytes[0] == 0x4c) && bytes[1] == 0x89 && (bytes[2] & 0xc7) == 0x44 &&
                       bytes[3] == 0x24 && bytes[4] == 0x28;
    return store && std::memcmp(bytes + 5, before + 5, sizeof(before) - 5) == 0 &&
           std::memcmp(bytes + sizeof(before) + 5, after, sizeof(after)) == 0 &&
           CallsTarget(bytes + sizeof(before), uintptr_t(site), uintptr_t(target));
}
}
