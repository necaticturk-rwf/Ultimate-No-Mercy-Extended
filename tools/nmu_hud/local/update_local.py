"""Offline Phase 1.1 updater. Only the test workspace is an input."""
import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import sys
import tempfile
import uuid
import zipfile

import build_local as b

PORT = b.PORT.as_posix()
SRC = PORT + "/src/main/"
HUD = PORT + "/assets/nmu_hud/"
CMAKE = PORT + "/CMakeLists.txt"
LLVM = "llvm-mingw-20261202-ucrt-x86_64"
CM = "cmake-3.31.6-windows-x86_64/bin/cmake.exe"
GAME_EXE = "game/" + b.EXE
BUILD_EXE = "build/" + b.EXE
STATE = ".nmu/state.json"
PENDING = ".nmu/pending.json"
BASE = "c708994631b0c4c8bcb76225acf57611550d38f9"
ASSETS = {"plate.png", "type.png", "w.png", "l.png", "d.png", "nc.png", "empty.png",
          "nmu_hud_config.json", "nmu_live_data.json", "barlowcondensed-OFL.txt", "robotocondensed-OFL.txt"}
TOOLS = ["ninja.exe", CM, "SDL2-2.30.3/lib/x64/SDL2.lib", "SDL2-2.30.3/include/SDL.h",
         "DirectX-Headers/include/directx/d3d12.h", "ffmpeg/include/libavcodec/avcodec.h",
         *(LLVM + "/bin/" + name for name in ("x86_64-w64-mingw32-clang.exe",
           "x86_64-w64-mingw32-clang++.exe", "clang-23.exe", "libLLVM-23.dll",
           "libclang-cpp.dll", "ld.lld.exe", "llvm-ar.exe"))]
require = b.require


def sha(data):
    return hashlib.sha256(data).hexdigest()


def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def managed(name):
    if name == CMAKE or (name.startswith(HUD) and name[len(HUD):] in ASSETS):
        return True
    return (name.startswith(SRC) and name not in (SRC + "six_blob.h", SRC + "six_rompatch.h", SRC + "six_layout.h")
            and name.endswith((".cpp", ".c", ".h", ".hpp", ".inc", ".inl", ".hlsl")))


def safe_name(name):
    # Reject Windows aliases, alternate streams, traversal and reserved devices on all hosts.
    require(isinstance(name, str) and name and len(name) < 210, "Geçersiz dosya adı.")
    for part in name.split("/"):
        require(re.fullmatch(r"[a-zA-Z0-9_+.-][a-zA-Z0-9_+. -]*", part)
                and not part.endswith((".", " "))
                and not re.fullmatch(r"CON|PRN|AUX|NUL|COM\d|LPT\d", part.split(".")[0], re.I),
                f"Güvensiz yol: {name}")


def regular(path):
    info = path.lstat()
    require(not stat.S_ISLNK(info.st_mode)
            and not (getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT)
            and (stat.S_ISDIR(info.st_mode) or (stat.S_ISREG(info.st_mode) and info.st_nlink == 1)),
            f"Bağlantı veya özel dosya kabul edilmiyor: {path}")
    return info


def inside(root, name):
    safe_name(name)
    path = root
    for part in name.split("/"):
        path = path / part
        try:
            regular(path)
        except FileNotFoundError:
            pass
    return path


def optional_hash(path):
    return digest(path) if path.exists() else None


