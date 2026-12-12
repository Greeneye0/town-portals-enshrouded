// The voxel ("brick") shading, made to work under the exit's angled cut (ClipReverseZ).
//
// The far view's near plane sits square to its camera, at the nearest point of the exit's opening. Looking down
// at a portal (or at it from the side) the rest of the opening is farther off than that, and what stands between
// that plane and the opening on the near side of the exit was drawn: the ground in front of the Flame Altar's
// portal across the bottom of the picture (user's screenshot, 2026-12-11). The exact cut is the exit's own plane
// as the projection's near plane (ClipReverseZ). Under it the voxel world came out black or one plain colour
// (2026-11-09 and 2026-12-11): renderer/bricks/brick_renderer.gpc's fill pass works out, for the texture's
// detail level, the rays through the next pixel right and up as normalize(unproject(vec3(pixel + 1, 0.0))):
// depth 0, the far plane. Under a plane-clipped projection depth 0 lies behind the camera on those rays, they come
// out backwards and the texture is read at its coarsest level, or not at all. Any depth in front of the camera
// gives the same ray, so the two 0.0 are replaced by the pixel's own depth: the same ray on the game's own
// projection (nothing changes for the player's view), the right one on the cut one. Found and proven by the
// map mod's live view (UnlockMapMarkers map_shader.inl, 2026-11-27); this is its code.
//
// Found by shape, not bytes: in one function, a vec3(float, float, D) with D the first component of an image
// fetch, then vec3(v.x, v.y, 0.0) of one vec2 v; that 0.0 becomes D. The game's shader modules have that shape
// in brick_renderer.gpc's fill variants only, twice in each. The modules are made as the game starts (maker A,
// FUN_140fd3b90(device, desc): code at desc+0x10, bytes at +0x18), so this takes a game start to apply.
namespace brick_shader {

using MakeFn = void* (*)(void*, void*, void*);
MakeFn g_make = nullptr;

// How many modules were changed since the game started (kept by the loader: it outlives a hot reload, while the
// modules stay as they were made). With the map mod's dev build hooked first, it changes them and this sees them
// already changed: those count too.
volatile LONG* Kept() {
    static volatile LONG* kept = nullptr;
    if (!kept) {
        const GreeneyeHost* host = greeneye::Host();
        if (host && host->keep) kept = static_cast<volatile LONG*>(host->keep("town-portal.brick-rays.v2", sizeof(LONG)));
    }
    return kept;
}
bool Fixed() {
    volatile LONG* kept = Kept();
    return kept && *kept >= 2;
}

// Fills patch with up to room word indices and with the id to write there; returns how many (0: not that shape).
// alreadyDone counts the shape with the depth already in place (another mod changed the module first).
int RayWords(const uint32_t* w, size_t words, uint32_t* patch, uint32_t* with, int room, int* alreadyDone) {
    int found = 0, done = 0;
    uint32_t* src = nullptr;
    uint8_t* flag = nullptr; // 1 const 0.0, 2 image fetch, 4 the fetch's first component, 8 vec3 type, 0x10 / 0x20 component x / y
    __try {
        if (words < 2000 || w[0] != 0x07230203u) return 0;
        const uint32_t bound = w[3];
        if (bound < 16 || bound > 200000) return 0;
        src = static_cast<uint32_t*>(std::calloc(bound, sizeof(uint32_t)));
        flag = static_cast<uint8_t*>(std::calloc(bound, 1));
        if (src && flag) {
            uint32_t tfloat = 0, depth = 0;
            for (size_t i = 5; i < words;) {
                const uint32_t wc = w[i] >> 16, op = w[i] & 0xffff;
                if (wc == 0 || i + wc > words) break;
                const uint32_t* a = w + i + 1;
                if (op == 22 && wc == 3 && a[1] == 32 && !tfloat) tfloat = a[0];
                else if (op == 23 && wc == 4 && a[1] == tfloat && a[2] == 3 && a[0] < bound) flag[a[0]] |= 8;
                else if (op == 43 && wc == 4 && a[0] == tfloat && a[2] == 0 && a[1] < bound) flag[a[1]] |= 1;
                else if (op == 46 && wc == 3 && a[0] == tfloat && a[1] < bound) flag[a[1]] |= 1;
                else if (op == 95 && wc >= 5 && a[1] < bound) flag[a[1]] |= 2;
                else if (op == 81 && wc == 5 && a[0] == tfloat && a[1] < bound && a[2] < bound) {
                    src[a[1]] = a[2];
                    if (a[3] == 0) flag[a[1]] |= 0x10 | ((flag[a[2]] & 2) ? 4 : 0);
                    else if (a[3] == 1) flag[a[1]] |= 0x20;
                } else if (op == 54) depth = 0;
                else if (op == 80 && wc == 6 && a[0] < bound && (flag[a[0]] & 8) && a[2] < bound && a[3] < bound && a[4] < bound) {
                    const bool rayXY = (flag[a[2]] & 0x10) && (flag[a[3]] & 0x20) && src[a[2]] == src[a[3]] && src[a[2]];
                    if (flag[a[4]] & 4) {
                        if (depth && a[4] == depth && rayXY) ++done; // vec3(v.x, v.y, D) a second time: already changed
                        else depth = a[4];
                    } else if ((flag[a[4]] & 1) && depth && rayXY) {
                        if (found < room) patch[found] = static_cast<uint32_t>(i + 5), with[found] = depth;
                        ++found;
                    }
                }
                i += wc;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        found = 0, done = 0;
    }
    std::free(src), std::free(flag);
    if (alreadyDone) *alreadyDone = done;
    return found;
}
bool Slots(uint8_t* desc, const uint8_t*& code, uint64_t& bytes) {
    __try {
        code = *reinterpret_cast<const uint8_t* const*>(desc + 0x10), bytes = *reinterpret_cast<const uint64_t*>(desc + 0x18);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void* Make(void* device, void* descArg, void* more) {
    greeneye::Lease lease;
    auto* desc = static_cast<uint8_t*>(descArg);
    const uint8_t* code = nullptr;
    uint64_t bytes = 0;
#ifdef TOWN_PORTAL_DEV
    static std::atomic<int> calls{0};
    const int call = ++calls;
    if (lease && desc && Slots(desc, code, bytes) && call % 200 == 1) {
        char line[120]{};
        std::snprintf(line, sizeof(line), "Town Portal: shader modules made since the hook went in: %d (this one %llu bytes)", call, (unsigned long long)bytes);
        greeneye::Host()->log(line);
    }
#endif
    if (lease && desc && Slots(desc, code, bytes) && code && bytes >= 30000 && bytes <= 400000 && !(bytes & 3)) {
        uint32_t patch[4], with[4];
        int done = 0;
        const int n = RayWords(reinterpret_cast<const uint32_t*>(code), static_cast<size_t>(bytes / 4), patch, with, 4, &done);
        if (n == 2) {
            // The changed copy is kept for good (the driver may read it later; 18 modules, about 1.3 MB).
            if (auto* copy = static_cast<uint32_t*>(std::malloc(static_cast<size_t>(bytes)))) {
                std::memcpy(copy, code, static_cast<size_t>(bytes));
                for (int i = 0; i < n; ++i) copy[patch[i]] = with[i];
                auto** codeSlot = reinterpret_cast<const uint8_t**>(desc + 0x10);
                *codeSlot = reinterpret_cast<const uint8_t*>(copy);
                void* made = g_make(device, descArg, more);
                *codeSlot = code;
                const LONG count = Kept() ? InterlockedIncrement(Kept()) : 0;
                if (count <= 2 || count == 16 || count == 18) {
                    char line[120]{};
                    std::snprintf(line, sizeof(line), "Town Portal: voxel shading made to work with the exit cut (module %ld)", count);
                    greeneye::Host()->log(line);
                }
                return made;
            }
        } else if (n == 0 && done == 2) {
            if (Kept()) InterlockedIncrement(Kept()); // changed already by a hook in front of this one (the map mod's build of 12-11 has the same change)
        }
#ifdef TOWN_PORTAL_DEV
        if (n || done) {
            char line[140]{};
            std::snprintf(line, sizeof(line), "Town Portal: shader module of %llu bytes: %d ray spots, %d already changed", (unsigned long long)bytes, n, done);
            greeneye::Host()->log(line);
        }
#endif
    }
    return g_make(device, descArg, more);
}

// push rdi; push r14; sub rsp, 88h; cmp qword [rdx + 18h], 0; lea rdi, [rcx + ...]; mov r14, rdx; jne; xor eax, eax
constexpr char kMakerA[] = "40 57 41 56 48 81 EC 88 00 00 00 48 83 7A 18 00 48 8D B9 ?? 16 00 00 4C 8B F2 75 0D 33 C0";
void Install(const GreeneyeHost* host) {
    uint8_t* entry = host->find ? host->find(kMakerA, nullptr) : nullptr;
    // 16 bytes: push, push, sub rsp, cmp; whole instructions, no relative operands
    if (entry) g_make = reinterpret_cast<MakeFn>(host->hook(entry, reinterpret_cast<void*>(&Make), 16, nullptr, 0));
    char line[200]{};
    std::snprintf(line, sizeof(line), "Town Portal: voxel shading hook %s; %ld modules changed at this game's start%s",
                  g_make ? "ready" : "not found", Kept() ? *Kept() : 0L,
                  Fixed() ? " (exact exit cut on)" : " (the far view keeps its square cut until the game restarts)");
    host->log(line);
}

} // namespace brick_shader
