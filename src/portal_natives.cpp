#define WIN32_LEAN_AND_MEAN
#include "kiln_controls.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
#include "layout_table.h"
#include "portal_build.h"
#include "portal_natives.h"
#include "portal_natives_table.h"

namespace portal::natives {
namespace {
struct Entry {
    const char* name;
    const char* signature;
    uint32_t offset;
    bool follow;
    uint32_t key; // the address in the reference build; 0 for a layout guard
    uint8_t* found;
};
#define PORTAL_NATIVE_ENTRY(name, signature, offset, follow, key) {#name, signature, offset, follow != 0, key, nullptr},
Entry g_entries[] = {PORTAL_NATIVE_TABLE(PORTAL_NATIVE_ENTRY)};
#undef PORTAL_NATIVE_ENTRY
bool g_renderReady = false, g_tripped = false, g_armed = false;
FILETIME g_armedAt{};

std::vector<int> Parse(const char* text) {
    std::vector<int> bytes;
    for (const char* p = text; *p;) {
        while (*p == ' ') ++p;
        if (!*p) break;
        if (p[0] == '?') { bytes.push_back(-1); p += 2; continue; }
        char hex[3]{p[0], p[1], 0};
        bytes.push_back(static_cast<int>(std::strtoul(hex, nullptr, 16)));
        p += 2;
    }
    return bytes;
}

bool TextSection(uint8_t*& start, size_t& size) {
    auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(exe + reinterpret_cast<IMAGE_DOS_HEADER*>(exe)->e_lfanew);
    auto* section = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (std::memcmp(section[i].Name, ".text", 6) == 0) {
            start = exe + section[i].VirtualAddress;
            size = section[i].Misc.VirtualSize;
            return true;
        }
    }
    return false;
}

// The crash guard's file, beside the mod's ini: "<stamp> running" until the session has played a while,
// "<stamp> ok" after.
std::wstring GuardPath() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (auto* slash = wcsrchr(path, L'\\')) slash[1] = 0;
    return kiln_controls::saves+L"untested-build.txt";
}
uint32_t Stamp() {
    auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    return reinterpret_cast<IMAGE_NT_HEADERS64*>(exe + reinterpret_cast<IMAGE_DOS_HEADER*>(exe)->e_lfanew)->FileHeader.TimeDateStamp;
}
void WriteGuard(const char* state) {
    if (FILE* f = _wfopen(GuardPath().c_str(), L"wb")) {
        std::fprintf(f, "%08x %s\n", Stamp(), state);
        std::fclose(f);
    }
}
bool KnownBuild() {
#ifdef TOWN_PORTAL_DEV
    // Dev builds can act as if the game had been patched: greeneye\town-portal\pretend-untested.txt
    std::wstring pretend = GuardPath();
    pretend.replace(pretend.rfind(L"untested-build.txt"), 18, L"pretend-untested.txt");
    if (GetFileAttributesW(pretend.c_str()) != INVALID_FILE_ATTRIBUTES) return false;
#endif
    return build::Client();
}
void CheckCrashGuard(const GreeneyeHost* host) {
    if (KnownBuild()) return; // the build this version was made for
    char line[64]{};
    if (FILE* f = _wfopen(GuardPath().c_str(), L"rb")) {
        std::fread(line, 1, sizeof(line) - 1, f);
        std::fclose(f);
    }
    char stamp[16];
    std::snprintf(stamp, sizeof(stamp), "%08x ", Stamp());
    const bool same = std::strncmp(line, stamp, 9) == 0;
    if (same && std::strstr(line, "ok")) return;
    // A generation after the first is a reload, not a new session.
    if (same && std::strstr(line, "running") && host->generation <= 1) {
        g_tripped = true;
        host->log("Town Portal: the last session on this untested game build crashed or was cut off (it never closed normally or played 2 minutes), so the native features stay off on it; delete greeneye\\town-portal\\untested-build.txt to try again");
        return;
    }
    WriteGuard("running");
    g_armed = true;
    GetSystemTimeAsFileTime(&g_armedAt);
}

// Whether the game wrote a crash dump (a folder in <game>\crash_dumps) since this session armed the guard.
bool CrashDumpSinceArmed() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (auto* slash = wcsrchr(path, L'\\')) slash[1] = 0;
    const std::wstring pattern = std::wstring(path) + L"crash_dumps\\*";
    WIN32_FIND_DATAW data{};
    HANDLE find = FindFirstFileW(pattern.c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) return false;
    bool newer = false;
    do {
        if (data.cFileName[0] == L'.') continue;
        if (CompareFileTime(&data.ftCreationTime, &g_armedAt) >= 0 || CompareFileTime(&data.ftLastWriteTime, &g_armedAt) >= 0) newer = true;
    } while (!newer && FindNextFileW(find, &data));
    FindClose(find);
    return newer;
}

// The layout's signatures, found in one pass over the code as it was before any hook (a signature that is not there
// as it is goes to the loader's find, which also looks behind other mods' hooks).
std::unordered_map<std::string, uint8_t*> g_scanned;
std::vector<std::string> g_wanted;
const GreeneyeHost* g_scanHost = nullptr;

