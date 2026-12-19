#!/usr/bin/env python3
"""test_windows.py: the NMU Directing .bat files, end to end, on Windows (GitHub's runner), with a stand-in game folder.

    python nmu-lab/directing/tools/test_windows.py PACKAGE.zip WORK_DIR REPORT

The stand-in: a folder named "UNM (test) folder" holding an empty "Ultimate No Mercy.exe", a bundled mod, a story of
the player's, and a %LOCALAPPDATA%\\NoMercyRecompiled with mods.json, a save and the game's copy of the add-on. Checks
that install, "remove the add-on only" and "remove everything" write and delete only their own files, keep a story of
the player's that has the demo's file name, and work with the package unzipped one folder deeper.
"""
import hashlib, os, shutil, subprocess, sys, zipfile

TOP = "NMU-Directing-M4.6"
NRM, DEMO, TEST = "nmu_directing.nrm", "nmu_m1_directing_demo.json", "nmu_m4_crowd_test.json"
M45 = ("nmu_m45r1_t1_four_native.json", "nmu_m45r1_t2_extra_check.json", "nmu_m45r1_t3_extra_hidden.json",
       "nmu_m45r1_t4_one_plus_extra.json", "nmu_m45r1_t5_five_static.json",       # (R1: tests 1-5)
       "nmu_m45_dx_ambush_dynamic.json",                                            # (R3: the DX demo)
       "nmu_m46_title_captions.json")                                               # (M4.6: the title captions test)
HOLD = ("nmu_m45_a_visibility.json", "nmu_m45_b_directing.json", "nmu_m45_c_dx_ambush.json")   # (on hold: removed)


def tree(*roots):
    out = {}
    for root in roots:
        for d, _, names in os.walk(root):
            if TOP in d.split(os.sep):
                continue
            for n in names:
                p = os.path.join(d, n)
                out[p] = hashlib.sha256(open(p, "rb").read()).hexdigest()
    return out