def atomic(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        temp = Path(f.name)
        try:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        except BaseException:
            f.close()
            temp.unlink(missing_ok=True)
            raise
    try:
        os.replace(temp, path)
    finally:
        temp.unlink(missing_ok=True)


def encode(obj):
    return json.dumps(obj, sort_keys=True, ensure_ascii=False).encode("utf-8")


def read_json(path):
    return json.loads(path.read_bytes())


def package(archive):
    with zipfile.ZipFile(archive) as z:
        names = z.namelist()
        require(len(names) == len(set(n.casefold() for n in names)), "Tekrarlanan paket dosyası.")
        require(sum(i.file_size for i in z.infolist()) < 32 * 2**20, "Paket sınırı aşıldı.")
        meta = json.loads(z.read("manifest.json"))
        require(meta["schema"] == 1 and re.fullmatch("[0-9a-f]{40}", meta["commit"])
                and isinstance(meta["sequence"], int), "Uyumsuz güncelleme.")
        for group in ("base", "files", "deps"):
            for name, expected in meta[group].items():
                safe_name(name)
                require((group == "deps" or managed(name)) and re.fullmatch("[0-9a-f]{64}", expected),
                        f"Geçersiz bildirim: {name}")
        require(set(meta["base"]) <= set(meta["files"]) and CMAKE in meta["files"]
                and all(HUD + a in meta["files"] for a in ASSETS), "Eksik kaynaklar. Tam derleme gerekli.")
        expected = {"__main__.py", "build_local.py", "manifest.json"} | {"files/" + n for n in meta["files"]}
        require(set(names) == expected, "Beklenmeyen paket içeriği.")
        payload = {}
        for name, checksum in meta["files"].items():
            raw = z.read("files/" + name)
            require(sha(raw) == checksum, "SHA-256 hatası: " + name)
            if name.endswith(".json"):
                json.loads(raw)
            payload[name] = raw
    return meta, payload


def workspace(root):
    root = Path(os.path.abspath(root))
    for parent in (*reversed(root.parents), root):
        regular(parent)
        require(not (parent / ".git").is_file() and not (parent / ".git/HEAD").exists(), "Git deposu içinde güncelleme yapılmaz.")
    if os.name == "nt":
        import ctypes
        require(ctypes.windll.kernel32.GetDriveTypeW(root.anchor) == 3, "Yerel sabit disk gerekli.")
    for name in ("Test-NMU.cmd", "game/portable.txt", GAME_EXE, PORT + "/nomercy.toml"):
        require(inside(root, name).is_file(), f"Phase 1 test klasörü gerekli. Eksik: {name}")
    require(b'cd /d "%~dp0game"' in (root / "Test-NMU.cmd").read_bytes(), "Test başlatıcısı tanınmadı.")
    inside(root, ".nmu")
    return root


@contextmanager
def exclusive(root):
    folder = root / ".nmu"
    folder.mkdir(exist_ok=True)
    with inside(root, ".nmu/update.lock").open("a+b") as lock:
        lock.seek(0)
        try:
            if os.name == "nt":
                import msvcrt
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as error:
            raise ValueError("Başka bir güncelleme çalışıyor.") from error
        yield


def cache_settings(root):
    text = inside(root, "build/CMakeCache.txt").read_text(encoding="utf-8")
    cache = dict(re.findall(r"^([^/#:\n]+):\w+=(.*)$", text, re.M))
    paths = {"CMAKE_HOME_DIRECTORY": PORT, "CMAKE_CACHEFILE_DIR": "build",
             "CMAKE_MAKE_PROGRAM": "ninja.exe", "CMAKE_TOOLCHAIN_FILE": "exe/patches/toolchain-win.cmake",
             "ARCADE_FFMPEG_DIR": "ffmpeg", "FETCHCONTENT_SOURCE_DIR_SDL2": "SDL2-2.30.3"}
    for key, name in paths.items():
        require(Path(cache.get(key, "")) == root / name, f"CMake yolu uyuşmuyor: {key}. Tam derleme gerekli.")
    # toolchain-win.cmake uses ordinary set(), so CMake usually records these
    # only in the generated compiler descriptions, not in CMakeCache.txt.
    for lang, compiler in (("C", "clang"), ("CXX", "clang++")):
        key = f"CMAKE_{lang}_COMPILER"
        expected = root / LLVM / "bin" / f"x86_64-w64-mingw32-{compiler}.exe"
        locations = [cache[key]] if key in cache else []
        description = inside(root, f"build/CMakeFiles/3.31.6/CMake{lang}Compiler.cmake")
        if description.exists():
            data = description.read_text(encoding="utf-8")
            match = re.search(r'^set\(' + key + r'\s+"([^"]+)"\)', data, re.M)
            require(match, f"Derleyici kaydı okunamadı: {key}")
            locations.append(match[1])
        require(locations and all(Path(path) == expected for path in locations),
                f"CMake yolu uyuşmuyor: {key}. Tam derleme gerekli.")
    for key, value in {"CMAKE_GENERATOR": "Ninja", "CMAKE_BUILD_TYPE": "Release", "NOMERCY_STANDALONE": "ON",
                       "ARCADE_MOD_AOT": "OFF", "ARCADE_MOD_NATIVE": "OFF", "ARCADE_AUDIO_TWIN": "OFF",
                       "FETCHCONTENT_FULLY_DISCONNECTED": "ON"}.items():
        require(cache.get(key) == value, f"Uyumsuz CMake ayarı: {key}. Tam derleme gerekli.")


def cache_check(root):
    cache_settings(root)
    for name in ("build/build.ninja", "build/.ninja_log", "build/.ninja_deps", "build/libRecompiledFuncs.a"):
        require(inside(root, name).stat().st_size > 0, f"Eksik derleme önbelleği: {name}")


def compatibility(root, meta):
    cache_check(root)
    for name, expected in meta["deps"].items():
        require(digest(inside(root, name)) == expected, f"Bağımlılık değişmiş: {name}. Tam derleme gerekli.")
    game = root / "game"
    inside(root, "game/" + b.MOD.as_posix())
    b.check_game(game)
    port = root / PORT
    stock = b.stock_rom(game, inside(root, "game/wwf.nomercy.us.z64"))
    image = b.six_image(stock, lambda name: inside(port, name).read_text(encoding="utf-8"))
    require(digest(inside(port, "nomercy.z64")) == sha(image), "Yerel motor ROM'u uyuşmuyor. Tam derleme gerekli.")
    funcs = inside(root, PORT + "/RecompiledFuncs")
    generated = {p.name: digest(inside(funcs, p.name)) for p in funcs.iterdir()
                 if p.suffix in (".c", ".h", ".inl", ".txt", ".cpp")}
    sources = {name for name in generated if name.endswith(".c")}
    require(len(sources) >= 73 and sources == {f"funcs_{i}.c" for i in range(len(sources))}
            and {"funcs.h", "recomp_overlays.inl", "repaired_functions.txt"} <= generated.keys()
            and "recomp_entrypoint" in (funcs / "funcs_0.c").read_text(encoding="utf-8")
            and "rwblob" in (funcs / "recomp_overlays.inl").read_text(encoding="utf-8")
            and all(v != sha(b"") for v in generated.values()), "RecompiledFuncs eksik veya uyumsuz.")
    for lib, major in b.FFMPEG.items():
        dll = f"{lib}-{major}.dll"
        require(digest(inside(root, "game/" + dll)) == digest(inside(root, "ffmpeg/bin/" + dll)),
                f"FFmpeg sürümü değişmiş: {dll}")
        generated[dll] = digest(root / "game" / dll)
        generated[lib] = digest(inside(root, "ffmpeg/lib/lib" + lib + ".a"))
    generated["SDL2"] = digest(inside(root, "game/SDL2.dll"))
    return sha(encode(generated))


def plan(root, meta, payload, use_assets):
    fingerprints = compatibility(root, meta)
    exe = digest(root / GAME_EXE)
    require(digest(inside(root, BUILD_EXE)) == exe, "Test EXE'si yerel derleme çıktısıyla eşleşmiyor.")
    disk = {name: optional_hash(inside(root, name)) for name in meta["files"]}
    state_path = inside(root, STATE)
    state = read_json(state_path) if state_path.exists() else None
    if state:
        require(state["fingerprints"] == fingerprints and state["exe"] == exe,
                "Yerel çeviri, DLL veya test EXE'si değişmiş. Tam derleme gerekli.")
        require(meta["sequence"] > state["sequence"] or
                (meta["sequence"] == state["sequence"] and meta["commit"] == state["commit"]),
                "Daha eski bir paket uygulanamaz. Geri alma komutunu kullanın.")
        previous = state["files"]
    elif disk == meta["files"]:
        previous = meta["files"]
    else:
        previous = meta["base"]
    require(set(previous) <= set(disk), "Kaynak silme veya taşıma için tam derleme gerekli.")
    changes = {}
    for name, current in disk.items():
        require(current == previous.get(name), f"Yerel kaynak değişmiş: {name}. Üzerine yazılmadı.")
        if current != meta["files"][name]:
            changes[name] = payload[name]
        if name.startswith(HUD):
            live = "game/assets/nmu_hud/" + name[len(HUD):]
            installed = optional_hash(inside(root, live))
            if installed == meta["files"][name]:
                continue
            if installed is not None and installed != previous.get(name) and not use_assets:
                print("Kişisel dosya korunuyor:", live)
                continue
            changes[live] = payload[name]
    code = [name for name in changes if name.startswith(SRC) or name == CMAKE]
    print("Yerel çeviri ve bağımlılıklar doğrulandı. Hedef:", meta["commit"][:12])
    print("Güncellenecek dosya sayısı:", len(changes))
    for name in sorted(changes):
        print("  " + name)
    print("Ninja ile artımlı derleme yapılacak." if code else "EXE derlemesine gerek yok.")
    return changes, code, fingerprints, state


def backup_dir(root, identifier):
    require(re.fullmatch(r"\d{8}-\d{6}-[0-9a-f]{12}", identifier), "Geçersiz yedek kimliği.")
    return inside(root, ".nmu/backups/" + identifier)


def snapshot(root, paths):
    identifier = datetime.now(timezone.utc).strftime("%Y%m%d-%H%M%S-") + uuid.uuid4().hex[:12]
    folder = backup_dir(root, identifier)
    folder.mkdir(parents=True)
    before = {}
    for name in sorted(paths):
        src = inside(root, name)
        before[name] = optional_hash(src)
        if before[name] is not None:
            copy = folder / "before" / name
            copy.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, copy)
            require(digest(copy) == before[name], f"Yedek doğrulanamadı: {name}")
    atomic(folder / "before.json", encode(before))
    print("EXE yedeği:", folder / "before" / GAME_EXE, flush=True)
    return identifier, folder, before


