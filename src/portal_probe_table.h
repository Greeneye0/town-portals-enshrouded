#pragma once
// The scene probe's game functions and call sites (portal_scene_probe.cpp Init), found by layout_table.cpp so the
// offline replay checks them too. Name, signature, the features that need it. vfx2's stack slot is wildcarded (it
// moved in the 12-03 hotfix); the three effect pass calls must go to the same function (layout_table.cpp).
#include "portal_native_signatures.h"
#include "portal_snapshot_hide.h"
#define PORTAL_PROBE_TABLE(X) \
    X(effectPlace, "48 83 EC 28 4D 8B C8 4C 8B D1 85 D2 0F 84 ?? ?? ?? ?? 44 0F B7 C2 4C 3B 41 58 0F 83 ?? ?? ?? ?? 4B 8D 0C 40 4D 8B 42 50 48 C1 E1 06 42 39 54 01", "liveEffects") \
    X(effectSettings, "85 D2 0F 84 ?? ?? ?? ?? 48 89 74 24 20 57 48 83 EC 20 48 8B F9 49 8B F0 0F B7 CA 48 3B 4F 58 0F 83 ?? ?? ?? ?? 48 89 5C 24 30 48 8D 1C 49 48 C1 E3 06 48 03 5F 50", "liveEffects") \
    X(strictAlloc, "40 53 48 83 EC 40 48 8B 01 4C 8D 54 24 30 4D 8B D8 66 C7 44 24 30 03 02 48 8B 58 08 41 0F B6 01", "liveMemory") \
    X(poolAlloc, "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 20 4C 89 44 24 18 57 41 56 41 57 48 83 EC 60 48 8D A9 F8 00 00 00 48 8B F9 48", "liveMemory") \
    X(tableFill, "4C 8B C8 C7 44 24 20 FF FF FF FF 45 33 C0 48 8D 55 60 49 8B CC E8 ?? ?? ?? ??", "liveEffects") \
    X(taskSystem, "40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 C8 FB FF FF 48 81 EC 38 05 00 00", "liveMemory") \
    X(fogAtlas, "48 89 4C 24 08 55 53 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 E1 48 81 EC 98 00 00 00 48 8B 02", "liveMemory") \
    X(glowPre, "48 8B D1 48 8D 8D F0 84 00 00 88 85 B1 0C 00 00 E8 ?? ?? ?? ??", "inFrame") \
    X(vfx0, "8D F0 84 00 00 0F 11 8D 60 5B 00 00 E8 ?? ?? ?? ??", "liveEffects") \
    X(vfx1, "85 10 69 00 00 0F 11 8D D0 68 00 00 E8 ?? ?? ?? ??", "liveEffects") \
    X(vfx2, "11 8D ?? ?? 00 00 48 8B D3 48 8D 8D F0 84 00 00 E8 ?? ?? ?? ??", "liveEffects") \
    X(preWater, "0F 10 8B 20 02 00 00 0F 11 8D 10 57 00 00 48 8B 90 70 6B 01 00 E8 ?? ?? ?? ??", "inFrame") \
    X(waterRaster, "48 8B 93 48 0B 00 00 4C 8D 85 80 2A 00 00 48 8D 8D F0 84 00 00 E8 ?? ?? ?? ??", "inFrame") \
    X(effectTick, "85 F0 84 00 00 F3 0F 11 85 7C 35 00 00 48 83 C1 08 48 8B 90 A8 09 00 00 E8 ?? ?? ?? ??", "liveEffects") \
    X(mipSolver, "48 8B C4 48 81 EC 98 00 00 00 48 8B 11 45 33 C9 44 89 4A 6C 44 39 4A 10", "liveDetail") \
    X(depthBegin, "48 89 5C 24 08 48 89 74 24 10 48 89 7C 24 18 55 48 8D AC 24 ?? ?? ?? ?? 48 81 EC B0 01 00 00 49 8B D8 4C 89 4C 24 30 48 8B FA 48 8B F1 33 D2 48 8D 4C 24 38 41 B8 18 01 00 00 E8", "inFrame") \
    X(instanceCreate, portal::sceneprobe::signatures::instanceCreate, "live") \
    X(instanceRemove, portal::sceneprobe::signatures::instanceRemove, "live") \
    X(instanceTransform, portal::sceneprobe::signatures::instanceTransform, "live") \
    X(plantZones, "48 8B 89 90 0A 00 00 48 85 C9 0F 85 ?? ?? ?? ?? C3", "liveActors") \
    X(instanceFlag, "48 89 5C 24 08 57 48 83 EC 20 41 0F B6 F8 48 8B D9 41 B0 01 E8 ?? ?? ?? ?? 48 85 C0 74 15 41 B0 02 40 88 B8 3C 01 00 00", "liveActors") \
    X(renderScale, "48 89 5C 24 10 48 89 6C 24 18 56 57 41 56 48 81 EC 80 00 00 00 48 8B 41 08 0F 57 C0 48 8B 99 ?? 00 00 00 48 8B E9 0F 29 74 24 70 0F 28 F1", "liveDetail") \
    X(effectCreate, "48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83 EC 20 48 8B 6A 08 48 8B FA 48 8B 52 28 49 8B F1 4D 8B D8 4C 8B F1 48 85 D2", "liveEffects") \
    X(effectDestroy, "85 D2 0F 84 ?? ?? ?? ?? 48 8B C4 56 57 48 81 EC E8 00 00 00 48 8B 71 08 48 8B F9 0F B7 CA 48 3B 4F 58 0F 83 ?? ?? ?? ?? 48 89 58 08", "liveEffects") \
    X(groupCreate, "40 55 53 56 41 57 48 8D 6C 24 C1 48 81 EC 88 00 00 00 48 8B 42 08 33 DB 48 0B 02 4C 8B FA 48 8B F1 48 89 5D D7 48 89 5D", "liveActors") \
    X(groupBind, "48 89 5C 24 18 48 89 6C 24 20 56 41 54 41 57 48 83 EC 20 45 33 E4 41 8B D8 4C 8B FA 48 8B F1 41 8B EC 45 85 C0 74 74 48", "liveActors") \
    X(groupPose, "85 D2 0F 84 ?? ?? ?? ?? 48 89 74 24 20 41 56 48 83 EC 30 48 8B F1 44 0F B7 CA 48 8B 89 E8 03 00 00 45 8B D1 49 D3 EA 4D", "liveActors") \
    X(groupDestroy, "85 D2 0F 84 ?? ?? ?? ?? 48 89 5C 24 20 57 48 83 EC 20 48 8B F9 8B DA 48 8B 89 E8 03 00 00 0F B7 D3 44 8B C2 49 D3 E8 48", "liveActors") \
    X(scope, portal::sceneprobe::signatures::scope, "live") \
    X(plan, portal::sceneprobe::signatures::plan, "live") \
    X(image, portal::sceneprobe::signatures::image, "live") \
    X(commit, portal::sceneprobe::signatures::commit, "live") \
    X(end, portal::sceneprobe::signatures::end, "live") \
    X(release, portal::sceneprobe::signatures::release, "live") \
    X(dimensions, portal::sceneprobe::signatures::dimensions, "live") \
    X(sceneReady, portal::sceneprobe::signatures::sceneReady, "live") \
    X(sceneIbl, portal::sceneprobe::signatures::sceneIbl, "live") \
    X(terrainRequest, portal::sceneprobe::signatures::terrainRequest, "live") \
    X(rootCreate, portal::sceneprobe::signatures::rootCreate, "live") \
    X(viewCreate, portal::sceneprobe::signatures::viewCreate, "live") \
    X(worldBind, portal::sceneprobe::signatures::worldBind, "live") \
    X(viewDestroy, portal::sceneprobe::signatures::viewDestroy, "live") \
    X(sceneTick, portal::sceneprobe::signatures::sceneTick, "live") \
    X(projectionDescriptor, portal::sceneprobe::signatures::projectionDescriptor, "live") \
    X(projectionMatrix, portal::sceneprobe::signatures::projectionMatrix, "live") \
    X(stateCreate, portal::sceneprobe::signatures::stateCreate, "live") \
    X(brickTreeCreate, "48 89 54 24 10 55 53 56 41 57 48 8D 6C 24 C1 48 81 EC B8 00 00 00 48 8B 01 4C 8B FA 41 B1 08", "liveDetail") \
    X(brickTreeDestroy, "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 48 8B 51 78 48 8B F9 48 85 D2 74 09 48 8B 49 70 E8", "dev") \
    X(render, "4C 89 44 24 18 55 53 56 57 41 55 41 56 41 57 48 8D AC 24 10 EF FF FF B8 F0 11 00 00", "live") \
    X(upscaleSite, "00 00 83 BF 80 02 00 00 20 0F 94 85 ?? ?? 00 00 E8 ?? ?? ?? ??", "inFrame") \
    X(hideThreshold, "F3 0F 10 B0 A4 14 00 00 F3 0F 5C B0 94 14 00 00 E8 ?? ?? ?? ??", "hide") \
    X(equipmentCall, portal::snapshot::hide::equipmentCall, "hide") \
    X(equipmentTarget, portal::snapshot::hide::equipmentTarget, "hide") \

