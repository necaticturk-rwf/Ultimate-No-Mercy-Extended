"""Synthetic data only. No game, ROM, user profile or network required."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock
import zipfile

import build_local as b


class LocalBuild(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.game = self.root / "game with spaces"
        self.game.mkdir()
        self.work = self.root / "new"

    def test_all_byte_orders_and_invalid_dump(self):
        raw = bytes.fromhex("80371240aabbccdd")
        with mock.patch.object(b, "SIZE", len(raw)):
            for test in (raw, bytes.fromhex("37804012bbaaddcc"), bytes.fromhex("40123780ddccbbaa")):
                self.assertEqual(b.normalize(test), raw)
            self.assertIsNone(b.normalize(bytes(8)))
            self.assertIsNone(b.normalize(raw[:-1]))
            with self.assertRaisesRegex(ValueError, "SHA-1"):
                path = self.root / "incorrect.z64"
                path.write_bytes(raw)
                b.stock_rom(self.game, path)

    def test_zip_member_stays_in_memory(self):
        raw = bytes.fromhex("80371240aabbccdd")
        path = self.game / "raw.zip"
        with zipfile.ZipFile(path, "w") as z:
            z.writestr("../outside.n64", raw)
        with mock.patch.object(b, "SIZE", len(raw)), mock.patch.object(b, "SHA1", hashlib.sha1(raw).hexdigest()):
            self.assertEqual(b.stock_rom(self.game, None), raw)
        self.assertFalse((self.root / "outside.n64").exists())

    def test_patch_is_big_endian_and_rejects_mismatch(self):
        table = "six_rom_stock_fnv = 0x4D25767F9DCE13F5ULL\nsix_rom_patch[1][2] = {{ 0x40, 0x01234567 }};"
        raw = bytearray(68)
        self.assertEqual(b.patch_words(raw, table)[64:], bytes.fromhex("01234567"))
        self.assertEqual(raw, bytes(68))
        raw[67] = 1
        with self.assertRaisesRegex(ValueError, "FNV"):
            b.patch_words(raw, table)
        with self.assertRaisesRegex(ValueError, "ofset"):
            b.patch_words(raw, table.replace("0x40", "0x44"))

    def test_public_six_engine_matches_its_symbols(self):
        port = b.PORT
        read = lambda name: (port / name).read_text(encoding="utf-8")
        # Check consistency of the published patch and blob using only 0xFF padding.
        table = read("src/main/six_rompatch.h")
        fnv = 0xCBF29CE484222325
        for _ in range(4 * 9637):
            fnv = ((fnv ^ 0xff) * 0x100000001B3) & 0xffffffffffffffff
        test_table = table.replace("0x37F7AC5388E6D975ULL", f"0x{fnv:X}ULL")
        self.assertNotEqual(test_table, table)
        result = b.six_image(b"\xff" * b.SIZE, lambda name: test_table if name.endswith("six_rompatch.h") else read(name))
        self.assertEqual(len(result), b.SIZE)

    def test_refuse_existing_or_nested_destination(self):
        for path in (self.game, self.game / "copy", b.KIT / "nested"):
            with self.assertRaises(ValueError):
                b.check_paths(self.game, path)
        self.assertFalse(any(self.game.iterdir()))

    def test_overlay_checks_reject_unrelated_bindings_and_changed_sites(self):
        script = Path("tools/audit_coresidency.py")
        table = Path("src/main/six_rompatch.h")
        for f in (script, table, Path("syms/dump.toml")):
            (self.root / f.parent).mkdir(parents=True)
            shutil.copyfile(b.PORT / f, self.root / f)
        source = self.root / "RecompiledFuncs/funcs_0.c"
        source.parent.mkdir()

        def audit(target, *args):
            source.write_text("RECOMP_FUNC void rw_col_result(uint8_t* rdram, recomp_context* ctx) {\n"
                              f"    {target}(rdram, ctx);\n;}}\n", encoding="ascii")
            return subprocess.run([sys.executable, "-I", script, *args], cwd=self.root,
                                  text=True, capture_output=True)

        self.assertIn("VIOLATION", audit("func_8010AED8").stdout)
        self.assertEqual(audit("func_8010AED8", "--six-engine").returncode, 0)
        self.assertIn("outside ovl_c", audit("func_800DDA6C", "--six-engine").stdout)
        (self.root / table).write_text("", encoding="ascii")
        self.assertIn("Unexpected six-engine", audit("func_8010AED8", "--six-engine").stderr)

    def test_refuse_junction_or_repository_copy(self):
        (self.game / ".git").mkdir()
        with self.assertRaises(ValueError):
            b.game_size(self.game)

    def test_mod_version_guard(self):
        for name in ("SDL2.dll", b.EXE, "FFmpeg-LICENSE.txt", "FFmpeg-BUILD.txt",
                     *(f"{k}-{v}.dll" for k, v in b.FFMPEG.items())):
            (self.game / name).touch()
        (self.game / b.MOD).parent.mkdir(parents=True)
        for version in ("0.87.0", "other"):
            with zipfile.ZipFile(self.game / b.MOD, "w") as z:
                z.writestr("mod.json", json.dumps({"id": "nomercy_arcade", "version": version}))
                for name in ("mod_binary.bin", "mod_syms.bin"):
                    z.writestr(name, b"")
            if version == "0.87.0":
                b.check_game(self.game)
            else:
                with self.assertRaisesRegex(ValueError, "0.87.0"):
                    b.check_game(self.game)

    def test_stage_does_not_modify_install_or_link_saves(self):
        build = self.work / "build"
        for folder in (build, self.game):
            (folder / b.HUD).mkdir(parents=True)
            (folder / b.EXE).write_bytes(folder.name.encode())
            (folder / b.HUD / "config").write_bytes(folder.name.encode())
        for name in ("save", "general.json", "wrestlers/custom", "arenas/custom"):
            path = self.game / name
            path.parent.mkdir(exist_ok=True)
            path.write_bytes(b"preserve")
        before = {p: p.read_bytes() for p in self.game.rglob("*") if p.is_file()}
        b.stage(self.game, self.work, b"synthetic")
        dest = self.work / "game"
        self.assertEqual((dest / b.EXE).read_bytes(), b"build")
        self.assertEqual((dest / b.HUD / "config").read_bytes(), b"build")
        self.assertTrue((dest / "portable.txt").is_file())
        self.assertTrue((self.work / "Test-NMU.cmd").is_file())
        for name in ("save", "general.json", "wrestlers/custom", "arenas/custom"):
            self.assertEqual((dest / name).read_bytes(), b"preserve")
            self.assertFalse(os.path.samefile(dest / name, self.game / name))
            (dest / name).write_bytes(b"change")
        self.assertEqual(before, {p: p.read_bytes() for p in self.game.rglob("*") if p.is_file()})


if __name__ == "__main__":
    unittest.main(verbosity=2)
