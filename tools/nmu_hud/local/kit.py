"""Build the offline tool kit on a clean Actions checkout. No game directory argument."""
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tomllib
import zipfile

import build_local as local

# Paths are relative to the public commit. Do not package a working directory.
PORT = local.PORT.as_posix()
SOURCES = ["LICENSE", "CREDITS.md", "PUBLISHING.md", "libs/N64Recomp", "exe/patches/toolchain-win.cmake"]
SOURCES.append("mod/src/font8x8.h")  # arcade_startup_status.cpp uses this public-domain font
SOURCES += [PORT + "/" + f for f in (
    "CMakeLists.txt", "COPYING", "nomercy.toml", "recompcontrollerdb.txt", "icons", "include",
    "assets/nmu_hud", "lib", "src", "syms", "third_party", "tools/romhack/list_repaired_functions.py",
    *(f"tools/{name}.py" for name in local.FIXES))]
SOURCES += [":(exclude)" + PORT + "/third_party/" + f for f in ("dav1d-src", "ffmpeg-src/*.tar.xz*")]


def source_zip(out, revision="HEAD"):
    subprocess.run(["git", "archive", "--format=zip", "-o", out, revision, *SOURCES], check=True)
    with zipfile.ZipFile(out) as z:
        for path in z.namelist():
            if Path(path).suffix.lower() in (".z64", ".n64", ".v64", ".pak", ".nrm", ".sav", ".bin",
                                             ".dll", ".exe", ".zip", ".rar", ".srm", ".iso"):
                raise ValueError("Unexpected source file: " + path)
            if {"RecompiledFuncs", "mod_aot", "roms", "saves", "private", ".git"} & set(Path(path).parts):
                raise ValueError("Private path in source archive: " + path)
        for name in ("nmu_live_data.json", "nmu_hud_config.json", "plate.png", "type.png", "w.png", "l.png",
                     "empty.png", "d.png", "nc.png"):
            local.require(z.getinfo(PORT + "/assets/nmu_hud/" + name).file_size > 0, "Missing HUD asset")


def smoke_translation(cli, port, log):
    # CI-only synthetic functions, never staged. No game instructions or ROM input.
    # Each function simply returns except for the minimum call and comparison
    # patterns needed by the public readd_hand_edits.py. Exercise the actual
    # six-engine code and symbol table, including the overlay-specific audit.
    image = bytearray(local.SIZE)
    sections = tomllib.loads((port / "syms/dump.toml").read_text(encoding="utf-8"))["section"]
    for section in sections:
        for f in section["functions"]:
            struct.pack_into(">I", image, section["rom"] + f["vram"] - section["vram"], 0x03E00008)
    header = (port / "src/main/six_blob.h").read_text(encoding="utf-8")
    words = re.findall(r"0x([0-9A-Fa-f]{8})", header.split("= {", 1)[1])
    for i, word in enumerate(words):
        struct.pack_into(">I", image, 0x1FF0000 + 4*i, int(word, 16))

    def call(address):
        return 0x0C000000 | ((address & 0x0FFFFFFF) >> 2)

    for addr, instructions in ((0x80002FA4, [call(0x80002BB4), 0]),
                               (0x80022CEC, [call(0x80021B10), 0]),
                               (0x800024F8, [0xC60C0018, 0x4620B03C, 0x4620B03C])):
        for i, word in enumerate(instructions + [0x03E00008, 0]):
            struct.pack_into(">I", image, addr - 0x80000400 + 0x1000 + 4*i, word)
    local.generate(port, image, cli, log)


def main(temp):
    kit = temp / "kit"
    work = temp / "validate"
    work.mkdir()
    log = work / "compile.log"
    source_zip(kit / "source.zip")
    with zipfile.ZipFile(kit / "source.zip") as z:
        z.extractall(work)
    tools, cmake = local.unpack_tools(kit, work)
    port = work / local.PORT
    ninja = work / "ninja.exe"
    cli_dir = work / "cli"
    print("Building N64RecompCLI from the public sources", flush=True)
    local.run([cmake, "-S", work / "libs/N64Recomp", "-B", cli_dir, "-G", "Ninja",
               "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_MAKE_PROGRAM=" + ninja.as_posix(),
               "-DCMAKE_TOOLCHAIN_FILE=" + (work / "exe/patches/toolchain-win.cmake").as_posix(),
               "-DCMAKE_CXX_FLAGS=-include cstdlib -include cstdint -include algorithm -include cstring"],
              work, log)
    local.run([ninja, "-C", cli_dir, "-j3", "N64RecompCLI"], work, log)
    cli = kit / "N64Recomp.exe"
    shutil.copyfile(cli_dir / cli.name, cli)
    smoke_translation(cli, port, log)
    # CI only checks the DLL import-library method on a public DLL. No player files.
    local.import_lib(work / "SDL2-2.30.3/lib/x64/SDL2.dll", "SDL2", tools, work, log)
    local.require((work / "libSDL2.a").stat().st_size > 0, "SDL import failed")
    ff = work / "ffmpeg"
    local.ffmpeg_headers(port, ff)
    local.configure(port, work, cmake, ff, log)
    print("Compiling real game translation units without linking any game", flush=True)
    objects = ["main", "arcade_view", "arcade_view_d3d12", "arcade_media_decode", "arcade_startup_status", "register_overlays",
               "nmu_hud/data", "nmu_hud/nmu_hud", "nmu_hud/recent_form"]
    local.run([ninja, "-C", work / "build", "-j3",
               *(f"CMakeFiles/NoMercyRecompiled.dir/src/main/{obj}.cpp.obj" for obj in objects)], work, log)

    for name in ("Build-NMU.ps1", "build_local.py"):
        shutil.copyfile(Path(__file__).with_name(name), kit / name)
    shutil.copyfile("docs/nmu_hud/WINDOWS_YEREL_DERLEME.md", kit / "KURULUM_TR.md")
    (kit / "SOURCE_COMMIT.txt").write_bytes(subprocess.check_output(["git", "rev-parse", "HEAD"]))
    digests = {}
    for path in kit.iterdir():
        if path.is_file():
            with path.open("rb") as f:
                digests[path.name] = hashlib.file_digest(f, "sha256").hexdigest()
    (kit / "sha256.json").write_text(json.dumps(digests, indent=2), encoding="utf-8")
    print(f"::notice::Synthetic translation and repairs, import library and {len(objects)} native game objects passed. No match run.")


if __name__ == "__main__":
    try:
        main(Path(sys.argv[1]).resolve())
    except Exception as error:
        print("::error::" + str(error).replace("\n", " ")[:350])
        raise
