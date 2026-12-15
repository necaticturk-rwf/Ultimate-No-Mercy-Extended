#!/usr/bin/env python3
"""test_windows.py: end-to-end test of the packaged .bat files, on Windows (the lab's GitHub workflow runs it).

    python nmu-lab/phase2/tools/test_windows.py <complete package .zip> <fake_game.exe> <work dir> [log file]

Unzips the complete package into a made-up game folder whose path has spaces and brackets in it
("...\\nmu test\\Game (x86) folder", like "Program Files (x86)"), with fake_game.exe as "Ultimate No Mercy.exe"
(extractor/fake_game.c: it acts out the game's WCW_QUIT_AFTER / WCW_QA_STATE snapshot), then runs the .bat files
the way a double-click does (cmd /d /s /c ""<bat>" <args>") and checks:
  * installing copies the lab stories, keeps a player's own story with a lab file name, replaces an older lab
    file, and a second install changes nothing;
  * the snapshot .bat starts the game in its own folder with the two switches set, and turns its memory into a
    report; the read .bat reads the newest snapshot, a dragged file, and the game's crash snapshot;
  * a lab folder away from the game finds the game by the dragged path, then remembers it; a lab one folder
    deeper (Windows' "Extract All") finds it by itself;
  * removing deletes only the lab's stories;
  * no game file outside "stories" (and the fake game's own log and crash folder) is created or changed.
No real game, ROM or game data is involved.
"""
import hashlib, os, shutil, subprocess, sys, zipfile

LOG = []


def say(msg):
    print(msg)
    LOG.append(msg)


def fail(msg):
    say("FAIL: " + msg)
    raise SystemExit(1)


def check(cond, msg):
    if not cond:
        fail(msg)
    say("ok   " + msg)


def run_bat(bat, args="", stdin=None, env=None):
    cmd = 'cmd /d /s /c ""%s"%s"' % (bat, (" " + args) if args else "")
    r = subprocess.run(cmd, input=stdin, capture_output=True, text=True, env=env, timeout=300)
    out = r.stdout + r.stderr
    return r.returncode, out


def tree(root):
    out = {}
    for d, _, files in os.walk(root):
        for f in files:
            p = os.path.join(d, f)
            with open(p, "rb") as fh:
                out[os.path.relpath(p, root)] = hashlib.sha256(fh.read()).hexdigest()
    return out


def main():
    zpath, fake, work = sys.argv[1], sys.argv[2], os.path.abspath(sys.argv[3])
    logfile = sys.argv[4] if len(sys.argv) > 4 else None
    try:
        body(zpath, fake, work)
        say("test_windows: ALL OK")
    finally:
        if logfile:
            with open(logfile, "w", encoding="utf-8") as f:
                f.write("NMU Cutscene Lab Phase 2: Windows .bat test (GitHub windows runner, fake game)\n")
                f.write("\n".join(LOG) + "\n")