void Prescan(const GreeneyeHost* host) {
    g_scanned.clear();
    uint8_t* text{};
    size_t size{};
    if (g_wanted.empty() || !TextSection(text, size)) return;
    std::vector<uint8_t> code(size);
    host->read(text, code.data(), size);
    const size_t count = g_wanted.size();
    std::vector<std::vector<int>> patterns(count);
    std::vector<uint32_t> bucket[256];
    size_t longest = 0;
    for (size_t i = 0; i < count; ++i) {
        patterns[i] = Parse(g_wanted[i].c_str());
        if (patterns[i].empty() || patterns[i][0] < 0) continue; // the loader's find answers these
        bucket[patterns[i][0]].push_back(static_cast<uint32_t>(i));
        if (patterns[i].size() > longest) longest = patterns[i].size();
    }
    std::vector<const uint8_t*> hit(count, nullptr);
    std::vector<uint8_t> hits(count, 0);
    for (size_t at = 0; at + longest <= size; ++at) {
        for (uint32_t i : bucket[code[at]]) {
            const auto& pattern = patterns[i];
            size_t k = 1;
            while (k < pattern.size() && (pattern[k] < 0 || code[at + k] == pattern[k])) ++k;
            if (k == pattern.size()) {
                hit[i] = code.data() + at;
                if (hits[i] < 2) ++hits[i];
            }
        }
    }
    for (size_t i = 0; i < count; ++i) {
        if (patterns[i].empty() || patterns[i][0] < 0) continue;
        g_scanned[g_wanted[i]] = hits[i] == 1 ? text + (hit[i] - code.data()) : hits[i] ? nullptr : host->find(g_wanted[i].c_str(), nullptr);
    }
}

layout::Source Source(const GreeneyeHost* host) {
    g_scanHost = host;
    layout::Source s;
    s.base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(s.base + reinterpret_cast<IMAGE_DOS_HEADER*>(s.base)->e_lfanew);
    s.size = nt->OptionalHeader.SizeOfImage;
    s.find = [](const char* pattern) -> uint8_t* {
        if (auto it = g_scanned.find(pattern); it != g_scanned.end()) return it->second;
        return g_scanHost->find(pattern, nullptr);
    };
    s.read = [](const void* p, void* out, size_t n) { g_scanHost->read(p, out, n); };
    s.log = [](const char* line) { g_scanHost->log(line); };
    return s;
}
}

void ResolveLayout(const GreeneyeHost* host, bool server) {
    // A dry run lists the signatures the table asks for; one pass over the code finds them all; then the real run.
    {
        layout::Source dry = Source(host);
        dry.find = [](const char* pattern) -> uint8_t* { g_wanted.emplace_back(pattern); return nullptr; };
        dry.log = nullptr;
        g_wanted.clear();
        layout::Table table(dry, "Town Portals");
        if (server) tp_layout::ResolveServer(table); else tp_layout::ResolveClient(table);
    }
    Prescan(host);
    tp_layout::T = {};
    layout::Table table(Source(host), "Town Portals");
    if (server) tp_layout::ResolveServer(table); else tp_layout::ResolveClient(table);
    table.Report();
    g_scanned.clear();
    g_wanted.clear();
}

void Resolve(const GreeneyeHost* host) {
    g_renderReady = false;
    g_tripped = false;
    for (auto& e : g_entries) e.found = nullptr;
    CheckCrashGuard(host);
    if (g_tripped) return;
    // Every native function and layout guard comes from the layout table (layout_table.cpp); a missing one, or a
    // render structure that was not found, turns native rendering off.
    static_assert(sizeof(g_entries) / sizeof(g_entries[0]) == tp_layout::kNativeCount, "the natives table and the layout differ");
    std::string missing;
    size_t found = 0;
    const size_t count = sizeof(g_entries) / sizeof(g_entries[0]);
    for (size_t i = 0; i < count; ++i) {
        g_entries[i].found = tp_layout::T.native[i];
        if (g_entries[i].found) {
            ++found;
        } else {
            if (!missing.empty()) missing += ' ';
            missing += g_entries[i].name;
        }
    }
    g_renderReady = tp_layout::T.nativeOn && missing.empty();
    char line[1024];
    if (g_renderReady)
        std::snprintf(line, sizeof(line), "Town Portal: all %zu native functions and layout checks found%s", count,
                      KnownBuild() ? "" : " on this untested game build");
    else if (!missing.empty())
        std::snprintf(line, sizeof(line), "Town Portal: %zu of %zu native checks not found, native rendering off: %s", count - found, count, missing.c_str());
    else
        std::snprintf(line, sizeof(line), "Town Portal: a render structure was not found in this build (see the layout lines), native rendering off");
    host->log(line);
}

uint8_t* At(uint32_t referenceRva) {
    for (const auto& e : g_entries)
        if (e.key == referenceRva) return e.found;
    return nullptr;
}

bool Has(std::initializer_list<uint32_t> referenceRvas) {
    for (uint32_t rva : referenceRvas)
        if (!At(rva)) return false;
    return true;
}

bool RenderReady() { return g_renderReady; }
bool Tripped() { return g_tripped; }

void NoteStablePlay() {
    if (!g_armed) return;
    g_armed = false;
    WriteGuard("ok");
}

// The game is closing normally (ExitProcess): a short session that quit to the desktop is not a
// crash, so it doesn't turn the cast off at the next start (user2046, 2.0.1). A crash that still
// ends through ExitProcess leaves a dump in crash_dumps first, and then the guard stays "running".
void NoteCleanExit() {
    if (!g_armed || CrashDumpSinceArmed()) return;
    g_armed = false;
    WriteGuard("ok");
}
}
