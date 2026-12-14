"""Build the public release archive: dist/TownPortals-<version>.zip with client/ and server/.

client/: the Greeneye loader (dbgcore.dll) and greeneye/town-portal with the mod, its voice
lines, default pictures, loading-screen map and share-snapshots.enabled (snapshot sharing on).
server/: the loader and the mod for a dedicated server. No personal settings, saved snapshots
or logs. The archive is checked against a manifest after writing.
"""
import hashlib
import json
import pathlib
import shutil
import zipfile

root = pathlib.Path(__file__).resolve().parents[1]
version = json.loads((root / "mod.json").read_text())["version"]
name = f"TownPortals-{version}"
destination = root / "dist" / name
if destination.exists():
    shutil.rmtree(destination)
destination.mkdir(parents=True)
dll = root / "bin/loader/town-portal.dll"
assert json.loads((root / "bin/loader/mod.json").read_text())["version"] == version, "build.bat first"
# The Greeneye loader this release ships.
import os
# GREENEYE_LOADER: a released loader copy to ship instead of GreeneyeLoader\bin's newest build.
loader = pathlib.Path(r"C:\Users\vansa\EnshroudedMods\GreeneyeLoader\bin\dbgcore.dll")
shipped = pathlib.Path(os.environ["GREENEYE_LOADER"]) if os.environ.get("GREENEYE_LOADER") else None
# The newest loader: the version GreeneyeLoader's source names (src/loader.h GL_VERSION), built.
import re
loader_version = re.search(r'#define GL_VERSION "([0-9.]+)"', (loader.parents[1] / "src/loader.h").read_text()).group(1)
assert f"Greeneye Loader {loader_version}".encode() in loader.read_bytes() or loader_version.encode() in loader.read_bytes(), \
    f"GreeneyeLoader\\bin\\dbgcore.dll is not loader {loader_version}; run GreeneyeLoader\\build.bat"
source_root = loader.parents[1]  # GreeneyeLoader: its version and Linux files
if shipped:
    loader = shipped
for side in ("client", "server"):
    folder = destination / side / "greeneye/town-portal"
    folder.mkdir(parents=True)
    shutil.copy2(dll, folder / dll.name)
    shutil.copy2(root / "bin/loader/mod.json", folder / "mod.json")
    shutil.copy2(loader, destination / side / "dbgcore.dll")
    # greeneye/linux/: the Linux guide and the chain example (GreeneyeLoader/tools/linux_files.py)
    for linux_name in ("LINUX.txt", "dinput8-chain.ini.example"):
        (destination / side / "greeneye/linux").mkdir(parents=True, exist_ok=True)
        shutil.copy2(source_root / "dist/linux" / linux_name, destination / side / "greeneye/linux" / linux_name)
client = destination / "client/greeneye/town-portal"
(client / "share-snapshots.enabled").touch()
for source in sorted((root / "assets/voice").rglob("*.wav")):
    target = client / "voice" / source.relative_to(root / "assets/voice")
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)
biomes = sorted((root / "assets/biomes").glob("*.jpg"))
assert len(biomes) == 16, f"expected 16 default pictures in assets/biomes, found {len(biomes)}"
(client / "biomes").mkdir()
for source in biomes:
    shutil.copy2(source, client / "biomes" / source.name)
# The map lettered per language: map-<code>.jpg (tools/map/letter_map.py).
lettered = tuple(sorted(p.name for p in (root / "assets/map").glob("map-*.jpg")))
map_files = ("map.jpg", *lettered, "backdrop.jpg", "altar.png", "altar-base.png", "altar-flame.png")
(client / "map").mkdir()
for file in map_files:
    shutil.copy2(root / "assets/map" / file, client / "map" / file)
# The portal's ambient sound (portal_ambient.cpp reads greeneye/town-portal/portal-ambient.wav).
shutil.copy2(root / "assets/sounds/portal-ambient.wav", client / "portal-ambient.wav")
# The easter egg's pictures (tools/easter/make_easter.py).
easter = sorted((root / "assets/easter").glob("*.jpg"))
assert len(easter) == 5, f"expected 5 easter egg pictures in assets/easter, found {len(easter)}"
(client / "easter").mkdir()
for source in easter:
    shutil.copy2(source, client / "easter" / source.name)
shutil.copy2(root / "tools/release-readme.txt", destination / "README.txt")

manifest = {
    str(p.relative_to(destination)).replace("\\", "/"): hashlib.sha256(p.read_bytes()).hexdigest()
    for p in sorted(destination.rglob("*")) if p.is_file()
}
(destination / "SHA256.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
archive = destination.parent / (name + ".zip")  # not with_suffix: the version has dots
archive.unlink(missing_ok=True)
with zipfile.ZipFile(archive, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for p in sorted(destination.rglob("*")):
        if p.is_file():
            z.write(p, p.relative_to(destination).as_posix())
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    names = z.namelist()
    for filename, digest in manifest.items():
        assert hashlib.sha256(z.read(filename)).hexdigest() == digest, filename
    for side in ("client", "server"):
        assert z.read(f"{side}/greeneye/town-portal/town-portal.dll") == dll.read_bytes()
    assert sorted(n for n in names if "/biomes/" in n) == sorted(f"client/greeneye/town-portal/biomes/{b.name}" for b in biomes)
    assert all(f"client/greeneye/town-portal/map/{f}" in names for f in map_files)
    assert not any(n.endswith((".ini", ".tps", ".bin", ".log")) for n in names)
print(f"Verified {archive} ({archive.stat().st_size:,} bytes; {len(manifest)} files)")
print(f"town-portal.dll SHA256: {hashlib.sha256(dll.read_bytes()).hexdigest()}")
