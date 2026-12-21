#!/usr/bin/env python3
"""test_windows.py: the NMU Asset Smoke Test .bat files, end to end, on Windows (GitHub's runner), with a stand-in game folder.

    python nmu-lab/asset-smoke/tools/test_windows.py PACKAGE.zip WORK_DIR REPORT

The stand-in: a folder named "UNM (test) folder" holding an empty "Ultimate No Mercy.exe", a bundled mod, the Directing add-on, a story
of the player's, and a %LOCALAPPDATA%\\NoMercyRecompiled with mods.json, a save and a stale copy of the smoke add-on. Checks that
install (each mode), the variant menu, the log collector and remove write and delete only their own files, keep a story of the
player's that has a test story's file name, replace a stale copy, and work with the package unzipped one folder deeper.
"""
import hashlib, os, shutil, subprocess, sys, zipfile

TOP = "NMU Asset Smoke Test"
NRM = "nmu_asset_smoke.nrm"
STORIES = ("nmu_m523a_s1_fixed_views.json", "nmu_m523a_s2_sweeps.json", "nmu_m523a_s3_scale.json")


def tree(*roots, skip=()):
    out = {}
    for root in roots:
        for d, _, names in os.walk(root):
            if any(s in d.split(os.sep) for s in skip):
                continue
            for n in names:
                p = os.path.join(d, n)
                out[p] = hashlib.sha256(open(p, "rb").read()).hexdigest()
    return out


