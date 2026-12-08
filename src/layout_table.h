#pragma once
// Town Portal's game layout: every game value it depends on, found in the running build by layout::Table (layout.h;
// tools/patchsim/DESIGN.md). The same Resolve runs in the game (client and dedicated server) and in the offline replay
// (tools/patchsim/replay). A value that is not found is missing, never a stale number: the features that need it switch
// off, the rest of the mod runs.
#include "layout.h"
#include "portal_natives_table.h"
#include "portal_probe_table.h"

namespace tp_layout {

// The native functions and layout guards (portal_natives_table.h) and the scene probe's functions and call sites
// (portal_probe_table.h), by their place in those tables.
#define TP_LAYOUT_NATIVE_INDEX(name, signature, offset, follow, key) kNative_##name,
enum NativeIndex { PORTAL_NATIVE_TABLE(TP_LAYOUT_NATIVE_INDEX) kNativeCount };
#undef TP_LAYOUT_NATIVE_INDEX
#define TP_LAYOUT_PROBE_INDEX(name, signature, features) kProbe_##name,
enum ProbeIndex { PORTAL_PROBE_TABLE(TP_LAYOUT_PROBE_INDEX) kProbeCount };
#undef TP_LAYOUT_PROBE_INDEX

struct Layout {
    // ---- the UI: the map's input function (the UI root), the command loop, the dispatcher, the play step ----
    uint8_t *mapTail, *loop, *dispatch, *play;
    void** g;                                   // the UI root: *G + 0xd0 = the UI state, *G + 0xc8 = the UI assets
    uint64_t appUi, uiGameClient, uiClient;     // app -> UI; UI -> the game client; game client + this = the UI client
    uint64_t textEdit;                          // UI state: a text field is typed in
    // ---- chat (portals on servers) ----
    uint8_t cmdSendChat;                        // the UI command number, from the dispatcher's own cases
    uint64_t chatAllowed;                       // game client: text chat allowed
    // ---- the world: positions, the local player ----
    uint64_t clientWorld, clientPlayer, clientStorage, worldPlayerPos, uiStatePlayerPos, uiPos, uiView;
    uint64_t areaReady, fogType, bigDungeon;    // game client: the ready-for-gameplay latch; player state: Shroud, Hollow Halls
    // ---- altars, places, players (UI client) ----
    uint64_t altars, markersA, markersB, players;
    // ---- the portal renderer (UI) ----
    uint8_t *begin, *end, *setSize, *beginLayer, *endLayer, *named, *opaque, *beginLabel, *endLabel, *uiCtx, *image;
    uint8_t *drawImage, *drawReal, *drawImageSubUv, *nineSlice, *loca, *hintRow, *hintStyleInit, *bindingRow, *createDynamicTexture;
    uint64_t bundle;                            // G -> keen::FbUiBundle
    uint64_t assetCircle, assetSoftGlow, assetRingGlow, assetBoxInnerGlow, assetGlowBoxSmall, assetRoundedBox;
    uint64_t assetSmallText, assetStyleOutline, assetEmotes, locaLegendary;
    uint8_t* playUiSound;                       // dev
    uint64_t fastTravelSound;                   // dev: bundle + this = the map's fast travel sound
    // ---- travel (client and server) ----
    uint8_t *player, *apply, *next, *entity, *dirty, *ray, *physicsRay, *queueTeleport, *notifyTeleport, *getComponent;
    uint8_t *receive, *chatAppend, *ground;
    uint8_t *playerFirst, *playerMore, *applyFirst, *applyMore; // the iterator calls redirected
    uint64_t physics;                           // the player system's physics accessor
    uint8_t *observers, *despawnCall, *gather, *unload;
    uint8_t *destroy, *entityIndex, *queueDestroy; // dev
    // ---- portal water ----
    uint8_t *waterRegister, *waterToggle, *inWater, *serverUpdate;
    uint64_t simOffset;
    // ---- native rendering: functions, guards, and the render structures ----
    uint8_t* native[kNativeCount];
    uint64_t viewModels, viewState, viewResources, viewResolution;
    uint64_t stateRenderSize, stateFullSize, stateFrameTime, stateScale;
    uint64_t graphicsLock, graphicsPending, graphicsFree, graphicsStagingHeap, graphicsUploadPool;
    // ---- the scene probe (live view, portal pictures) ----
    uint8_t* probe[kProbeCount];
    uint8_t* instanceMark;                      // the call in the instance flag function
    // ---- casting: the player input ----
    uint64_t inputStick, inputStickMode, inputDigital, inputJump, inputLocked;
    // ---- features ----
    bool ui, render, prompts, words, chat, areaReadyOn, shroud, dungeon, position, altarsOn, places, names, travel, keepAreas,
        water, nativeOn, live, liveEffects, liveActors, liveMemory, liveDetail, inFrame, hide, cast, dev;
};

extern Layout T;

void ResolveClient(layout::Table& t);
void ResolveServer(layout::Table& t);

} // namespace tp_layout
