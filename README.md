# Town Portals for Enshrouded

Open a portal to your Flame Altar and travel back when you are ready.

## One ZIP for standalone and Kiln

Download **TownPortals-2.0.12.zip** from [Releases](https://github.com/Greeneye0/town-portals-enshrouded/releases/latest). Kiln is optional. Choose one method.

**Standalone** — Close the game and copy `dbgcore.dll` and the `greeneye` folder beside `enshrouded.exe`. Skip the `kiln` folder. Keep existing settings and saves. On Linux or Steam Deck, follow `LINUX.txt`. For a dedicated server, copy `dbgcore.dll` beside `enshrouded_server.exe` and put `mod.json` and `town-portal.dll` in `greeneye/town-portal`. Each player also installs the mod.

**Kiln** — Close the game. In your Kiln profile, choose **Add Mod** and select the unopened ZIP. Keep both entries enabled, even if their names match. Greeneye runs the mod and Kiln provides the controls. Kiln includes the Greeneye runtime by default. If you disabled it, include it again in the runtime installer. Launch through Kiln and enter a world before checking or changing settings. The main menu may show defaults until the first sync.

### Switching from standalone to Kiln

Back up `greeneye/town-portal` outside the game folder and leave the original folder in place. Keep the settings and player data. If moving all your manually installed Greeneye mods, move their standalone Greeneye loader (`dbgcore.dll` on Windows) to the backup before launching. Leave unrelated DLLs alone. If other mods still rely on that loader, check their requirements first. Follow the Kiln steps above and check your settings before cleaning up.

If you already used **Add Mod**, import the universal ZIP into the same profile. Keep both current entries enabled. Removing the Greeneye entry leaves only the controls.

*Saving your ass since 2026.*

Open a portal home from anywhere. Press **T**: after a short cast, a portal opens in front of you
and its twin beside your preferred Flame Altar. Step through, travel home, and come back the
same way. Multiplayer, every text in Enshrouded's 15 languages.

Download and full player notes: [Nexus Mods](https://www.nexusmods.com/enshrouded/mods/255) ·
the release zip on this repository's Releases page.

## Features

- **Live portals (2.0).** Each end shows the other side live through a second camera, like a
  window: movement, day and night, effects, water, and the people, animals and enemies near the
  far end (the host keeps the area round open portal ends loaded and sends what lives there).
  `LiveView=Off` brings back the 1.x snapshots with depth as you move. While the far side loads,
  the portal shows its last picture of the place, wavy; a soft hum plays near open portals.
- **Multiplayer.** Other players can use your portal and look through it. Dedicated servers run
  the server companion, which also sends a portal's far side.
- **A travel map.** While you travel, a painted world map shows the trip: your portal, your
  altar, and a path that grows as the destination loads.
- **Lighter portals** on low graphics settings (or `PortalQuality=Low`).
- **15 languages**, following the game's own language; voice lines when a portal can't open.

When portals close, settings, install steps and known limitations:
[tools/release-readme.txt](tools/release-readme.txt) (the README shipped in the zip).

## Building

Windows, Visual Studio 2022 Build Tools (x64), Python 3 with Pillow and NumPy.

```
build.bat        release build: bin\loader\town-portal.dll, then the offline tests
build-dev.bat    development build (bin-dev\loader) with the diagnostics bridge
python deploy.py copy the release build and its assets into the game folder (game closed)
python tools\package-release.py   the release zip in dist\
```

The mod runs under the Greeneye Loader (API 2, `src/greeneye.h`). Native addresses are found
by signature at start-up and checked against the installed game; a game update can need new
signatures (`tests/test_patches.cpp` checks them offline).

Generated sources: `tools/build-portal-shaders.py` (Vulkan SPIR-V from `src/shaders`, needs
glslang), `tools/map/*.py` (the loading-screen map, its labels and warp),
`tools/biome-shots/export_defaults.py` (the default pictures).

## Layout

- `src/main.cpp` gameplay: casting, travel, prompts, the portal list and multiplayer messages
- `src/portal_render.cpp` HUD: prompts, notices, the loading screen and its map
- `src/portal_scene_probe.cpp`, `portal_composite.inl`, `portal_snapshot_gpu.inl`: the in-frame
  portal renderer, the live view's second camera, snapshots and their GPU transfers
- `src/portal_travel.cpp`: travel, the host side (far-side relevance, areas kept loaded)
- `src/portal_ambient.cpp`: the hum near open portals
- `src/portal_snapshot_share.cpp`, `portal_snapshot_cache.cpp`: sharing pictures and the saved
  home picture
- `tests/` offline tests, run by `build.bat`

## Credits

- Testing: Lomack, our test guinea pig. Speedy recovery from the teleport accident!
- Cast animation: Quaternius, Universal Animation Library (CC0); see `assets/animations/SOURCE.md`.
- Portal sounds: made from "Whoosh Sci-Fi Portal" by virtualzero (Pixabay).
- Voice lines are AI-generated; the banner art and the loading-screen map are AI-generated.

## License

MIT, see [LICENSE](LICENSE). Enshrouded is © Keen Games; this is an unofficial fan mod.

## Building the optional controls

Run `kiln/build.ps1` with the .NET SDK and Kiln installed to build the optional controls. The standalone build needs neither.