def main(argv):
    pkg, work, report = argv
    lines, bad = ["NMU Directing M4.6: .bat test on Windows with a stand-in game folder", ""], 0

    def ok(cond, text):
        nonlocal bad
        bad += 0 if cond else 1
        lines.append(("OK    " if cond else "FAIL  ") + text)

    for deeper in (False, True):
        shutil.rmtree(work, ignore_errors=True)
        game = os.path.join(work, "UNM (test) folder")
        local = os.path.join(work, "LocalAppData")
        cfg = os.path.join(local, "NoMercyRecompiled")
        for d in ("assets/mods", "stories", "saves"):
            os.makedirs(os.path.join(game, d))
        os.makedirs(os.path.join(cfg, "mods"))
        open(os.path.join(game, "Ultimate No Mercy.exe"), "wb").write(b"stand-in")
        open(os.path.join(game, "assets", "mods", "aki_camera.nrm"), "wb").write(b"bundled mod")
        open(os.path.join(game, "stories", "my_story.json"), "w").write('{"title": "mine"}')
        open(os.path.join(cfg, "mods.json"), "w").write('{"enabled_mods": ["nmu_directing"]}')
        open(os.path.join(cfg, "save.bin"), "wb").write(b"save")
        dest = os.path.join(game, TOP) if deeper else game
        with zipfile.ZipFile(pkg) as z:
            z.extractall(dest)
        root = os.path.join(dest, TOP)
        nrm_bytes = open(os.path.join(root, "files", NRM), "rb").read()
        old_bytes = open(os.path.join(root, "files", "rollback_m4r2", NRM), "rb").read()
        env = dict(os.environ, NMU_NO_PAUSE="1", LOCALAPPDATA=local)
        tag = "(unzipped one folder deeper) " if deeper else ""

        def run(bat):
            r = subprocess.run(["cmd", "/c", os.path.join(root, bat)], env=env, stdin=subprocess.DEVNULL,
                               capture_output=True, text=True, timeout=60)
            return r.returncode, r.stdout + r.stderr

        before = tree(game, local)
        rc, out = run("1 - Install NMU Directing.bat")
        added = os.path.join(game, "assets", "mods", NRM)
        story = os.path.join(game, "stories", DEMO)
        test = os.path.join(game, "stories", TEST)
        five = [os.path.join(game, "stories", n) for n in M45]
        ok(rc == 0 and os.path.exists(added) and open(added, "rb").read() == nrm_bytes,
           tag + "install: the add-on is in assets\\mods")
        ok(os.path.exists(story) and os.path.exists(test) and all(map(os.path.exists, five)),
           tag + "install: the M4R2 demo, the crowd test, tests 1-5, the DX demo and the M4.6 test are in stories")
        after = tree(game, local)
        ok(all(after.get(p) == h for p, h in before.items()) and set(after) - set(before) == {added, story, test, *five},
           tag + "install: no other file added or changed")
        # the game's own copy of the add-on, as install_bundled_mods would make it when the game starts
        game_copy = os.path.join(cfg, "mods", NRM)
        open(game_copy, "wb").write(nrm_bytes)
        rc, out = run("2 - Remove the add-on only.bat")
        ok(not os.path.exists(added) and not os.path.exists(game_copy) and os.path.exists(story) and os.path.exists(test)
           and all(map(os.path.exists, five)), tag + "remove the add-on only: both copies of the add-on gone, the stories kept")
        ok(tree(game, local) == dict(before, **{p: after[p] for p in (story, test, *five)}),
           tag + "remove the add-on only: nothing else changed")
        run("1 - Install NMU Directing.bat")
        rc, out = run("3 - Remove everything.bat")
        ok(tree(game, local) == before, tag + "remove everything: the game folder is exactly as before")
        # (R1) the rollback: the M4R2 add-on back, tests 1-5 gone, the M4R2 demo and crowd test kept
        run("1 - Install NMU Directing.bat")
        open(game_copy, "wb").write(nrm_bytes)
        rc, out = run("4 - Roll back to M4R2.bat")
        ok(rc == 0 and open(added, "rb").read() == old_bytes and old_bytes != nrm_bytes and not os.path.exists(game_copy)
           and os.path.exists(story) and os.path.exists(test) and not any(map(os.path.exists, five)),
           tag + "roll back to M4R2: the M4R2 add-on in assets\\mods, the game's copy gone, tests 1-5, the DX demo and the M4.6 test gone, the demo and the crowd test kept")
        ok(set(tree(game, local)) - set(before) == {added, story, test}, tag + "roll back to M4R2: no other file added")
        run("3 - Remove everything.bat")
        ok(tree(game, local) == before, tag + "remove everything after the rollback: the game folder is exactly as before")
        if deeper:
            continue
        # a story of the player's with the demo's file name is never replaced or deleted
        open(story, "w").write('{"title": "the player\'s own"}')
        mine = tree(game, local)
        run("1 - Install NMU Directing.bat")
        ok(open(story).read() == '{"title": "the player\'s own"}' and os.path.exists(test)
           and all(map(os.path.exists, five)), "install: a story of the player's with the same name is kept, the others still installed")
        run("3 - Remove everything.bat")
        ok(tree(game, local) == mine, "remove everything: the player's story with the same name is kept, the rest as before")
        # the M4.5 package's demos A, B, C (on hold) are removed by the install, a player's file of that name kept
        open(story, "w").write('{"title": "x", "$comment": "NMU Directing M4.5 demo"}')
        hold = [os.path.join(game, "stories", n) for n in HOLD]
        for h in hold[:2]:
            open(h, "w").write('{"$comment": "NMU Directing M4.5 demo"}')
        open(hold[2], "w").write('{"title": "the player\'s own C"}')
        run("1 - Install NMU Directing.bat")
        ok(not os.path.exists(hold[0]) and not os.path.exists(hold[1]) and open(hold[2]).read() == '{"title": "the player\'s own C"}',
           "install: the on-hold M4.5 demos A and B removed, a player's file named like C kept")
        run("3 - Remove everything.bat")
        os.remove(hold[2])
    lines += ["", "test_windows.py: %s" % ("all checks passed" if not bad else "%d check(s) failed" % bad)]
    text = "\n".join(lines) + "\n"
    sys.stdout.write(text)
    open(report, "w", encoding="utf-8").write(text)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
