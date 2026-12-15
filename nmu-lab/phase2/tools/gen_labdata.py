#!/usr/bin/env python3
"""gen_labdata.py: writes nmu-lab/phase2/extractor/labdata.h, the extractor's names and known IDs.

    python nmu-lab/phase2/tools/gen_labdata.py [--check]

Everything comes from the game's own tables (mod/gen/storyc.py, roster_base.json, roster_ids.json) and from the
labs' manifest (which lab story tests which animation ID), so the extractor's report uses the same names and the
same 44 shots as the compilers and the labs.
"""
import json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import storylib  # noqa: E402
from storylib import storyc  # noqa: E402
import labgen  # noqa: E402

OUT = os.path.join(storylib.PHASE2, "extractor", "labdata.h")


def c(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    check = "--check" in sys.argv
    labgen.make_all()
    L = ["// Made by nmu-lab/phase2/tools/gen_labdata.py from mod/gen/storyc.py, roster_base.json, roster_ids.json and",
         "// the labs' manifest: don't edit.", "#pragma once", "#include <stdint.h>", ""]
    # animation names
    names = []
    for i in range(61):
        n = labgen.ANIM_NAME.get(i, [])
        n = [x for x in n if x != "taunt 1"]
        names.append(" / ".join(n) if n else "")
    L.append("static const char* const ANIM_NAMES[61] = {")
    L += ["    %s," % c(n) for n in names]
    L.append("};")
    # which lab story tests each ID
    labs = {}
    for s in labgen.STORIES:
        if s.lab != "animation":
            continue
        for t in s.tests:
            w = t["what"]
            if w.startswith("ID "):
                i = int(w.split()[1])
                labs.setdefault(i, []).append(t["code"])
    L.append("static const char* const ANIM_LAB_CODES[61] = {")
    L += ["    %s," % c(" ".join(labs.get(i, []))) for i in range(61)]
    L.append("};")
    # the 44 known shots
    rows = []
    for place in labgen.CAMERA_ORDER:
        ds = labgen.shot_designs(place)
        for shot in labgen.SHOTS[place]:
            rows.append((shot, labgen.PLACE_NAME[place], labgen.design_text(ds[shot])[5:]))
    L.append("typedef struct { int shot; const char* place; const char* use; } KnownShot;")
    L.append("static const KnownShot KNOWN_SHOTS[%d] = {" % len(rows))
    L += ["    {%d, %s, %s}," % (s, c(p), c(u)) for s, p, u in rows]
    L.append("};")
    L.append("#define KNOWN_SHOTS_N %d" % len(rows))
    # who owns each mark
    own = [[] for _ in range(99)]
    for p, marks in storyc.SPOTS.items():
        for k, m in enumerate(marks):
            own[m].append("%s spot %d" % (labgen.PLACE_NAME[p].lower(), k + 1))
    for p, doors in storyc.DOORS.items():
        for k, m in enumerate(doors):
            own[m].append("%s door %d start" % (labgen.PLACE_NAME[p].lower(), k + 1))
            own[m + 1].append("%s door %d end" % (labgen.PLACE_NAME[p].lower(), k + 1))
    pm = labgen.place_of_mark()
    for m, s in storyc.CLOSE.items():
        own[m].append("close shot %d" % s)
    for m in (42, 0, 28):
        if not any("spot" in x for x in own[m]):
            own[m].insert(0, "%s (compiler close-shot mark)" % labgen.PLACE_NAME[pm[m]].lower())
    L.append("static const char* const MARK_OWNERS[99] = {")
    L += ["    %s," % c("; ".join(o) if o else "no owner known (UNKNOWN)") for o in own]
    L.append("};")
    # scene index names (LOCATION_REFERENCE section 1)
    venues = [a.upper() for a in storyc.ARENAS]
    sidx = []
    for i in range(28):
        if i == 0:
            sidx.append("0 black (narration)")
        elif 1 <= i <= 5:
            sidx.append("%d %s" % (i, labgen.PLACE_NAME[i].lower()))
        elif 6 <= i <= 15:
            sidx.append("%d stage set of venue %d (%s)" % (i, i - 6, venues[i - 6].title()))
        elif 16 <= i <= 25:
            sidx.append("%d ring of venue %d (%s)" % (i, i - 16, venues[i - 16].title()))
        else:
            sidx.append("%d (not reached by a place command)" % i)
    L.append("static const char* const SCENE_INDEX_NAMES[28] = {")
    L += ["    %s," % c(x) for x in sidx]
    L.append("};")
    # roster: game number -> name
    base = {x["id"]: x["name"] for x in json.load(open(os.path.join(storylib.GEN, "roster_base.json"), encoding="utf-8"))}
    ids = json.load(open(os.path.join(storylib.GEN, "roster_ids.json"), encoding="utf-8"))
    roster = dict(base)
    for sid, n in ids.items():
        roster.setdefault(n, sid)
    L.append("typedef struct { uint16_t id; const char* name; const char* sid; } RosterName;")
    inv = {}
    for sid, n in ids.items():
        inv.setdefault(n, sid)
    L.append("static const RosterName ROSTER[%d] = {" % len(roster))
    L += ["    {0x%04X, %s, %s}," % (n, c(roster[n]), c(inv.get(n, ""))) for n in sorted(roster)]
    L.append("};")
    L.append("#define ROSTER_N %d" % len(roster))
    L.append("#define LAB_VERSION %s" % c(labgen.VERSION))
    text = "\n".join(L) + "\n"
    old = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else None
    if old != text:
        if check:
            print("gen_labdata --check: labdata.h is not current")
            return 1
        open(OUT, "w", encoding="utf-8", newline="\n").write(text)
    print("gen_labdata: %s (%d roster names, %d shots)" % (os.path.relpath(OUT, storylib.REPO), len(roster), len(rows)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