def body(zpath, fake, work):
    if os.path.exists(work):
        shutil.rmtree(work)
    game = os.path.join(work, "nmu test", "Game (x86) folder")
    os.makedirs(os.path.join(game, "stories"))
    shutil.copy(fake, os.path.join(game, "Ultimate No Mercy.exe"))
    open(os.path.join(game, "portable.txt"), "w").close()
    mine = os.path.join(game, "stories", "nmu_c02_cam_ring_glide.json")      # a player's story with a lab name
    with open(mine, "w") as f:
        f.write('{"title": "My own story", "menu": "MINE"}\n')
    with open(os.path.join(game, "stories", "my_story.json"), "w") as f:
        f.write('{"title": "Another story of mine"}\n')
    os.makedirs(os.path.join(game, "save"))
    with open(os.path.join(game, "save", "eeprom.bin"), "wb") as f:
        f.write(b"\x5A" * 512)
    before = tree(game)
    with zipfile.ZipFile(zpath) as z:
        z.extractall(game)
    lab = os.path.join(game, "NMU Cutscene Lab")
    check(os.path.isfile(os.path.join(lab, "tools", "nmu_extract.exe")), "package unzipped into the game folder")
    names = {}
    for labname in ("snapshot", "camera", "animation", "location", "experimental", "followup"):
        names[labname] = sorted(os.listdir(os.path.join(lab, "stories", labname)))
    env = dict(os.environ, NMU_LAB_NO_PAUSE="1", NMU_LAB_NO_NOTEPAD="1", NMU_LAB_YES="1")
    env.pop("WCW_QA_STATE", None)
    env.pop("WCW_QUIT_AFTER", None)
    dump_src = os.path.join(work, "synthetic.rdram.bin")
    subprocess.run([sys.executable, os.path.join(os.path.dirname(__file__), "..", "extractor", "test_extract.py"),
                    "--make-dump", dump_src], check=True)
    env["NMU_FAKE_DUMP"] = dump_src
    stories = os.path.join(game, "stories")

    # --- install
    rc, out = run_bat(os.path.join(lab, "3 - Install Camera Lab.bat"), env=env)
    n_cam = len(names["camera"])
    check(rc == 0 and "Stories added: %d " % (n_cam - 1) in out, "camera lab: %d added (%s)" % (n_cam - 1, out.strip().splitlines()[-3:]))
    check("KEPT: stories\\nmu_c02_cam_ring_glide.json" in out, "camera lab: the player's nmu_c02 story reported as kept")
    with open(mine) as f:
        check("My own story" in f.read(), "camera lab: the player's nmu_c02 story unchanged")
    rc, out = run_bat(os.path.join(lab, "3 - Install Camera Lab.bat"), env=env)
    check("Stories added: 0 " in out and "already there: %d" % (n_cam - 1) in out, "camera lab again: nothing copied")
    old = os.path.join(stories, names["camera"][0])
    with open(old, "a") as f:
        f.write("\n")                                         # (an older lab version of the same story)
    rc, out = run_bat(os.path.join(lab, "3 - Install Camera Lab.bat"), env=env)
    check("updated (older lab version): 1" in out, "camera lab: an older lab file is replaced")
    with open(old, "rb") as a, open(os.path.join(lab, "stories", "camera", names["camera"][0]), "rb") as b:
        check(a.read() == b.read(), "camera lab: the replaced file is the new one")
    for bat, labname in (("4 - Install Animation Lab.bat", "animation"), ("5 - Install Location Lab.bat", "location"),
                         ("6 - Install Experimental Lab.bat", "experimental"),
                         ("7 - Install Follow-up Lab.bat", "followup")):
        rc, out = run_bat(os.path.join(lab, bat), env=env)
        check(rc == 0 and "Stories added: %d " % len(names[labname]) in out, "%s lab: %d added" % (labname, len(names[labname])))
    with open(os.path.join(lab, "tools", "game_folder.txt")) as f:
        check(f.read().strip() == "NMUGAME=" + game, "game folder remembered in tools\\game_folder.txt")

    # --- snapshot (the fake game writes the memory file the real one would)
    rc, out = run_bat(os.path.join(lab, "1 - Take a snapshot.bat"), "7", env=env)
    with open(os.path.join(game, "fake_game_log.txt")) as f:
        glog = f.read()
    check("cwd=" + game + "\n" in glog, "snapshot: the game was started in its own folder")
    check("WCW_QUIT_AFTER=7\n" in glog, "snapshot: WCW_QUIT_AFTER=7 passed to the game")
    check("WCW_QA_STATE=" + os.path.join(lab, "snapshots", "snapshot_") in glog, "snapshot: WCW_QA_STATE in the lab's snapshots folder")
    check(os.path.isfile(os.path.join(stories, "nmu_00_snapshot.json")), "snapshot: LAB 00 story installed")
    reps = [d for d in os.listdir(os.path.join(lab, "reports")) if d.startswith("snapshot_")]
    check(len(reps) == 1, "snapshot: one report folder (%s)" % reps)
    rep = os.path.join(lab, "reports", reps[0])
    with open(os.path.join(rep, "report.txt"), encoding="utf-8") as f:
        text = f.read()
    check("Found: 3 of 44" in text and "Warnings: 0" in text, "snapshot: report.txt made from the game's memory file")
    for csvname in ("animations.csv", "camera_moves.csv", "camera_paths.csv", "marks.csv", "stage_lookup.csv",
                    "victory_scenes.csv", "scene_actors.csv", "actor_animations.csv", "own_tables.csv"):
        check(os.path.isfile(os.path.join(rep, csvname)), "snapshot: %s" % csvname)
    check("Done. The report is in" in out, "snapshot: the .bat says where the report is")

    # --- read again: the newest snapshot; then a dragged file in a folder with spaces
    shutil.rmtree(rep)
    rc, out = run_bat(os.path.join(lab, "2 - Read a snapshot.bat"), env=env)
    check(os.path.isfile(os.path.join(rep, "report.txt")), "read: the newest snapshot read again")
    drag = os.path.join(work, "dragged (copy) folder", "my snap.rdram.bin")
    os.makedirs(os.path.dirname(drag))
    shutil.copy(dump_src, drag)
    rc, out = run_bat(os.path.join(lab, "2 - Read a snapshot.bat"), '"%s"' % drag, env=env)
    check(os.path.isfile(os.path.join(lab, "reports", "my snap", "report.txt")), "read: a dragged file is read")

    # --- crash: no snapshot from the timer; the read .bat falls back to the game's crash snapshot
    for f in os.listdir(os.path.join(lab, "snapshots")):
        os.remove(os.path.join(lab, "snapshots", f))
    cenv = dict(env, NMU_FAKE_MODE="crash")
    rc, out = run_bat(os.path.join(lab, "1 - Take a snapshot.bat"), "7", env=cenv)
    check("no memory snapshot was written" in out, "crash: the snapshot .bat explains the missing snapshot")
    rc, out = run_bat(os.path.join(lab, "2 - Read a snapshot.bat"), env=env)
    check(os.path.isfile(os.path.join(lab, "reports", "crash_20261211_120000", "report.txt")),
          "crash: the read .bat reads crash_reports\\*_rdram.bin")

    # --- a lab away from the game: asks once for the dragged exe, then remembers it
    away = os.path.join(work, "Downloads (2)", "NMU Cutscene Lab")
    shutil.copytree(lab, away, ignore=shutil.ignore_patterns("game_folder.txt", "reports", "snapshots"))
    rc, out = run_bat(os.path.join(away, "3 - Install Camera Lab.bat"), env=env, stdin="\n")
    check("could not find" in out and "Stories added" not in out, "away: no game found, Enter stops")
    rc, out = run_bat(os.path.join(away, "3 - Install Camera Lab.bat"), env=env,
                      stdin='"%s"\n' % os.path.join(game, "Ultimate No Mercy.exe"))
    check("already there: %d" % (n_cam - 1) in out, "away: the dragged exe finds the game")
    rc, out = run_bat(os.path.join(away, "3 - Install Camera Lab.bat"), env=env, stdin="")
    check("already there: %d" % (n_cam - 1) in out and "could not find" not in out, "away: the folder is remembered")
    deeper = os.path.join(game, "NMU-Lab-2-Camera-Lab", "NMU Cutscene Lab")
    shutil.copytree(lab, deeper, ignore=shutil.ignore_patterns("game_folder.txt", "reports", "snapshots"))
    rc, out = run_bat(os.path.join(deeper, "3 - Install Camera Lab.bat"), env=env, stdin="")
    check("already there: %d" % (n_cam - 1) in out, "Extract All layout (one folder deeper): the game is found")
    shutil.rmtree(os.path.join(game, "NMU-Lab-2-Camera-Lab"))

    # --- remove
    rc, out = run_bat(os.path.join(lab, "9 - Remove all lab stories.bat"), env=env)
    left = sorted(os.listdir(stories))
    check(left == ["my_story.json", "nmu_c02_cam_ring_glide.json"], "remove: only the player's stories are left (%s)" % left)
    total = sum(len(v) for v in names.values())
    check("Lab stories removed: %d" % (total - 1) in out, "remove: %d lab stories removed" % (total - 1))

    # --- nothing else in the game folder changed
    after = tree(game)
    changed = [p for p in set(before) | set(after) if before.get(p) != after.get(p)
               and not p.startswith(("NMU Cutscene Lab" + os.sep, "stories" + os.sep, "crash_reports" + os.sep))
               and p != "fake_game_log.txt"]
    check(not changed, "game folder: no other file created or changed (%s)" % changed)
    check(before[os.path.join("save", "eeprom.bin")] == after[os.path.join("save", "eeprom.bin")], "game folder: the save is untouched")


if __name__ == "__main__":
    main()
