#pragma once
// Places in the game's render structures the live view and the portal pictures use. Read from the running build by
// the layout table (layout_table.cpp: each from two code sites, cross-checked against the natives' guards); a build
// that moves them so they are not found again turns native rendering off instead of using stale numbers. The numbers
// in the comments are the 12-01 build's (6b0edfc6) and, after "before", the 11-04 build's.
#include <cstddef>
#include "layout_table.h"

namespace portal {
// The render view (made by the game's view create, 0x100 bytes; 0xf8 up to the 11-04 build, every field from +0x98
// on moved by 8): its model scene, its camera state, its resources and its resolution (intermediate images).
inline const uint64_t& kViewModels = tp_layout::T.viewModels;         // 0xa0, 0x98 before
inline const uint64_t& kViewState = tp_layout::T.viewState;           // 0xa8, 0xa0 before
inline const uint64_t& kViewResources = tp_layout::T.viewResources;   // 0xc0, 0xb8 before
inline const uint64_t& kViewResolution = tp_layout::T.viewResolution; // 0xf0, 0xe8 before
// The view description the game's view create copies (0xd0 bytes, 0xc4 before; the 8 new bytes are past +0x9c, so
// the fields this mod sets, +4 create flags, +0x40 features, +0x4c/+0x50 size, +0x54 scale, did not move). The mod's
// copy is a 0x100-byte buffer, big enough for both (layout_table.cpp "view.buffers").
inline constexpr size_t kViewDescriptionSize = 0x100;
// The view's camera state (0x1140 bytes, unchanged size; its fields +0x7c..+0xd0 moved by 0xc, +0x120 and above did
// not): the rendered size per frame slot (u32 width, height), the full size (u64 width | height << 32), the game's
// frame time measure and its dynamic resolution scale.
inline const uint64_t& kStateRenderSize = tp_layout::T.stateRenderSize; // 0xa8, 0x9c before
inline const uint64_t& kStateFullSize = tp_layout::T.stateFullSize;     // 0xb8, 0xac before (read by the render scale call)
inline const uint64_t& kStateFrameTime = tp_layout::T.stateFrameTime;   // 0xc0, 0xb4 before
inline const uint64_t& kStateScale = tp_layout::T.stateScale;           // 0xc4, 0xb8 before
// The graphics device (context + 8): unchanged up to +0x488, +0x48c..+0x497 moved by 4, everything from +0x498 by 8.
inline const uint64_t& kGraphicsLock = tp_layout::T.graphicsLock;               // CRITICAL_SECTION, 0x718, 0x710 before
inline const uint64_t& kGraphicsPending = tp_layout::T.graphicsPending;         // 0x588, 0x580 before
inline const uint64_t& kGraphicsFree = tp_layout::T.graphicsFree;               // 0x518, 0x510 before
inline const uint64_t& kGraphicsStagingHeap = tp_layout::T.graphicsStagingHeap; // 0x590, 0x588 before
inline const uint64_t& kGraphicsUploadPool = tp_layout::T.graphicsUploadPool;   // 0x5d8, 0x5d0 before
} // namespace portal
