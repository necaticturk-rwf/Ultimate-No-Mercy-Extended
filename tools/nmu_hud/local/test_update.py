"""Exercise the updater with temporary data. Never access an installed game."""
from contextlib import redirect_stdout
import io
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest import mock
import zipfile

import update_local as u

SOURCE = u.SRC + "nmu_hud/nmu_hud.cpp"
SECOND = u.SRC + "arcade_view.cpp"
JSON = u.HUD + "nmu_live_data.json"
PNG = u.HUD + "plate.png"
LIVE = "game/assets/nmu_hud/"


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


class Update(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.root = Path(t.name).resolve()
        self.log = self.enterContext(redirect_stdout(io.StringIO()))
        self.enterContext(mock.patch.dict(os.environ))
        self.enterContext(mock.patch.object(u.b, "stock_rom", return_value=b"synthetic"))
        self.enterContext(mock.patch.object(u.b, "six_image", return_value=b"synthetic"))
        self.generate = self.enterContext(mock.patch.object(u.b, "generate", side_effect=AssertionError("regen")))
        self.addCleanup(self.generate.assert_not_called)
        self.payload = {SOURCE: b"int helper(){return 0;}", SECOND: b"int helper(); int main(){return helper();}",
                        u.CMAKE: b"test", JSON: b"{}", PNG: b"art"}
        for name, data in self.payload.items():
            write(self.root / name, data)
            if name.startswith(u.HUD):
                write(self.root / LIVE / Path(name).name, data)
        for name in (u.GAME_EXE, u.BUILD_EXE, "game/SDL2.dll", "game/portable.txt", "game/FFmpeg-LICENSE.txt",
                     "game/FFmpeg-BUILD.txt", "game/save", "game/wrestlers/sample", "game/arenas/sample",
                     "game/general.json", "build/build.ninja", "build/.ninja_log", "build/.ninja_deps",
                     "build/libRecompiledFuncs.a", "ninja.exe", u.PORT + "/nomercy.toml", u.PORT + "/nomercy.z64"):
            write(self.root / name, b"synthetic")
        write(self.root / "Test-NMU.cmd", b'cd /d "%~dp0game"')
        for lib, ver in u.b.FFMPEG.items():
            for folder in ("game", "ffmpeg/bin"):
                write(self.root / folder / f"{lib}-{ver}.dll", b"test")
            write(self.root / "ffmpeg/lib" / ("lib" + lib + ".a"), b"test")
        mod = self.root / "game" / u.b.MOD
        mod.parent.mkdir()
        with zipfile.ZipFile(mod, "w") as z:
            z.writestr("mod.json", '{"id":"nomercy_arcade","version":"0.87.0"}')
            for name in ("mod_binary.bin", "mod_syms.bin"):
                z.writestr(name, b"")
        self.funcs = self.root / u.PORT / "RecompiledFuncs"
        for name in ["funcs.h", "recomp_overlays.inl", "repaired_functions.txt"] + [f"funcs_{i}.c" for i in range(73)]:
            write(self.funcs / name, b"recomp_entrypoint rwblob")
        paths = dict(CMAKE_HOME_DIRECTORY=u.PORT, CMAKE_CACHEFILE_DIR="build", CMAKE_MAKE_PROGRAM="ninja.exe",
                     CMAKE_TOOLCHAIN_FILE="exe/patches/toolchain-win.cmake", ARCADE_FFMPEG_DIR="ffmpeg",
                     FETCHCONTENT_SOURCE_DIR_SDL2="SDL2-2.30.3",
                     CMAKE_C_COMPILER=u.LLVM + "/bin/x86_64-w64-mingw32-clang.exe",
                     CMAKE_CXX_COMPILER=u.LLVM + "/bin/x86_64-w64-mingw32-clang++.exe")
        flags = dict(CMAKE_BUILD_TYPE="Release", CMAKE_GENERATOR="Ninja", NOMERCY_STANDALONE="ON",
                     ARCADE_MOD_NATIVE="OFF", ARCADE_MOD_AOT="OFF", ARCADE_AUDIO_TWIN="OFF",
                     FETCHCONTENT_FULLY_DISCONNECTED="ON")
        flags.update({k: (self.root / v).as_posix() for k, v in paths.items()})
        self.cache = self.root / "build/CMakeCache.txt"
        self.cache.write_text("".join(f"{k}:STRING={v}\n" for k, v in flags.items()), encoding="utf-8")
        self.root = u.workspace(self.root)
        self.base = {n: u.sha(d) for n, d in self.payload.items()}

    def metadata(self, v):
        return dict(schema=1, commit=f"{v:040x}", sequence=v, base=self.base,
                    files={n: u.sha(d) for n, d in self.payload.items()}, deps={"ninja.exe": u.sha(b"synthetic")})

    def apply(self, v=1, **kw):
        u.apply(self.root, self.metadata(v), self.payload, **kw)

    def state(self):
        return u.read_json(self.root / u.STATE)

    def test_check_adopt_and_noop(self):
        with mock.patch.object(u, "incremental") as build:
            self.apply(check=True)
            self.assertFalse((self.root / ".nmu").exists())
            self.apply()
            state = self.state()
            self.apply()
            self.assertEqual(state, self.state())
            build.assert_not_called()
        self.assertEqual((u.backup_dir(self.root, state["backup"]) / "before" / u.GAME_EXE).read_bytes(), b"synthetic")

    def test_reject_extra_files_and_changed_payload(self):
        for asset in u.ASSETS:
            self.payload.setdefault(u.HUD + asset, b"{}")
        for variant, message in (("extra", "Beklenmeyen"), ("changed", "SHA-256")):
            path = self.root / (variant + ".pyz")
            with zipfile.ZipFile(path, "w") as z:
                z.writestr("__main__.py", "")
                z.writestr("build_local.py", "")
                z.writestr("manifest.json", u.encode(self.metadata(1)))
                for name, data in self.payload.items():
                    z.writestr("files/" + name, b"bad" if name == SOURCE and variant == "changed" else data)
                if variant == "extra":
                    z.writestr("files/../outside", b"bad")
            with self.assertRaisesRegex(ValueError, message):
                u.package(path)
        self.assertFalse((self.root / "outside").exists())

    def test_new_source_is_reconfigured_and_rolled_back(self):
        new = u.SRC + "nmu_hud/new.cpp"
        self.payload[new] = b"unused"
        def build(root, log, jobs, configure):
            self.assertTrue(configure)
            write(root / u.BUILD_EXE, b"MZ-new")
        with mock.patch.object(u, "incremental", side_effect=build):
            self.apply()
        self.assertEqual((self.root / new).read_bytes(), b"unused")
        u.rollback(self.root)
        self.assertFalse((self.root / new).exists())

    def test_asset_only_and_personal_config(self):
        custom = self.root / LIVE / Path(JSON).name
        custom.write_bytes(b'{"mine":true}')
        self.payload.update({PNG: b"art2", JSON: b'{"other":true}'})
        with mock.patch.object(u, "incremental") as build:
            self.apply()
            self.assertEqual(custom.read_bytes(), b'{"mine":true}')
            self.assertEqual((self.root / LIVE / "plate.png").read_bytes(), b"art2")
            self.apply(use_assets=True)
            self.assertEqual(custom.read_bytes(), self.payload[JSON])
            u.rollback(self.root)
            self.assertEqual(custom.read_bytes(), b'{"mine":true}')
            u.rollback(self.root)
            self.assertEqual((self.root / LIVE / "plate.png").read_bytes(), b"art")
            build.assert_not_called()
        for name in ("save", "wrestlers/sample", "arenas/sample", "general.json", u.b.EXE):
            self.assertEqual((self.root / "game" / name).read_bytes(), b"synthetic")

    def test_compile_failure_restores_both_exes_sources_and_state(self):
        self.apply()
        state = self.state()
        old = self.payload[SOURCE]
        self.payload[SOURCE] = b"incorrect"
        def fail(*args):
            self.assertTrue((self.root / u.PENDING).exists())
            (self.root / u.BUILD_EXE).write_bytes(b"MZchanged")
            raise RuntimeError("compiler")
        with mock.patch.object(u, "incremental", side_effect=fail):
            with self.assertRaisesRegex(RuntimeError, "compiler"):
                self.apply(2)
        self.assertEqual(self.state(), state)
        self.assertEqual((self.root / SOURCE).read_bytes(), old)
        for name in (u.BUILD_EXE, u.GAME_EXE):
            self.assertEqual((self.root / name).read_bytes(), b"synthetic")
        self.assertFalse((self.root / u.PENDING).exists())

    def test_corrupt_cache_rom_or_generated_code(self):
        self.apply()
        for path in (self.cache, self.funcs / "funcs_27.c", self.root / u.PORT / "nomercy.z64",
                     self.root / "ninja.exe", self.root / "ffmpeg/bin/avutil-60.dll", self.root / SOURCE):
            original = path.read_bytes()
            path.write_bytes(b"bad")
            with self.assertRaises(ValueError):
                self.apply(2)
            path.write_bytes(original)

    def test_windows_toolchain_records_compilers_outside_cache(self):
        lines = self.cache.read_text().splitlines()
        self.cache.write_text("\n".join(line for line in lines if "_COMPILER:" not in line))
        for lang, compiler in (("C", "clang"), ("CXX", "clang++")):
            path = self.root / f"build/CMakeFiles/3.31.6/CMake{lang}Compiler.cmake"
            exe = self.root / u.LLVM / "bin" / f"x86_64-w64-mingw32-{compiler}.exe"
            write(path, f'set(CMAKE_{lang}_COMPILER "{exe.as_posix()}")\n'.encode())
        u.cache_settings(self.root)
        write(path, b'set(CMAKE_CXX_COMPILER "other.exe")\n')
        with self.assertRaisesRegex(ValueError, "CMAKE_CXX_COMPILER"):
            u.cache_settings(self.root)

    def test_interrupt_and_user_edit_after_update(self):
        self.payload[PNG] = b"art2"
        self.apply()
        live = self.root / LIVE / "plate.png"
        live.write_bytes(b"mine")
        with self.assertRaisesRegex(ValueError, "düzenlenmiş"):
            u.rollback(self.root)
        self.assertEqual(live.read_bytes(), b"mine")
        live.write_bytes(b"art2")
        identifier, _, _ = u.snapshot(self.root, {u.STATE, u.GAME_EXE, SOURCE})
        u.atomic(self.root / u.PENDING, u.encode(identifier))
        (self.root / SOURCE).write_bytes(b"interrupted")
        with self.assertRaisesRegex(ValueError, "Yarım"):
            self.apply()
        u.rollback(self.root)
        self.assertEqual((self.root / SOURCE).read_bytes(), self.payload[SOURCE])

    def test_safety_checks(self):
        for name in ("../game", "C:/main.cpp", "src//test", "CON.cpp", "mod\\saves", "test./main.cpp"):
            with self.assertRaises(ValueError):
                u.safe_name(name)
        for name in ("game/save", "game/general.json", u.PORT + "/RecompiledFuncs/funcs_0.c", u.SRC + "six_rompatch.h"):
            self.assertFalse(u.allowed_restore(name))
        with u.exclusive(self.root):
            with self.assertRaises(ValueError), u.exclusive(self.root):
                self.fail("accepted second writer")
        os.link(self.root / SOURCE, self.root / "shared")
        with self.assertRaisesRegex(ValueError, "Bağlantı"):
            self.apply()

    def test_corrupt_or_obsolete_update(self):
        self.apply(2)
        with self.assertRaisesRegex(ValueError, "eski"):
            self.apply(1)
        self.payload[PNG] = b"updated"
        self.apply(3)
        backup = u.backup_dir(self.root, self.state()["backup"])
        (backup / "before" / u.GAME_EXE).write_bytes(b"corrupt")
        with self.assertRaisesRegex(ValueError, "bozuk"):
            u.rollback(self.root)
        self.assertEqual((self.root / LIVE / "plate.png").read_bytes(), b"updated")

    def test_real_ninja_incremental(self):
        # Two tiny synthetic C++ sources. The second object must survive unchanged.
        clang = shutil.which("x86_64-w64-mingw32-clang++")
        ninja = shutil.which("ninja")
        if not (clang and ninja):
            if os.environ.get("GITHUB_ACTIONS"):
                self.fail("Windows build tools not found")
            self.skipTest("requires llvm-mingw and Ninja")
        shutil.copy2(ninja, self.root / "ninja.exe")
        build = self.root / "build"
        for name in (".ninja_log", ".ninja_deps"):
            (build / name).unlink()
        graph = f'''cxx = {Path(clang).as_posix()}
rule cc
  command = "$cxx" -MMD -MF $out.d -c $in -o $out
  depfile = $out.d
  deps = gcc
rule link
  command = "$cxx" -static $in -o $out
build first.o: cc ../{SOURCE}
build second.o: cc ../{SECOND}
build Ultimate$ No$ Mercy.exe: link first.o second.o
build NoMercyRecompiled: phony Ultimate$ No$ Mercy.exe
'''
        (build / "build.ninja").write_text(graph, encoding="utf-8")
        subprocess.run([ninja, "-C", build], check=True)
        shutil.copyfile(self.root / u.BUILD_EXE, self.root / u.GAME_EXE)
        old = u.digest(self.root / u.GAME_EXE)
        unchanged = (build / "second.o").stat().st_mtime_ns
        generated = (self.funcs / "funcs_0.c").stat().st_mtime_ns
        self.payload[SOURCE] = b"int helper(){return 42;}"
        meta = self.metadata(1)
        meta["deps"]["ninja.exe"] = u.digest(self.root / "ninja.exe")
        u.apply(self.root, meta, self.payload)
        self.assertNotEqual(u.digest(self.root / u.GAME_EXE), old)
        self.assertEqual(unchanged, (build / "second.o").stat().st_mtime_ns)
        self.assertEqual(generated, (self.funcs / "funcs_0.c").stat().st_mtime_ns)
        u.rollback(self.root)
        self.assertEqual(u.digest(self.root / u.GAME_EXE), old)
        self.assertEqual(u.digest(self.root / SOURCE), self.base[SOURCE])


if __name__ == "__main__":
    unittest.main(verbosity=2)
