// Town Portal's game layout (see layout_table.h). No game state is touched here: only the exe's code and data are
// read, so this file also builds into the offline replay (tools/patchsim/replay).
#include "layout_table.h"
#include <cstdio>

namespace tp_layout {

Layout T{};

namespace {

// ---- the UI ----
// The world map's input function (frame and registers changed in the 2026-12-01 patch): "mov rax, [rip+G]" at +0x12.
constexpr char kMapTail[] = "48 8D AC 24 ?? F8 FF FF 48 81 EC ?? ?? 00 00 48 8B 05 ?? ?? ?? ?? 4C 8B ?? 4C 8B ?? 08 33 C9";
// UiCommandLoop by the code after its prologue (its start from the exe's function table).
constexpr char kLoopBody[] = "48 81 EC ?? ?? 00 00 48 8D 81 ?? ?? 03 00 48 8B F9 48 8B C8";
// UiDispatch by the code after its first 13 bytes (other mods hook them).
constexpr char kDispatchAfter[] = "48 81 EC ?? ?? 00 00 0F B6 02 48 8B F2 FF C8 48 8B F9";
constexpr char kPlay[] = "4C 8B DC 55 49 8D AB E8 FD FF FF 48 81 EC 10 03 00 00";
// app -> UI (+0x358e0 since 12-01, 0x352a0 before) and UI -> the game client (+0x1b8), in one small function (as QD)
constexpr char kAppUi[] = "48 83 EC 28 48 8B 81 ?? ?? ?? ?? 4C 8B C2 4C 8B C9 48 85 C0 74 ?? 80 78 20 00 74 ?? 4C 8B 90 ?? ?? ?? ?? 4D 85 D2";
constexpr char kAppUi2[] = "8B B7 ?? ?? ?? ?? 48 8B D8 48 89 45 67";
// the UI state's "a text field is typed in" byte (0x2fe70 up to 11-04, 0x303c8 since 12-01; as QD)
constexpr char kTextEdit1[] = "8D 83 ?? ?? ?? ?? 0F 10 81 ?? ?? ?? ??", kTextEdit2[] = "8D 81 ?? ?? ?? ?? 48 0F 45 D0 40 38 32";
// send chat: "cmp byte [rdi + allowed], 0; jne; cmp byte [rdx + 1], 4" (text chat off: only type 4 goes)
constexpr char kChatCase[] = "80 BF ?? ?? ?? 00 00 75 ?? 80 7A 01 04";
constexpr char kChatAllowed[] = "80 BF ?? ?? ?? ?? 00 75 ?? 80 7A 01 04";
constexpr char kChatAppend[] = "40 55 56 41 54 41 55 41 57 48 83 EC 30 49 8B 41 08 33 ED";

// ---- the world ----
// the game client's and the world's fields (tools/patchcheck/dispsig.py; the same as Find's and Quick Deposit's)
constexpr char kWorld1[] = "8B 8F ?? ?? ?? ?? 33 DB 0F 10 72 04", kWorld2[] = "83 B9 ?? ?? ?? ?? 00 8B FA 48 8B D9";
constexpr char kPlayer1[] = "39 BF ?? ?? ?? ?? 75 ?? 4C 39 7C 24 58", kPlayer2[] = "8D 8F ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 43 10";
constexpr char kPos1[] = "11 8F ?? ?? ?? ?? 4D 89 AF ?? ?? ?? ??";
constexpr char kPos2[] = "89 BB ?? ?? ?? ?? 48 89 BB ?? ?? ?? ?? 48 89 BB ?? ?? ?? ?? C7 83 ?? ?? ?? ?? 00 00 80 3F";
// the UI state's copy of the player's position (+0x14588 since 12-01, +0x14030 before)
constexpr char kUiStatePos1[] = "8D 88 ?? ?? ?? ?? 4C 0F 45 C9 49 8B 01", kUiStatePos2[] = "8D 91 ?? ?? ?? ?? 4C 8D 89 ?? ?? ?? ??";
// the game client's float position (UI client + 0x40 since 12-01, + 0x38 before; game client + 0x230 / 0x228)
constexpr char kUiPos1[] = "8B 81 ?? ?? ?? ?? 41 8B 4F 10 41 C1 E0 03";
constexpr char kUiPos2[] = "89 81 ?? ?? ?? ?? 4C 89 81 ?? ?? ?? ?? 4C 89 81 ?? ?? ?? ?? 4C 89 81 ?? ?? ?? ?? 4C 89 81 ?? ?? ?? ?? 4C 89 81 ?? ?? ?? ?? "
                           "4C 89 81 ?? ?? ?? ?? 44 89 81 ?? ?? ?? ?? 44 88 81 ?? ?? ?? ??";
constexpr char kView1[] = "11 87 ?? ?? ?? ?? 81 F9 D0 02 00 00", kView2[] = "8B 86 ?? ?? ?? ?? 4C 8B B5 ?? ?? ?? ??";
// movzx ecx, byte [rsi+disp32] ... mov [rsi+disp32], al: the ready-for-gameplay latch
constexpr char kAreaReady[] = "0F B6 8E ?? ?? ?? ?? 84 DB 74 12 45 84 F6 74 0D 45 84 FF 75 08 84 C0 75 04 B0 01 EB 02 32 C0 0A C1 88 86";
// player_fog_update: movzx ecx,[rax] ... mov [rax+fogType],cl; sete cl ... mov [rax+deadly],cl
constexpr char kFog[] = "0F B6 08 48 8B 44 24 ?? 80 F9 03 88 88 ?? ?? ?? ?? 0F 94 C1 48 8B 44 24 ?? 88 88 ?? ?? ?? ??";
// player_ui: shr edx,12h / and dl,1 / mov [rsi+bigDungeon],dl (playerStateMask bit 18)
constexpr char kBigDungeon[] = "C1 EA 12 80 E2 01 88 96 ?? ?? ?? ??";

// ---- the UI client's lists (dispsig.py, unique and right in the 11-04, 12-01 and 12-03 builds) ----
constexpr char kPlayers1[] = "8D 8E ?? ?? ?? ?? 48 FF C2 45 33 C0", kPlayers2[] = "8B BF ?? ?? ?? ?? 49 03 FE 48 8B 08";
constexpr char kPlayerCount1[] = "8B 8A ?? ?? ?? ?? 48 8B C7 48 85 C9", kPlayerCount2[] = "8B 87 ?? ?? ?? ?? 48 8B F3 48 85 C0";
constexpr char kAltars1[] = "03 86 ?? ?? ?? ?? 80 BB ?? ?? ?? ?? 00", kAltars2[] = "03 86 ?? ?? ?? ?? 80 BE ?? ?? ?? ?? 00";
constexpr char kMarkersA1[] = "8B 93 ?? ?? ?? ?? 4D 85 C0 74 ?? 48 39 42 40", kMarkersA2[] = "8B 87 ?? ?? ?? ?? 41 81 7C 00 30 E5 EA 93 42";
constexpr char kMarkersB1[] = "8B 80 ?? ?? ?? ?? 48 05 94 00 00 00", kMarkersB2[] = "8B B7 ?? ?? ?? ?? 4D 03 F5 49 39 5E 40";

// ---- the portal renderer ----
constexpr char kBegin[] = "40 53 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 48 8B D9 45 33 C0";
constexpr char kEnd[] = "48 89 5C 24 18 48 89 74 24 20 57 48 83 EC 60 80 79 20 00";
constexpr char kSetSize[] = "48 89 54 24 08 0F 57 C0 F3 0F 10 54 24 08";
constexpr char kBeginLayer[] = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 50 48 8B 05 ?? ?? ?? ?? 45 8B D9 44 8B 8C 24 80 00 00 00 41 0F B6 D8";
constexpr char kEndLayer[] = "40 53 48 83 EC 20 48 89 74 24 38 48 8B D9 48 8B 35 ?? ?? ?? ?? 48 89 7C 24 40 48 8B 79 10 48 8B 09 E8";
constexpr char kNamed[] = "48 89 5C 24 08 57 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 48 8B F9 48 8B DA 45 33 C0 48 8B 52 10 48 8B 48 18 48 89 0F 48 C7 47";
constexpr char kOpaque[] = "40 53 48 83 EC 20 F3 0F 10 0D ?? ?? ?? ?? 48 8B D9 48 8B 49 08 0F 28 C1 0F 14 C1 66 48 0F 7E C2 E8";
constexpr char kBeginLabel[] = "48 89 5C 24 08 48 89 74 24 10 48 89 7C 24 18 41 56 48 83 EC 50 48 8B DA 41 0F B6 F9";
constexpr char kEndLabel[] = "40 55 56 57 48 8D 6C 24 B9 48 81 EC F0 00 00 00 0F 29 BC 24 B0 00 00 00";
constexpr char kUiCtx[] = "48 8B 05 ?? ?? ?? ?? C3 CC CC CC CC CC CC CC CC 4C 8B 41 28";
constexpr char kImage[] = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 60 41 0F 10 10 33 C0 C7 44 24 30 97 69 E8 F9 "
                          "48 89 44 24 34 48 8B D9 49 8B 48 08 48 8B FA 89 44 24 3C 66 48 0F 7E D0 48 0B C8 "
                          "0F 10 44 24 30 0F 11 54 24 40 0F 11 44 24 50 75 ?? 48 83 C3 10 EB ?? 48 8B 43 10 "
                          "48 8D 54 24 40 48 83 C3 10 45 33 C0";
constexpr char kDrawImage[] = "4D 8B 09 45 8B 00 E9 ?? ?? ?? ?? CC";
constexpr char kDrawReal[] = "48 8B 41 08 48 8B 48 50 48 8B 49 18";
constexpr char kDrawImageSubUv[] = "48 83 EC 48 48 8B 41 08 48 8B 48 50 48 8B 49 18 48 85 C9 74 36 83 79 08 04";
constexpr char kNineSlice[] = "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 20 57 48 83 EC 30 48 8B F2";
constexpr char kLoca[] = "48 89 5C 24 10 48 89 74 24 18 55 57 41 55 41 56 41 57 48 8D AC 24 F0 F8 FF FF";
constexpr char kHintRow[] = "48 89 5C 24 18 56 48 81 EC A0 02 00 00 80 7A 2F 00";
constexpr char kHintStyleInit[] = "48 83 EC 28 45 33 C0 48 C7 41 2D 00 00 01 00 44 88 41 06";
constexpr char kBindingRow[] = "40 55 56 57 48 8D AC 24 E0 FC FF FF 48 81 EC 20 04 00 00 44 8B 0A 48 8B FA 4C 8B C1";
constexpr char kCreateDynamicTexture[] = "40 53 56 57 41 56 41 57 48 81 EC F0 00 00 00 48 83 7A 18 00 48 8B F2 48 8B F9";
constexpr char kPlayUiSound[] = "48 8B C4 48 89 78 10 4C 89 70 18 4C 89 78 20 55 48 8B EC 48 81 EC 80 00 00 00 48 8B 79 10 4C 8B F2 4C 8B F9 83 7F 68 00";
// the map's fast travel handler loads the sound reference with movups [rax+disp32]
constexpr char kFastTravelSound[] = "48 8B 0D ?? ?? ?? ?? 48 8D 55 A0 48 8B 81 C8 00 00 00 0F 10 80 ?? ?? ?? ?? 0F 29 45 A0 E8 ?? ?? ?? ?? 41 0F B6 8F";
// the tile code's "mov rcx, [rax+0xc8]" (G -> bundle), as Continue and Quick Deposit read it
constexpr char kTile[] = "F3 0F 10 0D ?? ?? ?? ?? 41 B0 01 48 8B 88 C8 00 00 00 0F 10 81 ?? ?? ?? ?? 48 8D 4C 24 ?? 0F 29 44 24 ?? E8";
constexpr char kFocus[] = "48 C7 85 ?? ?? ?? ?? 02 00 00 00 48 8B 88 C8 00 00 00 48 8D 87 ?? ?? ?? ?? 0F 10 81 ?? ?? ?? ?? 48 8D 8D ?? ?? ?? ?? "
                          "48 89 85 ?? ?? ?? ?? 44 89 BD ?? ?? ?? ?? 0F 11 85 ?? ?? ?? ?? E8 ?? ?? ?? ??";

// ---- travel ----
constexpr char kPlayerPattern[] =
    "48 89 4C 24 08 55 53 48 8D AC 24 ?? F5 FF FF 48 81 EC ?? 0B 00 00 41 B8 ?? 05 00 00 "
    "48 8D 55 F0 48 8B D9 E8 ?? ?? ?? ?? 41 B8 ?? 05 00 00 48 8D 55 F0 48 8B CB E8 ?? ?? ?? ?? "
    "84 C0 0F 84 ?? ?? ?? ??"; // frame and block sizes wildcarded: the block grew 0x5b0 -> 0x5c8 on 2026-12-01
constexpr char kApplyPattern[] =
    "40 55 56 48 8D AC 24 A8 FD FF FF 48 81 EC 58 03 00 00 41 B8 B0 01 00 00 48 8D 55 90 "
    "48 8B F1 E8 ?? ?? ?? ?? 41 B8 B0 01 00 00 48 8D 55 90 48 8B CE E8 ?? ?? ?? ?? 84 C0 "
    "0F 84 ?? ?? ?? ?? 48 89 9C 24 70 03 00 00";
constexpr char kNextPattern[] =
    "40 57 48 83 EC 20 4C 8B 01 48 8B FA 8B 41 08 4C 8B C9 49 3B 80 ?? 08 00 00 75 ?? 32 C0 "
    "48 83 C4 20 5F C3 41 0F B6 80 B0 04 00 00 49 8D 88 70 04 00 00 48 89 5C 24 38 45 33 DB "
    "41 0F B7 98 BA 04 00 00";
constexpr char kEntityPattern[] =
    "8B 41 08 4C 8B C2 85 C0 75 ?? 89 02 48 8B C2 C3 8D 50 FF 48 8B 01 48 03 D2 48 8B 88 "
    "?? 08 00 00 8B 04 D1 41 89 00 49 8B C0 C3 CC CC CC CC CC CC 8B 05 ?? ?? ?? ?? 48 85 C9 "
    "74 ?? 8B 41 10 C3 CC";
constexpr char kRayPattern[] =
    "48 8B C4 48 89 50 10 55 53 57 41 54 48 8D A8 58 FF FF FF 48 81 EC 88 01 00 00 41 0F 28 08 "
    "48 8B F9 F2 0F 10 05 ?? ?? ?? ?? 49 8B D9 0F 29 70 A8 4D 8B E0 41 0F 28 31 0F 29 78 98 "
    "0F 28 FE 44 0F 29 40 88";
constexpr char kDirtyPattern[] =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 54 41 56 41 57 48 83 EC 30 "
    "48 8B B1 90 02 00 00 49 8B D9 0F B7 6C 24 70 4D 8B F8 4C 8B D2 4C 8B F1 44 8B A6 DC 04 00 00 "
    "48 85 D2";
constexpr char kPhysicsRayPattern[] = "40 53 48 81 EC B0 00 00 00 48 8B D9 48 8B 8A A0 01 00 00 48 85 C9 74 6C";
constexpr char kQueueTeleport[] = "48 89 74 24 10 57 48 83 EC 20 44 8B 52 10 48 8B FA 41 8B C2 83 E0 0F 74 ?? 44 2B D0 41 83 C2 10 43 8D 34 0A "
                                  "8B C6 48 3B 42 08 76 ?? 33 C0 48 8B 74 24 38 48 83 C4 20 5F C3 41 8B D2 48 89 5C 24 30";
constexpr char kNotifyTeleport[] = "40 53 48 83 EC 30 8B C2 41 B9 10 00 00 00 41 8B D8 89 44 24 20 45 0F B6 C1 48 8D 51 10 E8 ?? ?? ?? ?? "
                                   "48 85 C0 75 ?? 48 83 C4 30 5B C3 89 58 0C B0 01 48 83 C4 30 5B C3 CC CC CC CC CC CC CC CC";
constexpr char kGetComponent[] = "40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 8B C3 48 83 C4 20 5B C3 CC CC CC CC CC CC CC CC CC 4C 8B D1";
constexpr char kReceive[] = "40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 D8 F6 FF FF 48 81 EC 28 0A 00 00 4C 8B E9";
constexpr char kReceiveOld[] = "40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 98 F9 FF FF 48 81 EC 68 07 00 00 4C 8B F9";
constexpr char kGround[] = "4C 8B DC 49 89 5B 10 49 89 7B 20 41 56 48 81 EC B0 00 00 00 45 0F 29 43 C8 48 8B D9 "
                           "49 8B 08 33 C0 F3 44 0F 10 05 ?? ?? ?? ?? 4D 8B F0 41 0F 29 73 E8 48 8B FA 41 0F 29 7B D8 "
                           "66 41 89 43 19";
constexpr char kObservers[] = "48 8B C4 48 89 58 08 48 89 70 10 48 89 78 18 4C 89 60 20 41 55 41 56 41 57 48 81 EC 60 01 00 00 4C 8B 2A 45 0F B6 E0";
constexpr char kDespawn[] = "40 55 41 56 48 8D AC 24 B8 FB FF FF 48 81 EC 48 05 00 00";
constexpr char kGather[] = "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 41 56 41 57 48 83 EC 20 48 8B 02 4C 8D 92 88 01 00 00";
constexpr char kUnload[] = "48 89 5C 24 10 56 48 83 EC 30 80 7A 01 00";
constexpr char kDestroy[] = "48 89 5C 24 18 48 89 74 24 20 89 54 24 10 55 57 41 55";
constexpr char kQueueDestroy[] = "40 53 48 83 EC 30 41 8B D8 8B C2 45 85 C0 74 ?? 48 8D 51 10 89 44 24 20 41 B9 10 00 00 00 41 B0 01";

// ---- portal water ----
constexpr char kWaterRegister[] = "48 83 EC 58 F2 0F 10 0A F3 0F 10 15 ?? ?? ?? ?? 48 8B 09 F2 0F 11 4C 24 30 F2 0F 10 81 84 00 00 00 44 8B 89 8C 00 00 00";
constexpr char kWaterToggle[] = "48 89 5C 24 08 57 48 83 EC 20 48 8B 19 41 0F B6 F8 89 54 24 38 48 8D 54 24 38 48 8D 8B D8 E4 03 00 E8 ?? ?? ?? ?? 48 3B 83 E8 E4 03 00";
constexpr char kInWater[] = "48 8B C4 57 48 81 EC 90 00 00 00 48 8B 39 0F 57 DB F3 0F 10 25 ?? ?? ?? ?? 0F 29 70 E8 0F 57 F6 0F 29 78 D8 0F 57 FF F2 0F 10 87 84 00 00 00";
// the server's update reads the simulation first: mov rcx, [rcx+disp32]
constexpr char kServerUpdate[] = "48 89 5C 24 10 48 89 74 24 18 55 57 41 54 41 56 41 57 48 8B EC 48 83 EC 70 4C 8B F9 48 8B FA 48 8B 89 ?? ?? ?? ?? E8";

// ---- native rendering's structures (dispsig.py, unique and right in the 11-04, 12-01 and 12-03 builds) ----
// the render view (0x100 bytes; 0xf8 up to 11-04, every field from +0x98 on moved by 8)
constexpr char kViewModels1[] = "8B 81 ?? ?? ?? ?? 41 8B E8 48 8B F1", kViewModels2[] = "89 86 ?? ?? ?? ?? 48 8D 55 E0 8B 45 28";
// (the state's second site is the view destroy's read that guard_viewa8 pins)
constexpr char kViewState1[] = "89 86 ?? ?? ?? ?? 4C 8D 86 ?? ?? ?? ??", kViewState2[] = "33 F6 48 89 31 48 8B 8B ?? 00 00 00 48 89 7C 24 38";
constexpr char kViewResources1[] = "8B BE ?? ?? ?? ?? 48 8D 55 80 8B 4D 18", kViewResources2[] = "89 B3 ?? ?? ?? ?? 48 8B 8F ?? ?? ?? ??";
constexpr char kViewResolution1[] = "8D A3 ?? ?? ?? ?? 4C 39 78 08 74 ??", kViewResolution2[] = "8B BE ?? ?? ?? ?? 49 8B 8E ?? ?? ?? ??";
// the view's camera state (fields +0x7c..+0xd0 moved by 0xc on 12-01)
constexpr char kRenderSize1[] = "8B B4 CF ?? ?? ?? ?? 48 8D 8F ?? ?? ?? ??", kRenderSize2[] = "89 86 ?? ?? ?? ?? 48 89 86 ?? ?? ?? ?? FF 86 ?? ?? ?? ??";
constexpr char kFullSize1[] = "8B 99 ?? ?? ?? ?? 48 8B E9 0F 29 74 24 70", kFullSize2[] = "8B 9F ?? ?? ?? ?? 2B C1 4C 8B A7 ?? ?? ?? ??";
constexpr char kFrameTime[] = "11 87 ?? ?? ?? ?? 41 0F 28 D1 F3 0F 5E 9F ?? ?? ?? ??";
constexpr char kScale1[] = "0F 5C 8F ?? ?? ?? ?? 44 0F 2F C1 76 ??";
constexpr char kScale2[] = "C7 81 ?? ?? ?? ?? 00 00 80 3F C7 81 ?? ?? ?? ?? 00 00 80 3F C7 81 ?? ?? ?? ?? 00 04 00 00";
// the graphics device (context + 8; everything from +0x498 moved by 8 on 12-01)
constexpr char kLock1[] = "8D 9A ?? ?? ?? ?? 4C 8B F1 48 8B CB", kLock2[] = "8D 9F ?? ?? ?? ?? 48 8B CB 49 89 07";
constexpr char kPending1[] = "8B 8F ?? ?? ?? ?? 48 8D 55 67 48 89 5D 67", kPending2[] = "8B 98 ?? ?? ?? ?? F2 44 0F 10 90 ?? ?? ?? ??";
constexpr char kFree1[] = "8D B7 ?? ?? ?? ?? 49 8B 06 48 8D 55 87", kFree2[] = "8D 8F ?? ?? ?? ?? E8 ?? ?? ?? ?? 66 01 2E";
constexpr char kStaging1[] = "8B 87 ?? ?? ?? ?? 41 8B C0 C1 E8 08", kStaging2[] = "8B 92 ?? ?? ?? ?? 4D 8B C8 45 33 C0";
constexpr char kUpload1[] = "8B 87 ?? ?? ?? ?? 89 4D EC 49 8B CC", kUpload2[] = "10 86 ?? ?? ?? ?? F3 0F 10 35 ?? ?? ?? ??";

// G: every "mov rax, [rip+d]; mov rcx, [rax+0xd0]" loads the same pointer (two at least).
void** FindG(const layout::Table& t)
{
    uint8_t* text = nullptr;
    size_t size = 0;
    if (!t.Section(".text", text, size)) return nullptr;
    std::vector<uint8_t> code(size);
    t.Src().read(text, code.data(), size);
    static const uint8_t kTail[] = {0x48, 0x8B, 0x88, 0xD0, 0x00, 0x00, 0x00};
    uint8_t* found = nullptr;
    int matches = 0;
    for (size_t i = 0; i + 14 <= code.size(); ++i) {
        if (code[i] != 0x48 || code[i + 1] != 0x8B || code[i + 2] != 0x05 || memcmp(&code[i + 7], kTail, sizeof(kTail)) != 0) continue;
        int32_t disp;
        memcpy(&disp, &code[i + 3], 4);
        uint8_t* target = text + i + 7 + disp;
        if (found && target != found) return nullptr;
        found = target;
        ++matches;
    }
    return matches >= 2 ? reinterpret_cast<void**>(found) : nullptr;
}

int64_t Rva(const layout::Table& t, const uint8_t* p) { return p ? int64_t(p - t.Src().base) : -1; }

// The function the "call rel32" at fn + at goes to (a fixed place in a found function: a changed function loses it).
uint8_t* CallAt(layout::Table& t, const char* name, const char* features, uint8_t* fn, size_t at)
{
    uint8_t* target = fn ? t.CallTarget(fn + at) : nullptr;
    t.Derived(name, features, Rva(t, target), fn ? "no call there" : "function not found");
    return target;
}

bool StartsWith(layout::Table& t, uint8_t* code, const char* pattern)
{
    return code && t.CountIn(code, layout::Table::PatternLength(pattern), pattern) == 1;
}

// UiDispatch's jump table (as Quick Deposit reads it): each command number's case code.
struct Cases {
    uint32_t last = 0;
    int32_t bytes = 0, targets = 0;
    uint8_t* Case(const layout::Table& t, uint32_t id) const // id 1..last+1
    {
        const auto& s = t.Src();
        if (!id || id - 1 > last) return nullptr;
        uint8_t entry = 0;
        s.read(s.base + bytes + (id - 1), &entry, 1);
        int32_t target = 0;
        s.read(s.base + targets + 4 * size_t(entry), &target, 4);
        return target > 0 && uint64_t(target) + 0x100 < s.size ? s.base + target : nullptr;
    }
};

bool ReadCases(const layout::Table& t, uint8_t* dispatch, Cases& out)
{
    if (!dispatch) return false;
    const auto& s = t.Src();
    uint8_t head[0x60]{};
    s.read(dispatch, head, sizeof(head));
    // the 20-byte frame, then movzx eax, byte [rdx]; mov rsi, rdx; dec eax; mov rdi, rcx; cmp eax, imm32
    if (head[0x1a] != 0xFF || head[0x1b] != 0xC8 || head[0x1c] != 0x48 || head[0x1d] != 0x8B || head[0x1e] != 0xF9 || head[0x1f] != 0x3D)
        return false;
    memcpy(&out.last, head + 0x20, 4);
    for (size_t i = 0x25; i + 8 <= sizeof(head); ++i) {
        if (!out.bytes && head[i] == 0x0F && head[i + 1] == 0xB6 && head[i + 2] == 0x84) memcpy(&out.bytes, head + i + 4, 4);
        if (!out.targets && head[i] == 0x8B && head[i + 1] == 0x84 && (head[i - 1] & 0xF0) == 0x40) memcpy(&out.targets, head + i + 3, 4);
    }
    return out.last > 0 && out.last < 0x200 && out.bytes > 0 && out.targets > 0 && uint64_t(out.bytes) + out.last < s.size;
}

// The one command number whose case starts with pattern, or -1 (none, or several).
int CommandStartingWith(layout::Table& t, const Cases& cases, const char* pattern)
{
    int hit = -1, hits = 0;
    for (uint32_t id = 1; id <= cases.last + 1; ++id)
        if (uint8_t* c = cases.Case(t, id); c && StartsWith(t, c, pattern)) hit = int(id), ++hits;
    return hits == 1 ? hit : -1;
}

// The two calls a travel function makes to the component iterator (its first and its later rounds): the first and the
// last of them, found by what they call.
void IteratorCalls(layout::Table& t, const char* name, uint8_t* fn, uint8_t* next, uint8_t*& first, uint8_t*& more)
{
    uint8_t* calls[8]{};
    const int n = fn && next ? t.CallsIn(fn, next, calls, 8) : 0;
    first = n >= 2 ? calls[0] : nullptr;
    more = n >= 2 ? calls[n - 1] : nullptr;
    char label[64];
    std::snprintf(label, sizeof(label), "%s.first", name);
    t.Derived(label, "travel", first ? int64_t(first - fn) : -1, fn && next ? "fewer than two iterator calls" : "function not found");
    std::snprintf(label, sizeof(label), "%s.more", name);
    t.Derived(label, "travel", more ? int64_t(more - fn) : -1, fn && next ? "fewer than two iterator calls" : "function not found");
}

void ResolveTravel(layout::Table& t)
{
    t.Declare("travel", "portal travel (moving the player once the far side has loaded)");
    t.Declare("keepAreas", "creatures and areas by open portals are kept");
    T.player = t.Function("fn.PlayerSystem", "travel", kPlayerPattern);
    T.apply = t.Function("fn.ApplySystem", "travel", kApplyPattern);
    T.next = t.Function("fn.ComponentNext", "travel", kNextPattern);
    T.entity = t.Function("fn.EntityOf", "travel", kEntityPattern);
    T.dirty = t.Function("fn.TerrainDirty", "travel", kDirtyPattern);
    T.ray = t.Function("fn.TerrainRay", "travel", kRayPattern);
    T.physicsRay = t.Function("fn.PhysicsRay", "travel", kPhysicsRayPattern); // optional in the code: a better ground test
    T.queueTeleport = t.Function("fn.QueueTeleport", "travel", kQueueTeleport);
    T.notifyTeleport = t.Function("fn.NotifyTeleport", "travel", kNotifyTeleport);
    T.getComponent = t.Function("fn.GetEntityComponent", "travel", kGetComponent);
    T.receive = t.FunctionAny("fn.Receive", "travel", {kReceive, kReceiveOld}); // (the second: an older build's frame)
    T.chatAppend = t.Function("fn.ChatAppend", "travel", kChatAppend);
    T.ground = t.Function("fn.GroundQuery", "travel", kGround);
    IteratorCalls(t, "travel.player", T.player, T.next, T.playerFirst, T.playerMore);
    IteratorCalls(t, "travel.apply", T.apply, T.next, T.applyFirst, T.applyMore);
    {
        // the player system reads the physics accessor from its block (at rbp - 0x10: kPlayerPattern's "lea rdx, [rbp-10h]"):
        // mov rsi, [rbp + block + physics]; mov r14, [rbp+18h]
        uint8_t* site = nullptr;
        const int n = T.player ? t.CountIn(T.player, 0x400, "48 8B B5 ?? ?? 00 00 4C 8B 75 18 8B 18 48 85 C9", &site) : 0;
        const uint64_t disp = t.At("player.physics.read", "travel", n == 1 ? site : nullptr, 0, "48 8B B5 ?? ?? 00 00", 3, 4, 0x100, 0x1000);
        T.physics = t.Derived("player.physics", "travel", disp ? int64_t(disp + 0x10) : -1, "the player system's read is not there once");
    }
    t.Fixed("physics.fields", "travel", 0x1a0, "the physics object's +0x1a0 / +0x118 (a live check: either set); the terrain sources' "
                                               "fields are checked live before use");
    t.Fixed("ecs.transform", "travel", 0x10, "the player transform: component types are detected at run time; fixed-point position "
                                             "+0x10, the entity id's low 6 bits + 1 = the player slot");

    T.observers = t.Function("fn.Observers", "keepAreas", kObservers);
    uint8_t* despawn = t.Function("fn.ConditionalDespawn", "keepAreas", kDespawn);
    T.gather = t.Function("fn.DespawnGather", "keepAreas", kGather);
    {
        // the despawn check's call that leads to the gatherer: mov qword [rbp-58h], 10h; call; mov r8d, 50h
        uint8_t* first = nullptr;
        const int n = despawn ? t.CountIn(despawn, 0x200, "48 C7 45 A8 10 00 00 00 E8 ?? ?? ?? ?? 41 B8 50 00 00 00", &first) : 0;
        T.despawnCall = n == 1 ? first + 8 : nullptr;
        t.Derived("despawn.gatherCall", "keepAreas", T.despawnCall ? int64_t(T.despawnCall - despawn) : -1,
                  despawn ? "the despawn check's call is not there once" : "function not found");
    }
    T.unload = t.Function("fn.AreaUnload", "keepAreas", kUnload);
}

void ResolveWater(layout::Table& t)
{
    t.Declare("water", "portals carry water");
    T.waterRegister = t.Function("fn.WaterRegister", "water", kWaterRegister);
    T.waterToggle = t.Function("fn.WaterToggle", "water", kWaterToggle);
    T.inWater = t.Function("fn.InWater", "water", kInWater);
    T.serverUpdate = t.Function("fn.ServerUpdate", "water", kServerUpdate);
    T.simOffset = t.Code1("server.simulation", "water", kServerUpdate, 34, 4, 1, 0x10000);
    t.Fixed("water.fields", "water", 0x84, "the simulation's +0x84 / +0x8c (checked by the register and in-water signatures) and "
                                           "+0x3e4d8 / +0x3e4e8 (checked by the toggle signature); dispenser records found live");
}

void Finish(layout::Table& t)
{
    T.ui = t.On("ui");
    t.Requires("render", "ui");
    T.render = t.On("render");
    T.prompts = t.On("prompts");
    T.words = t.On("words");
    T.chat = t.On("chat");
    T.areaReadyOn = t.On("areaReady");
    T.shroud = t.On("shroud");
    T.dungeon = t.On("dungeon");
    T.position = t.On("position");
    T.altarsOn = t.On("altars");
    T.places = t.On("places");
    T.names = t.On("names");
    T.travel = t.On("travel");
    t.Requires("keepAreas", "travel");
    T.keepAreas = t.On("keepAreas");
    T.water = t.On("water");
    T.nativeOn = t.On("native");
    t.Requires("live", "native");
    T.live = t.On("live");
    t.Requires("liveEffects", "live");
    T.liveEffects = t.On("liveEffects");
    t.Requires("liveActors", "live");
    T.liveActors = t.On("liveActors");
    t.Requires("liveMemory", "live");
    T.liveMemory = t.On("liveMemory");
    t.Requires("liveDetail", "live");
    T.liveDetail = t.On("liveDetail");
    t.Requires("inFrame", "live");
    T.inFrame = t.On("inFrame");
    t.Requires("hide", "live");
    T.hide = t.On("hide");
    t.Requires("cast", "native");
    T.cast = t.On("cast");
    T.dev = t.On("dev");
}

} // namespace

void ResolveServer(layout::Table& t)
{
    ResolveTravel(t);
    ResolveWater(t);
    Finish(t);
}

void ResolveClient(layout::Table& t)
{
    t.Declare("ui", "Town Portals itself (the UI hooks: the key, the commands)");
    t.Declare("typing", "the portal key does nothing while a text field is typed in");
    t.Declare("render", "the portals drawn in the world");
    t.Declare("prompts", "the game's own key prompts and key caps");
    t.Declare("words", "notices in the game's language");
    t.Declare("chat", "portals on servers (hidden chat lines)");
    t.Declare("areaReady", "arrival waits for the game's own ready signal");
    t.Declare("shroud", "the Shroud rule");
    t.Declare("dungeon", "the Hollow Halls rule");
    t.Declare("position", "the player's position");
    t.Declare("altars", "the preferred spawn altar");
    t.Declare("places", "portal names from nearby places, the nearest Flame Altar");
    t.Declare("names", "portal names from the players");
    t.Declare("native", "native rendering (the game's own renderer)");
    t.Declare("live", "the live view and portal pictures");
    t.Declare("liveEffects", "effects in the live view");
    t.Declare("liveActors", "animated things in the live view");
    t.Declare("liveMemory", "more render memory and task queues for the live view");
    t.Declare("liveDetail", "full detail, own brick tree and frame size in the live view");
    t.Declare("inFrame", "portals drawn inside the frame (before water and anti-aliasing)");
    t.Declare("hide", "snapshots hide the player and their equipment");
    t.Declare("cast", "the portal cast (channel pose, movement lock)");
    t.Declare("dev", "dev builds: sound audition, destroy logging");
    const auto& s = t.Src();

    // ---- the UI ----
    T.mapTail = t.Function("fn.MapInput.tail", "ui", kMapTail);
    T.g = reinterpret_cast<void**>(t.Global("g.slot", "ui", kMapTail, 0x12));
    {
        void** g2 = FindG(t);
        t.Check("g.slot", T.g && g2 == T.g, "the loads of G disagree");
    }
    {
        uint8_t* body = t.Function("fn.UiCommandLoop.body", "ui", kLoopBody);
        T.loop = body ? t.FunctionOf(body) : nullptr;
        t.Derived("fn.UiCommandLoop", "ui", Rva(t, T.loop), "the loop's body has no function entry");
    }
    T.dispatch = t.Function("fn.UiDispatch", "ui", kDispatchAfter, -13);
    T.play = t.Function("fn.PlayStep", "ui", kPlay);
    T.appUi = t.Code("app.ui", "ui", kAppUi, 7, kAppUi2, 2, 0x10000, 0x100000);
    T.uiGameClient = t.Code1("ui.gameClient", "ui", kAppUi, 0x1f, 4, 0x10, 0x1000);
    T.uiClient = t.Fixed("client.uiClient", "ui,position,altars,places,names", 0x1f0,
                         "game client + 0x1f0 = the UI client (as Embervale and Quick Deposit); the UI's own path *(**(G + 0xd0) "
                         "+ 0x38) is read first");
    T.textEdit = t.Code("uiState.textEdit", "typing", kTextEdit1, 2, kTextEdit2, 2, 0x1000, 0x100000);

    // ---- chat: the UI command number from the dispatcher's own cases ----
    {
        Cases cases;
        const bool have = ReadCases(t, T.dispatch, cases);
        t.Derived("uicmd.cases", "chat", have ? int64_t(cases.bytes) - 1 : -1, "no dispatcher cases"); // command 0's byte-table entry (patch simulator)
        t.Derived("uicmd.casesLast", "chat", have ? int64_t(cases.last) + 1 : -1, "no dispatcher cases");
        const int id = have ? CommandStartingWith(t, cases, kChatCase) : -1;
        T.cmdSendChat = (t.Byte("uicmd.sendChat", "chat", id, have ? "no case or several cases do it"
                                                                              : T.dispatch ? "the dispatcher has another shape" : "no dispatcher"));
        T.chatAllowed = t.Code1("chat.allowed", "chat", kChatAllowed, 2, 4, 1, 0x800000);
        t.Fixed("chat.line", "chat", 0x400, "the send-chat command: +0x1 type, text at +0x2 (0x400 bytes), its u16 length at +0x402");
    }

    // ---- the world ----
    T.clientWorld = t.Code("client.world", "position", kWorld1, 2, kWorld2, 2, 0x10000, 0x1000000);
    T.clientPlayer = t.Code("client.playerHandle", "travel", kPlayer1, 2, kPlayer2, 2, 0x10000, 0x1000000);
    T.clientStorage = t.Fixed("client.storage", "cast", 0x1d0, "the game client's component storage (+0x1d0, unchanged since 11-02)");
    T.worldPlayerPos = t.Code("world.playerPos", "position", kPos1, 2, kPos2, 2, 0x100, 0x100000);
    T.uiStatePlayerPos = t.Code("uiState.playerPos", "position", kUiStatePos1, 2, kUiStatePos2, 2, 0x1000, 0x100000);
    {
        const uint64_t pos = t.Code("client.position", "position", kUiPos1, 2, kUiPos2, 2, 0x100, 0x1000);
        T.uiPos = pos > T.uiClient ? pos - T.uiClient : 0;
        t.Check("client.position", T.uiPos != 0, "not past the UI client");
    }
    T.uiView = t.Code("client.view", "position,render", kView1, 2, kView2, 2, 0x100, 0x100000); // UI client + this (its projection 0x40 after it)
    T.areaReady = t.Code1("client.areaReady", "areaReady", kAreaReady, 3, 4, 1, 0x800000);
    T.fogType = t.Code1("player.fogType", "shroud", kFog, 13, 4, 1, 0x800000);
    T.bigDungeon = t.Code1("player.bigDungeon", "dungeon", kBigDungeon, 8, 4, 1, 0x800000);

    // ---- the UI client's lists ----
    T.players = t.Code("uiClient.players", "names", kPlayers1, 2, kPlayers2, 2, 0x10000, 0x1000000);
    {
        const uint64_t count = t.Code("uiClient.playerCount", "names", kPlayerCount1, 2, kPlayerCount2, 2, 0x10000, 0x1000000);
        t.Check("uiClient.playerCount", count && count == T.players + 8, "the count is not after the list");
    }
    t.Fixed("player.record", "names", 0x240, "the player list's entries: 0x240 bytes, id +0x00, name text +0xc0, else +0xd8 (as the map mod)");
    T.altars = t.Code("uiClient.altars", "altars", kAltars1, 2, kAltars2, 2, 0x10000, 0x1000000);
    t.Fixed("altar.record", "altars", 0xbc8, "the altar list's records: 0xbc8 bytes, +0x28 altars of 0x48 (+0x28 fixed-point position, "
                                             "+0x40 the preferred spawn flag)");
    T.markersA = t.Code("uiClient.markersA", "places", kMarkersA1, 2, kMarkersA2, 2, 0x10000, 0x1000000);
    T.markersB = t.Code("uiClient.markersB", "places", kMarkersB1, 2, kMarkersB2, 2, 0x10000, 0x1000000);
    t.Fixed("marker.record", "places", 0xa0, "map markers: 0xa0 bytes, +0x10 fixed-point position, +0x30 icon hash, +0x68 name text "
                                             "(as the map mod and Embervale)");

    // ---- the portal renderer ----
    T.begin = t.Function("fn.BeginWidget", "render", kBegin);
    T.end = t.Function("fn.EndWidget", "render", kEnd);
    T.setSize = t.Function("fn.SetSize", "render", kSetSize);
    T.beginLayer = t.Function("fn.BeginLayer", "render", kBeginLayer);
    T.endLayer = t.Function("fn.EndLayer", "render", kEndLayer);
    T.named = t.Function("fn.Named", "render", kNamed);
    T.opaque = t.Function("fn.Opaque", "render", kOpaque);
    T.beginLabel = t.Function("fn.BeginLabel", "render", kBeginLabel);
    T.endLabel = t.Function("fn.EndLabel", "render", kEndLabel);
    T.uiCtx = t.Function("fn.UiContext", "render", kUiCtx);
    T.image = t.Function("fn.Image", "render", kImage);
    T.drawImage = t.Function("fn.DrawImage", "render", kDrawImage);
    T.drawReal = T.drawImage ? T.drawImage + 11 + [&] { int32_t r = 0; s.read(T.drawImage + 7, &r, 4); return r; }() : nullptr;
    if (!StartsWith(t, T.drawReal, kDrawReal)) T.drawReal = nullptr;
    t.Derived("fn.DrawImageReal", "render", Rva(t, T.drawReal), "DrawImage's thunk leads to other code");
    T.drawImageSubUv = t.Function("fn.DrawImageSubUv", "render", kDrawImageSubUv);
    T.createDynamicTexture = t.Function("fn.CreateDynamicTexture", "render", kCreateDynamicTexture);
    T.nineSlice = t.Function("fn.NineSlice", "prompts", kNineSlice);
    T.hintRow = t.Function("fn.HintRow", "prompts", kHintRow);
    T.hintStyleInit = t.Function("fn.HintStyleInit", "prompts", kHintStyleInit);
    T.bindingRow = t.Function("fn.BindingRow", "prompts", kBindingRow);
    t.Fixed("hint.record", "prompts", 0xc4, "an action's binding record (0xc4 bytes); a hint style's +0x54 key size, +0x58 label");
    T.loca = t.Function("fn.LocaText", "words", kLoca);
    T.bundle = t.Code("g.uiAssets", "render", kTile, 14, kFocus, 14, 0x10, 0x1000);
    const char* B = "keen::FbUiBundle";
    T.assetCircle = t.Field("assets.circle", "render", B, "primitives.circle");
    T.assetSoftGlow = t.Field("assets.circleSoftGlow", "render", B, "primitives.circleSoftGlow");
    T.assetRingGlow = t.Field("assets.ringSoftGlow", "render", B, "primitives.ringSoftGlow");
    T.assetBoxInnerGlow = t.Field("assets.boxInnerGlow", "render", B, "primitives.boxInnerGlow");
    T.assetGlowBoxSmall = t.Field("assets.glowBoxSmall", "render", B, "primitives.glowBoxSmall");
    T.assetRoundedBox = t.Field("assets.roundedBoxSmall", "render", B, "primitives.roundedBoxSmall");
    T.assetSmallText = t.Field("assets.smallText", "render", B, "namedStyles.defaultStyle");
    T.assetStyleOutline = t.Field("assets.smallTextOutline", "render", B, "namedStyles.defaultStyleOutline");
    t.Fixed("ui.style", "render,prompts", 0x58, "a character style is 0x58 bytes (copied whole for the prompt style)");
    T.locaLegendary = t.Field("loca.legendary", "words", B, "locatags.rpgTerms.rarityLegendary");
    T.assetEmotes = t.Field("assets.emotes", "dev", B, "emotes");
    T.playUiSound = t.Function("fn.PlayUiSound", "dev", kPlayUiSound);
    T.fastTravelSound = t.Code1("assets.fastTravelSound", "dev", kFastTravelSound, 0x15, 4, 1, 0x20000);

    // ---- travel, keeping areas, water (also on the dedicated server) ----
    ResolveTravel(t);
    T.destroy = t.Function("fn.EntityDestroy", "dev", kDestroy);
    T.entityIndex = CallAt(t, "fn.EntityIndex", "dev", T.destroy, 0x45);
    T.queueDestroy = t.Function("fn.QueueDestroy", "dev", kQueueDestroy);
    ResolveWater(t);

    // ---- native rendering: every function and guard of portal_natives_table.h ----
    {
        struct Def {
            const char* name;
            const char* signature;
            uint32_t offset;
            bool follow;
        };
#define TP_LAYOUT_NATIVE_DEF(name, signature, offset, follow, key) {"native." #name, signature, offset, follow != 0},
        static const Def kDefs[] = {PORTAL_NATIVE_TABLE(TP_LAYOUT_NATIVE_DEF)};
#undef TP_LAYOUT_NATIVE_DEF
        for (size_t i = 0; i < kNativeCount; ++i) {
            const Def& d = kDefs[i];
            uint8_t* at = t.Function(d.name, "native", d.signature, int(d.offset));
            if (at && d.follow) {
                at = t.CallTarget(at);
                t.Check(d.name, at != nullptr, "no call there");
            }
            T.native[i] = at;
        }
    }
    // the render structures (each read twice from code; the wildcarded natives guards must read the same)
    T.viewModels = t.Code("view.models", "native", kViewModels1, 2, kViewModels2, 2, 0x10, 0x1000);
    T.viewState = t.Code("view.state", "native", kViewState1, 2, kViewState2, 8, 0x10, 0x1000);
    T.viewResources = t.Code("view.resources", "native", kViewResources1, 2, kViewResources2, 2, 0x10, 0x1000);
    T.viewResolution = t.Code("view.resolution", "native", kViewResolution1, 2, kViewResolution2, 2, 0x10, 0x1000);
    T.stateRenderSize = t.Code("viewState.renderSize", "native", kRenderSize1, 3, kRenderSize2, 2, 0x10, 0x1000);
    T.stateFullSize = t.Code("viewState.fullSize", "native", kFullSize1, 2, kFullSize2, 2, 0x10, 0x1000);
    T.stateFrameTime = t.Code1("viewState.frameTime", "native", kFrameTime, 2, 4, 0x10, 0x1000);
    T.stateScale = t.Code("viewState.scale", "native", kScale1, 3, kScale2, 2, 0x10, 0x1000);
    t.Check("viewState.frameTime", T.stateFrameTime && T.stateFrameTime + 4 == T.stateScale, "not just before the scale");
    T.graphicsLock = t.Code("graphics.lock", "native", kLock1, 2, kLock2, 2, 0x100, 0x10000);
    T.graphicsPending = t.Code("graphics.pending", "native", kPending1, 2, kPending2, 2, 0x100, 0x10000);
    T.graphicsFree = t.Code("graphics.free", "native", kFree1, 2, kFree2, 2, 0x100, 0x10000);
    T.graphicsStagingHeap = t.Code("graphics.stagingHeap", "native", kStaging1, 2, kStaging2, 2, 0x100, 0x10000);
    T.graphicsUploadPool = t.Code("graphics.uploadPool", "native", kUpload1, 2, kUpload2, 2, 0x100, 0x10000);
    {
        const uint64_t staging = t.At("native.guard_590.staging", "native", T.native[kNative_guard_590], 0, "48 8D 8F ?? 05 00 00", 3);
        const uint64_t upload = t.At("native.guard_590.upload", "native", T.native[kNative_guard_590], 12, "48 8D 8F ?? 05 00 00", 3);
        const uint64_t lock = t.At("native.rva_fe8740.lock", "native", T.native[kNative_rva_fe8740], 35, "48 8D 99 ?? 07 00 00", 3);
        const uint64_t pending = t.At("native.rva_fe8740.pending", "native", T.native[kNative_rva_fe8740], 60, "48 8B 8E ?? 05 00 00", 3);
        const uint64_t freeList = t.At("native.rva_fe8740.free", "native", T.native[kNative_rva_fe8740], 88, "48 8D 8E ?? 05 00 00", 3);
        t.Check("graphics.stagingHeap", staging == T.graphicsStagingHeap, "the staging guard reads another field");
        t.Check("graphics.uploadPool", upload == T.graphicsUploadPool, "the staging guard reads another field");
        t.Check("graphics.lock", lock == T.graphicsLock, "the graphics release reads another field");
        t.Check("graphics.pending", pending == T.graphicsPending, "the graphics release reads another field");
        t.Check("graphics.free", freeList == T.graphicsFree, "the graphics release reads another field");
    }
    t.Check("view.models", T.viewModels && T.viewModels + 8 == T.viewState, "not just before the camera state");
    t.Fixed("view.buffers", "native", 0x100, "the view description and render view copies are 0x100-byte buffers (the game's are "
                                             "0xd0 and 0x100 since 12-01, 0xc4 and 0xf8 before): big enough for both builds");
    t.Fixed("native.fields", "native", 0x978, "the mesher's +0xc42b/+0xc42c/+0xc43c/+0xc4a8, the camera state's +0x978/+0xa50/+0x10c0, "
                                              "the device's +0x35300/+0x35304, the scene's +0x16a08/+0x16e28: each pinned by its own "
                                              "guard signature in portal_natives_table.h (a moved field loses its guard)");

    // ---- the scene probe ----
    {
        struct Def {
            const char* name;
            const char* signature;
            const char* features;
        };
#define TP_LAYOUT_PROBE_DEF(name, signature, features) {"probe." #name, signature, features},
        static const Def kDefs[] = {PORTAL_PROBE_TABLE(TP_LAYOUT_PROBE_DEF)};
#undef TP_LAYOUT_PROBE_DEF
        for (size_t i = 0; i < kProbeCount; ++i) T.probe[i] = t.Function(kDefs[i].name, kDefs[i].features, kDefs[i].signature);
        uint8_t* flag = T.probe[kProbe_instanceFlag];
        T.instanceMark = StartsWith(t, flag ? flag + 0x28 : nullptr, "48 8B D0 48 8B CB E8") ? t.CallTarget(flag + 0x2e) : nullptr;
        t.Derived("fn.InstanceMark", "liveActors", Rva(t, T.instanceMark), flag ? "no call there" : "function not found");
        // the three effect pass calls go to the same function
        {
            uint8_t* v0 = T.probe[kProbe_vfx0] ? t.CallTarget(T.probe[kProbe_vfx0] + 12) : nullptr;
            uint8_t* v1 = T.probe[kProbe_vfx1] ? t.CallTarget(T.probe[kProbe_vfx1] + 12) : nullptr;
            uint8_t* v2 = T.probe[kProbe_vfx2] ? t.CallTarget(T.probe[kProbe_vfx2] + 16) : nullptr;
            t.Check("probe.vfx0", v0 && (v0 == v1 || v0 == v2), "the effect pass calls go elsewhere");
            t.Check("probe.vfx1", v1 && (v1 == v0 || v1 == v2), "the effect pass calls go elsewhere");
            t.Check("probe.vfx2", v2 && (v2 == v0 || v2 == v1), "the effect pass calls go elsewhere");
        }
        // the probe's functions that are also natives must be the same
        t.Check("probe.sceneIbl", T.probe[kProbe_sceneIbl] && T.probe[kProbe_sceneIbl] == T.native[kNative_rva_1122c0],
                "not the native's function");
        t.Check("probe.terrainRequest", T.probe[kProbe_terrainRequest] && T.probe[kProbe_terrainRequest] == T.native[kNative_rva_10c3580],
                "not the native's function");
        t.Fixed("probe.fields", "live", 0x1140, "the camera state's size (0x1140) and the probe's own reads of the scene, the mirrors and the "
                                                "effects: checked live with fault guards; the signatures pin the functions that make them");
    }

    // ---- casting: the player input from the game's types ----
    {
        const char* D = "keen::ecs::ClientPlayerInputData";
        T.inputStick = t.Field("ClientPlayerInputData.movementStick", "cast", D, "movementStick");
        T.inputStickMode = t.Field("ClientPlayerInputData.movementStickInputMode", "cast", D, "movementStickInputMode");
        T.inputDigital = t.Field("ClientPlayerInputData.digitalInput", "cast", D, "digitalInput");
        const char* names[] = {"Evade", "Jump", "HeadDive", "Glider", "Sprint"};
        uint64_t locked = 0, jump = 0;
        for (const char* n : names) {
            char label[64];
            std::snprintf(label, sizeof(label), "PlayerInputType.%s", n);
            const uint64_t bit = t.Enum(label, "cast", "keen::ecs::PlayerInputType", n);
            t.Check(label, bit < 64, "not a bit of the digital input");
            if (bit < 64) {
                locked |= 1ull << bit;
                if (!strcmp(n, "Jump")) jump = 1ull << bit;
            }
        }
        T.inputJump = jump;
        T.inputLocked = locked;
        t.Fixed("cast.graph", "cast", 0xfd0, "the animation graph: world +0x628 system (+0x78 count), graphs of 0xfd0 (+0x5e0 stack, +0x638 "
                                             "state 102); the actor state component's +0xbf8/+0xbd0/+0xbd8/+0x1b1");
    }
    Finish(t);
}

} // namespace tp_layout
