#!/usr/bin/env python3
"""storycheck.py: static validation of every NMU Cutscene Lab story against the real 0.87.0 compilers.

    python nmu-lab/phase2/tools/storycheck.py [--out DIR] [--report FILE] [story.json ...]

For each story (default: every .json under nmu-lab/phase2/labs/ except manifest.json):
  1. storyc.py (mod/gen, the build's compiler) compiles it;
  2. the game's own C++ compiler (arcade_stories.cpp, built alone through mod/gen/story_test.cpp) compiles it;
  3. both outputs must be the same bytes (the original build's storycmp.py rule);
  4. lab rules: file name, marker, menu length and uniqueness, raw commands only from the safe set, every camera shot,
     mark and animation from the compiler's own tables.
This is STATIC validation only: it proves the game will accept and load each story exactly as written. It says nothing
about how a shot or an animation looks in the game; that is what the labs are for.
"""
import json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import storylib  # noqa: E402
from storylib import storyc  # noqa: E402

LABS = os.path.join(storylib.PHASE2, "labs")
KNOWN_SHOTS = {67, 65, 59, 60, 71, 61, 58, 63, 57, 73, 75, 76, 74, 79, 81, 84, 107, 106, 78, 82, 77, 83,
               89, 93, 94, 87, 96, 86, 119, 118, 120, 99, 101, 97, 103, 98, 111, 109, 115, 117, 108, 112, 114, 113}
KNOWN_MARKS = set()
for _m in storyc.SPOTS.values():
    KNOWN_MARKS.update(_m)
for _m in storyc.DOORS.values():
    KNOWN_MARKS.update(_m)
    KNOWN_MARKS.update(x + 1 for x in _m)
KNOWN_MARKS.update(storyc.CLOSE)
for _a, _b in storyc.PAIR:
    KNOWN_MARKS.update((_a, _b))
# read from the user's snapshot 1 (nmu-lab/SNAPSHOT_1_FINDINGS.md): the 37 other scene moves of page 0x37, and all 99 marks
SNAPSHOT_SHOTS = {56, 62, 64, 66, 68, 69, 70, 72, 80, 85, 88, 90, 91, 92, 95, 100, 102, 104, 105, 110, 116} | set(range(121, 137))
KNOWN_SHOTS |= SNAPSHOT_SHOTS
KNOWN_MARKS.update(range(0, 99))
SAFE_RAW = {0x10: "place", 0x20: "actor", 0x30: "bubble", 0x50: "effect", 0x60: "camera"}