def main(argv):
    pkg, work, report = argv
    lines, bad = ["NMU Asset Smoke Test M5.2.3A: .bat test on Windows with a stand-in game folder", ""], 0

    def ok(cond, text):
        nonlocal bad
        bad += 0 if cond else 1
        lines.append(("OK    " if cond else "FAIL  ") + text)

    for deeper in (False, True):
        shutil.rmtree(work, ignore_errors=True)
        game = os.path.join(work, "UNM (test) folder")
        local = os.path.join(work, "LocalAppData")
        cfg = os.path.join(local, "NoMercyRecompiled")
        for d in ("assets/mods", "stories", "saves", "mods", "crash_reports"):
            os.makedirs(os.path.join(game, d))
        os.makedirs(os.path.join(cfg, "mods"))
        open(os.path.join(game, "Ultimate No Mercy.exe"), "wb").write(b"stand-in")
        open(os.path.join(game, "assets", "mods", "aki_camera.nrm"), "wb").write(b"bundled mod")
        open(os.path.join(game, "assets", "mods", "nmu_directing.nrm"), "wb").write(b"directing 0.7.0")
        open(os.path.join(game, "stories", "my_story.json"), "w").write('{"title": "mine"}')
        mine = os.path.join(game, "stories", STORIES[0])
        open(mine, "w").write('{"title": "a story of the player with the test story\'s name"}')
        open(os.path.join(cfg, "mods.json"), "w").write('{"enabled_mods": ["nmu_directing"]}')
        open(os.path.join(cfg, "save.bin"), "wb").write(b"save")
        open(os.path.join(cfg, "mods", NRM), "wb").write(b"stale copy of an older mode")
        open(os.path.join(game, "mods", NRM), "wb").write(b"stale copy 2")
        open(os.path.join(game, "NoMercyRecompiled.log"), "w").write(
            "[heap] first region: 100 KB free (largest 90 KB); second: 45600 KB in use\n"
            "[heap] first region: 2 KB free (largest 0 KB); second: 52001 KB in use\n"
            "something else\n"
            "[heap] first region: 168 KB free (largest 84 KB); second: 52010 KB in use\n")
        open(os.path.join(game, "crash_reports", "crash_2026.txt"), "w").write("a crash report")
        dest = os.path.join(game, "unzipped here") if deeper else game
        with zipfile.ZipFile(pkg) as z:
            z.extractall(dest)
        root = os.path.join(dest, TOP)
        env = dict(os.environ, NMU_NO_PAUSE="1", LOCALAPPDATA=local)
        tag = "deeper: " if deeper else ""

        def bat(name, stdin=""):
            return subprocess.run(["cmd", "/c", os.path.join(root, name)], input=stdin, text=True, capture_output=True, env=env,
                                  cwd=root)

        def sha(p):
            return hashlib.sha256(open(p, "rb").read()).hexdigest() if os.path.exists(p) else None

        def file_of(n):
            return sha(os.path.join(root, "files", n + ".nrm"))

        installed = os.path.join(game, "assets", "mods", NRM)
        before = tree(game, cfg, skip=("unzipped here", "smoke_log"))
        player_story = sha(mine)
        r = bat("1 - Install OFF (stock Locker Room).bat")
        ok(r.returncode == 0 and sha(installed) == file_of("off"), tag + "1 - Install OFF puts files\\off.nrm into assets\\mods as %s" % NRM)
        ok(not os.path.exists(os.path.join(cfg, "mods", NRM)) and not os.path.exists(os.path.join(game, "mods", NRM)),
           tag + "the stale copies in the game's own mods folders are deleted first")
        ok(all(os.path.exists(os.path.join(game, "stories", s)) for s in STORIES[1:]) and sha(mine) == player_story,
           tag + "two test stories copied; the player's story with a test story's name kept")
        ok("Kept, NOT replaced" in r.stdout, tag + "and the .bat says so")
        r = bat("2 - Install SINGLE (left pedestal).bat")
        ok(sha(installed) == file_of("single_std"), tag + "2 - Install SINGLE: single_std.nrm")
        r = bat("3 - Install FULL (executive desk).bat")
        ok(sha(installed) == file_of("full_std"), tag + "3 - Install FULL: full_std.nrm (the add-on file replaced, no second file)")
        ok(open(os.path.join(root, "installed_mode.txt")).read().strip() == "full_std", tag + "installed_mode.txt names the mode")
        for k, name in (("1", "single_nolook"), ("2", "single_rgb200"), ("4", "full_nolook"), ("5", "full_rgb200")):
            r = bat("4 - Install a variant (only when asked).bat", k + "\n")
            ok(sha(installed) == file_of(name), tag + "4 - variant %s: %s.nrm" % (k, name))
        r = bat("4 - Install a variant (only when asked).bat", "9\n")
        ok(sha(installed) == file_of("full_rgb200"), tag + "4 - a wrong number changes nothing")
        r = bat("5 - Collect the log.bat")
        ev = os.path.join(root, "smoke_log", "smoke_events.txt")
        ok(os.path.exists(ev) and open(ev).read().count("second: 52") == 2 and "45600" not in open(ev).read(),
           tag + "5 - the log collector writes only the add-on's own lines (52xxx) to smoke_events.txt")
        ok(os.path.exists(os.path.join(root, "smoke_log", "crash_2026.txt")) and os.path.exists(os.path.join(root, "smoke_log", "NoMercyRecompiled.log")),
           tag + "... and copies the log and the newest crash report")
        r = bat("6 - Remove the Smoke Test.bat")
        ok(not os.path.exists(installed), tag + "6 - Remove deletes the add-on")
        ok(all(not os.path.exists(os.path.join(game, "stories", s)) for s in STORIES[1:]) and sha(mine) == player_story,
           tag + "... and the two package stories, never the player's story with the same name")
        after = tree(game, cfg, skip=("unzipped here", "smoke_log"))
        gone = set(before) - set(after)
        new = set(after) - set(before)
        ok(gone <= {os.path.join(cfg, "mods", NRM), os.path.join(game, "mods", NRM)} and not new,
           tag + "after install-and-remove nothing else of the game folder or the saves changed (only the two stale copies are gone)")
        ok(open(os.path.join(cfg, "mods.json")).read() == '{"enabled_mods": ["nmu_directing"]}' and
           open(os.path.join(cfg, "save.bin"), "rb").read() == b"save" and
           open(os.path.join(game, "assets", "mods", "nmu_directing.nrm"), "rb").read() == b"directing 0.7.0",
           tag + "mods.json, the save and the Directing add-on untouched")
        r = bat("2 - Install SINGLE (left pedestal).bat")
        os.remove(os.path.join(game, "assets", "mods", "nmu_directing.nrm"))
        r = bat("3 - Install FULL (executive desk).bat")
        ok("Directing add-on 0.7.0" in r.stdout, tag + "without the Directing add-on the install says so")
    lines += ["", "%s: %d failed" % ("FAIL" if bad else "ALL OK", bad)]
    text = "\n".join(lines) + "\n"
    sys.stdout.write(text)
    open(report, "w", encoding="utf-8", newline="\n").write(text)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
