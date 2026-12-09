#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstring>

namespace portal::build {
// Whether this process runs the game build a fixed layout was taken from: the same link
// time stamp, and the same image, or the same image with Steam's DRM wrapper (the trailing
// .bind section) stripped off, as Steamless does. Stripping leaves the code byte for byte
// the same and only shortens the image (the client's 0x2a3f000 to 0x2a05000, where .bind
// began), so a stripped exe passes when it has no .bind and is not larger.
inline bool Matches(uint32_t stamp, uint32_t size) {
    auto* exe = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(exe + reinterpret_cast<const IMAGE_DOS_HEADER*>(exe)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != stamp) return false;
    if (nt->OptionalHeader.SizeOfImage == size) return true;
    if (nt->OptionalHeader.SizeOfImage > size) return false;
    const auto* section = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (std::memcmp(section[i].Name, ".bind", 6) == 0) return false;
    return true;
}
constexpr uint32_t kClientStamp = 0x6b181721, kClientSize = 0x2a7c000;  // the 2026-12-09 build, Steam 27234833 (was 0x6b10442d / 0x2a7b000, the 12-03 hotfix)
constexpr uint32_t kServerStamp = 0x6b104429, kServerSize = 0x1dfc000;  // the 2026-12-03 server, Steam 27094742 (was 0x6aeb143e / 0x1dde000, the 11-04 server)
inline bool Client() { return Matches(kClientStamp, kClientSize); }
}