def allowed_restore(name):
    return (name in (STATE, GAME_EXE, BUILD_EXE) or managed(name) or
            name in ("game/assets/nmu_hud/" + a for a in ASSETS))


def restore(root, identifier, interrupted):
    folder = backup_dir(root, identifier)
    before = read_json(inside(folder, "before.json"))
    require({GAME_EXE, STATE} <= before.keys(), "Yedek kaydı eksik.")
    after = None if interrupted else read_json(inside(folder, "after.json"))
    todo = []
    for name, checksum in before.items():
        require(allowed_restore(name), "Yedekte izin verilmeyen dosya.")
        current = optional_hash(inside(root, name))
        if after is not None:
            require(current == after[name], f"Sonradan düzenlenmiş dosya korunuyor: {name}. Geri alma durdu.")
        if checksum is not None:
            require(digest(inside(folder, "before/" + name)) == checksum, f"Yedek bozuk: {name}")
        if checksum != current:
            todo.append(name)
    pending = inside(root, PENDING)
    if not interrupted:
        atomic(pending, encode(identifier))
    # Restore metadata last. New files are kept in the backup, never deleted.
    for name in sorted(todo, key=lambda n: n == STATE):
        target = inside(root, name)
        if before[name] is None:
            archived = folder / "added" / name
            archived.parent.mkdir(parents=True, exist_ok=True)
            os.replace(target, archived)
        else:
            atomic(target, (folder / "before" / name).read_bytes())
    pending.unlink()
    print("Önceki sürüm geri alındı. Yedek:", identifier)