def lint(path, st, seen_menus):
    errs = []
    name = os.path.basename(path)
    if not name.startswith("nmu_") or name.startswith(("test_", "_")):
        errs.append("file name must start with nmu_ (the game skips test_ and _ files)")
    if "NMU Cutscene Lab P2" not in st.get("title", ""):
        errs.append("title lacks the lab marker")
    menu = st.get("menu", "")
    if len(menu) > 24:
        errs.append("menu longer than 24")
    if menu in seen_menus:
        errs.append("menu %r used twice (%s)" % (menu, seen_menus[menu]))
    seen_menus[menu] = name

    def walk(steps):
        for step in steps:
            if not isinstance(step, dict):
                continue
            if "raw" in step:
                r = step["raw"]
                b0 = int(r[:2], 16)
                op = b0 & 0xF0
                if op not in SAFE_RAW:
                    errs.append("raw %s: opcode 0x%02X is not in the lab's safe set" % (r, op))
                if op == 0x20 and b0 & 0x0F > 3:
                    errs.append("raw %s: actor nibble %d (0-3 only)" % (r, b0 & 0x0F))
                if op == 0x20 and (int(r[4:6], 16) > 98 or int(r[6:8], 16) > 60):
                    errs.append("raw %s: mark or animation out of range" % r)
                if op == 0x20 and int(r[4:6], 16) not in KNOWN_MARKS:
                    errs.append("raw %s: mark %d is not a documented mark" % (r, int(r[4:6], 16)))
                if op == 0x60 and int(r[4:8], 16) not in KNOWN_SHOTS:
                    errs.append("raw %s: shot %d is not a documented shot (44) or a snapshot-1 table entry (37)" % (r, int(r[4:8], 16)))
                if op == 0x10 and (b0 & 0x0F) > 15:
                    errs.append("raw %s: place" % r)
                if op == 0x50 and (b0 & 0x0F) > 10:
                    errs.append("raw %s: effect above 10" % r)
            cam = step.get("camera")
            if isinstance(cam, int) and not isinstance(cam, bool) and cam not in KNOWN_SHOTS:
                errs.append("camera %d is not a documented shot (44) or a snapshot-1 table entry (37)" % cam)
            for k in ("mark",):
                if k in step and step[k] not in KNOWN_MARKS:
                    errs.append("mark %r is not a documented mark" % step[k])
            for c in step.get("cast", []) if isinstance(step.get("cast"), list) else []:
                if isinstance(c, dict) and "mark" in c and c["mark"] not in KNOWN_MARKS:
                    errs.append("cast mark %r is not a documented mark" % c["mark"])
            do = step.get("do")
            if isinstance(do, int) and not isinstance(do, bool) and not 0 <= do <= 60:
                errs.append("do %d out of 0-60" % do)
            for k in ("then", "else", "steps"):
                if isinstance(step.get(k), list):
                    walk(step[k])

    for node in st.get("nodes", {}).values():
        for sc in [node.get("scene")] + [b.get("scene") for b in node.get("branches", [])]:
            if isinstance(sc, list):
                walk(sc)
            elif isinstance(sc, dict):
                walk([sc] + sc.get("steps", []))
    return errs


def main(argv):
    out = os.path.join(storylib.PHASE2, "build", "storycheck")
    report = None
    files = []
    i = 0
    while i < len(argv):
        if argv[i] == "--out":
            out = argv[i + 1]; i += 2
        elif argv[i] == "--report":
            report = argv[i + 1]; i += 2
        else:
            files.append(argv[i]); i += 1
    if not files:
        for root, _, names in os.walk(LABS):
            files += [os.path.join(root, n) for n in sorted(names) if n.endswith(".json") and n != "manifest.json"]
        files.sort()
    exe, roster = storylib.prepare(out)
    lines = ["NMU Cutscene Lab Phase 2: static story validation",
             "Compilers: mod/gen/storyc.py and exe/WWFNoMercyRecomp/src/main/arcade_stories.cpp (via mod/gen/story_test.cpp)",
             "%-46s %8s  %s" % ("story", "bytes", "result")]
    bad = 0
    seen = {}
    for f in files:
        st = json.load(open(f, encoding="utf-8"))
        name = os.path.basename(f)
        py, perr = storylib.py_compile(st, name)
        cpp, cerr = storylib.cpp_compile(exe, roster, f, os.path.join(out, "cpp.pack"))
        errs = lint(f, st, seen)
        if py is None:
            errs.append("storyc.py refuses it: %s" % perr)
        if cpp is None:
            errs.append("the game's compiler refuses it: %s" % cerr)
        if py is not None and cpp is not None and py != cpp:
            errs.append("the two compilers make different bytes (%d vs %d)" % (len(py), len(cpp)))
        if errs:
            bad += 1
            lines.append("%-46s %8s  FAIL: %s" % (name, len(py) if py else "-", "; ".join(errs)))
        else:
            lines.append("%-46s %8d  OK (both compilers, same bytes)" % (name, len(py)))
    lines.append("storycheck: %d stories, %d failed" % (len(files), bad))
    text = "\n".join(lines) + "\n"
    sys.stdout.write(text)
    if report:
        os.makedirs(os.path.dirname(os.path.abspath(report)), exist_ok=True)
        open(report, "w", encoding="utf-8").write(text)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
