"""Private Windows build. Standard library only. No downloads, Git or deploy."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import struct
import subprocess
import sys
import tomllib
import zipfile

KIT = Path(__file__).resolve().parent
PORT = Path("exe/WWFNoMercyRecomp")
EXE = "Ultimate No Mercy.exe"
MOD = Path("assets/mods/nomercy_arcade.nrm")
HUD = Path("assets/nmu_hud")
SIZE = 32 * 1024 * 1024
SHA1 = "91cee3d096f4a76644d8b35b9aead6448909abd1"
FFMPEG = {"avformat": 62, "avcodec": 62, "avutil": 60, "swscale": 9, "swresample": 6}
FIXES = ("fix_stumps", "fix_switches", "fix_jraddend", "fix_backbranches",
         "fix_selfentry", "fix_labelslots", "readd_hand_edits", "audit_coresidency")


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def normalize(raw):
    """Convert N64 byte order in memory. File extension is not authoritative."""
    if len(raw) != SIZE:
        return None
    if raw[:4] == bytes.fromhex("80371240"):
        return raw
    if raw[:4] == bytes.fromhex("37804012"):
        width = 2
    elif raw[:4] == bytes.fromhex("40123780"):
        width = 4
    else:
        return None
    result = bytearray(SIZE)
    for i in range(width):
        result[i::width] = raw[width - i - 1::width]
    return result


def candidates(path):
    if path.suffix.lower() == ".zip":
        with zipfile.ZipFile(path) as z:
            for item in z.infolist():
                if item.file_size == SIZE and Path(item.filename).suffix.lower() in (".n64", ".v64", ".z64"):
                    with z.open(item) as f:
                        yield f.read(SIZE + 1)
    elif path.stat().st_size == SIZE:
        yield path.read_bytes()


def stock_rom(game, explicit):
    if explicit:
        paths = [explicit]
    else:
        paths = [game / "wwf.nomercy.us.z64"]
        for folder in (game / "roms", game):
            if folder.is_dir():
                paths.extend(p for p in folder.iterdir() if p.suffix.lower() in (".z64", ".v64", ".n64", ".zip"))
        if os.getenv("LOCALAPPDATA"):
            paths.append(Path(os.environ["LOCALAPPDATA"]) / "NoMercyRecompiled/wwf.nomercy.us.z64")
    for path in paths:
        if not path.is_file():
            continue
        try:
            for raw in candidates(path):
                stock = normalize(raw)
                if stock and hashlib.sha1(stock).hexdigest() == SHA1:
                    return stock
        except (OSError, RuntimeError, zipfile.BadZipFile):
            if explicit:
                raise
    raise ValueError("WWF No Mercy USA Rev 1 (32 MiB) bulunamadı veya SHA-1 eşleşmedi. -Rom ile orijinal dosyayı seçin.")


def patch_words(stock, table):
    """Mirror six_engine_init. Reject a truncated, reordered or mismatched table."""
    count = int(re.search(r"six_rom_patch\[(\d+)\]", table)[1])
    expected = int(re.search(r"six_rom_stock_fnv = (0x\w+?)ULL", table)[1], 16)
    words = re.findall(r"\{\s*0x(\w+),\s*0x(\w+)\s*\}", table)
    require(len(words) == count and count > 0, "Eksik altı kişilik motor tablosu.")
    fnv, last = 0xCBF29CE484222325, 0x3C
    out = bytearray(stock)
    for address, value in words:
        off = int(address, 16)
        require(last < off <= len(stock) - 4 and off % 4 == 0, "Motor tablosunda geçersiz ofset.")
        last = off
        for b in stock[off:off + 4]:
            fnv = ((fnv ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
        struct.pack_into(">I", out, off, int(value, 16))
    require(fnv == expected, "Motorun beklediği özgün kelimelerin FNV-1a değeri eşleşmedi.")
    return out


def six_image(stock, read):
    out = patch_words(stock, read("src/main/six_rompatch.h"))
    header = read("src/main/six_blob.h")
    words = re.findall(r"0x([0-9A-Fa-f]{8})", header.split("= {", 1)[1])
    require(len(words) == int(re.search(r"six_blob_words\[(\d+)\]", header)[1]), "Eksik six_blob.h.")
    blob = b"".join(bytes.fromhex(w) for w in words)
    sections = tomllib.loads(read("syms/dump.toml"))["section"]
    rw, = (s for s in sections if s["name"] == "rwblob")
    base = rw["rom"]
    require(base == 0x1FF0000 and rw["vram"] == 0x80780000 and 0 < rw["size"] <= len(blob)
            and out[base:base + len(blob)] == blob, "rwblob ve altı kişilik motor dosyaları uyuşmuyor.")
    return out


def check_game(game):
    for name in (EXE, "SDL2.dll", "FFmpeg-LICENSE.txt", "FFmpeg-BUILD.txt", MOD,
                 *(f"{lib}-{version}.dll" for lib, version in FFMPEG.items())):
        require((game / name).is_file(), f"Oyun klasöründe eksik dosya: {name}. 0.87.0 kurulumunu kontrol edin.")
    with zipfile.ZipFile(game / MOD) as z:
        require(z.getinfo("mod.json").file_size < 2**20, "Geçersiz mod.json.")
        manifest = json.loads(z.read("mod.json"))
        require(manifest.get("id") == "nomercy_arcade" and manifest.get("version") == "0.87.0"
                and {"mod_binary.bin", "mod_syms.bin"} <= set(z.namelist()),
                "Bu araç 0.87.0 nomercy_arcade.nrm gerektirir. Başka sürümle devam edilmeyecek.")


def check_paths(game, work):
    require(not work.exists() and work.parent.is_dir(), "-WorkDir yeni bir klasör olmalı. Üst klasör önceden var olmalı.")
    require(len(str(work)) <= 40 and re.fullmatch(r"[A-Za-z0-9_:/\\.-]+", str(work)),
            "Kısa ve boşluksuz yerel bir çalışma yolu seçin. Örnek C:/NMU1")
    for directory in (game, KIT):
        require(not work.is_relative_to(directory) and not directory.is_relative_to(work),
                "Çalışma dizini, oyun ve araç klasörlerinin dışında olmalı.")
    for parent in work.parents:
        require(not (parent / ".git").exists(), "Çalışma dizini Git deposunun dışında olmalı.")
    if os.name == "nt":
        import ctypes
        require(ctypes.windll.kernel32.GetDriveTypeW(work.anchor) == 3, "Sabit yerel disk kullanın.")
    for key in ("OneDrive", "OneDriveCommercial", "OneDriveConsumer"):
        if os.getenv(key):
            require(not work.is_relative_to(Path(os.environ[key]).resolve()), "OneDrive dışında yerel bir dizin seçin.")


def game_size(game):
    # Never follow a junction out of the install or share files via hard links.
    total = 0
    def fail(error):
        raise error
    for folder, dirs, files in os.walk(game, onerror=fail):
        for name in dirs + files:
            path = Path(folder) / name
            info = path.lstat()
            require(name.casefold() != ".git" and not stat.S_ISLNK(info.st_mode)
                    and not (getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT),
                    "Oyun klasöründe bağlantı veya Git dizini var. Bağımsız bir oyun kopyası kullanın.")
            total += info.st_size
    return total


def run(args, cwd, log):
    print("  " + " ".join(str(a) for a in args[:3]), flush=True)
    with log.open("ab") as stream:
        result = subprocess.run(args, cwd=cwd, stdout=stream, stderr=subprocess.STDOUT)
    if result.returncode:
        print(log.read_bytes()[-1300:].decode("utf-8", "replace"))
        raise RuntimeError(f"Komut başarısız ({result.returncode}). Yerel kayıt: {log}")


def generate(port, image, cli, log):
    with (port / "nomercy.z64").open("xb") as f:
        f.write(image)
    dest = port / "RecompiledFuncs"
    dest.mkdir()
    run([cli, "nomercy.toml"], port, log)
    require((dest / "recomp_overlays.inl").is_file() and (dest / "funcs.h").is_file()
            and "recomp_entrypoint" in (dest / "funcs_0.c").read_text(encoding="utf-8"),
            "N64Recomp çıktısı eksik.")
    for step in FIXES:
        flags = ["--six-engine"] if step == "audit_coresidency" else []
        run([sys.executable, "-I", f"tools/{step}.py", *flags], port, log)
    run([sys.executable, "-I", "tools/romhack/list_repaired_functions.py",
         "--toml", "nomercy.toml", "--recompiler", cli], port, log)
    repaired = (dest / "repaired_functions.txt").read_text(encoding="utf-8").splitlines()
    require(any(line and not line.startswith("#") for line in repaired), "Onarılan işlev listesi boş.")
    print("RecompiledFuncs hazır.", flush=True)


def ffmpeg_headers(port, ff):
    # The port pins FFmpeg 8.1.3. The two public configure results for little-endian x64.
    source = port / "third_party/ffmpeg-src/ffmpeg-8.1.3"
    for lib in FFMPEG:
        dst = ff / "include" / ("lib" + lib)
        shutil.copytree(source / dst.name, dst, ignore=shutil.ignore_patterns("*.c", "*.S", "*.asm"))
    (ff / "include/libavutil/avconfig.h").write_text(
        "#define AV_HAVE_BIGENDIAN 0\n#define AV_HAVE_FAST_UNALIGNED 1\n", encoding="ascii")


def import_lib(dll, lib, tools, output, log):
    # Read export names without loading any DLL from the installed game.
    data = subprocess.check_output([tools / "llvm-readobj.exe", "--coff-exports", dll], text=True)
    exports = sorted(set(re.findall(r"^\s*Name: ([A-Za-z_]\w*)\s*$", data, re.M | re.ASCII)))
    require("Format: COFF-x86-64" in data and exports, f"Geçersiz x64 DLL: {dll.name}")
    symbols = output / (lib + ".def")
    symbols.write_text(f"LIBRARY {dll.name}\nEXPORTS\n" + "\n".join(exports) + "\n", encoding="ascii")
    run([tools / "llvm-dlltool.exe", "-m", "i386:x86-64", "-d", symbols,
         "-l", output / ("lib" + lib + ".a")], output, log)


def prepare_ffmpeg(port, game, tools, ff, log):
    ffmpeg_headers(port, ff)
    (ff / "bin").mkdir()
    (ff / "lib").mkdir()
    for lib, major in FFMPEG.items():
        name = f"{lib}-{major}.dll"
        dll = ff / "bin" / name
        shutil.copyfile(game / name, dll)
        import_lib(dll, lib, tools, ff / "lib", log)
    for name in ("LICENSE.txt", "BUILD.txt", "dav1d-LICENSE.txt"):
        src = game / ("FFmpeg-" + name)
        if src.is_file():
            shutil.copyfile(src, ff / name)


def unpack_tools(archives, work):
    for filename in ("llvm.zip", "sdl.zip", "dx.zip", "cmake.zip", "ninja.zip"):
        with zipfile.ZipFile(archives / filename) as z:
            z.extractall(work)
    llvm = work / "llvm-mingw-20261202-ucrt-x86_64"
    (work / "DirectX-Headers-1.614.1").rename(work / "DirectX-Headers")
    cmake = work / "cmake-3.31.6-windows-x86_64/bin/cmake.exe"
    os.environ["LLVM_MINGW"] = llvm.as_posix()
    os.environ["NM_MINGW_DEPS"] = work.as_posix()
    os.environ["PATH"] = os.pathsep.join(map(str, (llvm / "bin", cmake.parent, work, os.environ["PATH"])))
    return llvm / "bin", cmake


def configure(port, work, cmake, ff, log):
    run([cmake, "-S", port, "-B", work / "build", "-G", "Ninja",
         "-DCMAKE_TOOLCHAIN_FILE=" + (port.parent / "patches/toolchain-win.cmake").as_posix(),
         "-DCMAKE_MAKE_PROGRAM=" + (work / "ninja.exe").as_posix(),
         "-DFETCHCONTENT_SOURCE_DIR_SDL2=" + (work / "SDL2-2.30.3").as_posix(),
         "-DFETCHCONTENT_FULLY_DISCONNECTED=ON", "-DARCADE_FFMPEG_DIR=" + ff.as_posix(),
         "-DCMAKE_BUILD_TYPE=Release", "-DNOMERCY_STANDALONE=ON",
         "-DARCADE_MOD_AOT=OFF", "-DARCADE_MOD_NATIVE=OFF", "-DARCADE_AUDIO_TWIN=OFF"],
        work, log)


def stage(game, work, stock):
    dest = work / "game"
    build = work / "build"
    require((build / EXE).stat().st_size > 0, "Oyun EXE dosyası üretilmedi.")

    def skip(folder, names):
        root = Path(folder)
        if root == game:
            return [x for x in names if x.casefold() == EXE.casefold()]
        if root == game / "assets":
            return [x for x in names if x.casefold() == HUD.name]
        return []

    # Copy the entire install, including custom content. No deploy, no links back to it.
    shutil.copytree(game, dest, ignore=skip)
    shutil.copyfile(build / EXE, dest / EXE)
    shutil.copytree(build / HUD, dest / HUD)
    if not (dest / "portable.txt").exists():
        (dest / "portable.txt").write_bytes(b"")
    if not (dest / "wwf.nomercy.us.z64").exists():
        (dest / "wwf.nomercy.us.z64").write_bytes(stock)
    (work / "Test-NMU.cmd").write_bytes(
        b'@echo off\r\ncd /d "%~dp0game" || exit /b 1\r\n"Ultimate No Mercy.exe"\r\n')
    print(f"Test kopyası hazır. Başlatmak için {work / 'Test-NMU.cmd'}")
    print("Oyun otomatik açılmadı. Gerçek maç testi bekleniyor.")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--game", required=True, type=Path)
    parser.add_argument("--rom", type=Path)
    parser.add_argument("--work", type=Path)
    parser.add_argument("--jobs", type=int, choices=range(1, 17), default=2)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check-only", action="store_true")
    mode.add_argument("--generate-only", action="store_true")
    args = parser.parse_args()
    game = args.game.resolve(strict=True)
    require(game.is_dir(), "Oyun klasörünü seçin.")
    require(not KIT.is_relative_to(game) and not game.is_relative_to(KIT), "Kiti ve oyunu ayrı klasörlere koyun.")
    require(os.name == "nt" and struct.calcsize("P") == 8, "Windows x64 gerekiyor.")
    if not args.generate_only:
        check_game(game)
        size = game_size(game)
        print(f"0.87.0 modu ve çalışma dosyaları bulundu. Kopya ve derleme için yaklaşık {size / 2**30 + 5:.1f} GiB ayırın.")
    stock = stock_rom(game, args.rom)
    with zipfile.ZipFile(KIT / "source.zip") as z:
        image = six_image(stock, lambda name: z.read((PORT / name).as_posix()).decode("utf-8"))
    print("USA Rev 1 SHA-1, altı kişilik motor FNV-1a ve rwblob eşleşti.", flush=True)
    manifest = json.loads((KIT / "sha256.json").read_text(encoding="utf-8"))
    for name, digest in manifest.items():
        with (KIT / name).open("rb") as f:
            require(hashlib.file_digest(f, "sha256").hexdigest() == digest, f"Kit sağlama toplamı hatalı: {name}")
    if args.check_only:
        print("Ön kontrol tamamlandı. Dosya yazılmadı. Derleme ve maç testi henüz yapılmadı.")
        return

    require(args.work is not None, "-WorkDir gerekiyor.")
    work = args.work.resolve()
    check_paths(game, work)
    needed = 512 * 2**20 if args.generate_only else size + 5 * 2**30
    require(shutil.disk_usage(work.parent).free >= needed, "Çalışma diskinde yeterli boş alan yok.")
    work.mkdir()
    log = work / "build.log"
    with zipfile.ZipFile(KIT / "source.zip") as z:
        z.extractall(work)
    port = work / PORT
    print("Yerel çeviri ve düzeltmeler başlıyor. Bu klasörü ve günlükleri yüklemeyin.", flush=True)
    generate(port, image, KIT / "N64Recomp.exe", log)
    if args.generate_only:
        print(port / "RecompiledFuncs")
        return

    tools, cmake = unpack_tools(KIT, work)
    ff = work / "ffmpeg"
    prepare_ffmpeg(port, game, tools, ff, log)
    configure(port, work, cmake, ff, log)
    print("Gerçek NoMercyRecompiled hedefi derleniyor. İlerleme build.log içinde.", flush=True)
    run([work / "ninja.exe", "-C", work / "build", "-j", str(args.jobs), "NoMercyRecompiled"], work, log)
    print("Kurulu oyun ayrı bir klasöre kopyalanıyor.", flush=True)
    stage(game, work, stock)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.CalledProcessError, zipfile.BadZipFile) as error:
        sys.exit(f"NMU durdu: {error}")