def rollback(root):
    pending = inside(root, PENDING)
    if pending.exists():
        restore(root, read_json(pending), True)
    else:
        path = inside(root, STATE)
        require(path.exists(), "Geri alınacak işlem yok.")
        restore(root, read_json(path)["backup"], False)


def incremental(root, log, jobs, configure):
    compiler = root / LLVM
    cmake = root / CM
    os.environ["LLVM_MINGW"] = compiler.as_posix()
    os.environ["NM_MINGW_DEPS"] = root.as_posix()
    os.environ["PATH"] = os.pathsep.join(map(str, (compiler / "bin", cmake.parent, root, os.environ["PATH"])))
    if configure:
        b.configure(root / PORT, root, cmake, root / "ffmpeg", log)
    b.run([root / "ninja.exe", "-C", root / "build", "-j", str(jobs), "NoMercyRecompiled"], root, log)


def apply(root, meta, payload, jobs=2, check=False, use_assets=False):
    require(not inside(root, PENDING).exists(), "Yarım kalmış işlem var. Önce Rollback-NMU.cmd çalıştırın.")
    changes, code, fingerprints, state = plan(root, meta, payload, use_assets)
    if check:
        print("Ön kontrol tamamlandı. Dosya yazılmadı.")
        return
    if not changes and state and state["commit"] == meta["commit"]:
        print("Zaten güncel.")
        return
    paths = set(changes) | {GAME_EXE, STATE}
    if code:
        paths.add(BUILD_EXE)
    identifier, folder, before = snapshot(root, paths)
    pending = root / PENDING
    atomic(pending, encode(identifier))
    try:
        for name, data in changes.items():
            if not name.startswith("game/"):
                atomic(inside(root, name), data)
        if code:
            incremental(root, folder / "build.log", jobs, CMAKE in code or any(before[n] is None for n in code))
            output = inside(root, BUILD_EXE).read_bytes()
            require(output.startswith(b"MZ"), "Geçersiz Windows EXE çıktısı.")
            atomic(inside(root, GAME_EXE), output)
        for name, data in changes.items():
            if name.startswith("game/"):
                atomic(inside(root, name), data)
        after = {name: digest(inside(root, name)) for name in paths if name != STATE}
        require(after[GAME_EXE] == digest(root / BUILD_EXE) and
                all(after[n] == sha(data) for n, data in changes.items()), "Yazma doğrulaması başarısız.")
        record = {k: meta[k] for k in ("commit", "sequence", "files")}
        record.update(backup=identifier, fingerprints=fingerprints, exe=after[GAME_EXE])
        after[STATE] = sha(encode(record))
        atomic(folder / "after.json", encode(after))
        atomic(root / STATE, encode(record))
        pending.unlink()
    except BaseException:
        print("Güncelleme tamamlanamadı. Yedek geri yükleniyor.", flush=True)
        restore(root, identifier, True)
        raise
    print("Güncel. Başlatıcı:", root / "Test-NMU.cmd")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--work", type=Path, required=True)
    p.add_argument("--jobs", type=int, choices=range(1, 17), default=2)
    p.add_argument("--use-package-assets", action="store_true")
    mode = p.add_mutually_exclusive_group()
    mode.add_argument("--check-only", action="store_true")
    mode.add_argument("--rollback", action="store_true")
    args = p.parse_args()
    root = workspace(args.work)
    if args.rollback:
        with exclusive(root):
            rollback(root)
        return
    meta, payload = package(sys.argv[0])
    if args.check_only:
        apply(root, meta, payload, check=True, use_assets=args.use_package_assets)
    else:
        with exclusive(root):
            apply(root, meta, payload, jobs=args.jobs, use_assets=args.use_package_assets)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, RuntimeError, zipfile.BadZipFile) as error:
        sys.exit(f"NMU güncelleme durdu: {error}")
