#!/usr/bin/env python3
"""labgen.py: makes every NMU Cutscene Lab Phase 2 test story, the labs' manifest and the results templates.

    python nmu-lab/phase2/tools/labgen.py            (writes nmu-lab/phase2/labs/)
    python nmu-lab/phase2/tools/labgen.py --check    (fails if the committed files are not what this makes)

Every number used here comes from the game's own compiler tables (mod/gen/storyc.py, imported, not copied), so the
labs test exactly the shots, spots, doors and animations Ultimate No Mercy 0.87.0 documents. No camera ID, mark or
animation outside those tables is used, and no raw opcode outside the ones RAW_COMMAND_REFERENCE.md lists as safe
(actor 0x2N with N 0-3, place 0x1P, effect 0x5E, camera 0x6M, bubble 0x30). 0x80, 0x90 and 0xA0 are never used.
"""
import csv, io, json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import storylib  # noqa: E402
from storylib import storyc  # noqa: E402

LABS = os.path.join(storylib.PHASE2, "labs")
MARKER = "NMU Cutscene Lab P2"          # in every story's "title": the remove script deletes only files with it
VERSION = "phase2-2"

PLACE_NAME = {1: "HALL", 2: "LOCKER ROOM", 3: "BOILER ROOM", 4: "POOL HALL", 5: "PARKING LOT", 6: "STAGE", 7: "RING"}
PLACE_JSON = {1: "hall", 2: "locker room", 3: "boiler room", 4: "pool hall", 5: "parking lot", 6: "stage", 7: "ring"}
# Camera shots by place, in CAMERA_REFERENCE.md section 3 order (every value is checked against storyc's tables below)
SHOTS = {7: [67, 65, 59, 60, 71, 61, 58, 63, 57], 6: [73, 75, 76, 74], 1: [79, 81, 84, 107, 106, 78, 82, 77, 83],
         2: [89, 93, 94, 87, 96, 86], 3: [119, 118, 120], 4: [99, 101, 97, 103, 98],
         5: [111, 109, 115, 117, 108, 112, 114, 113]}
CAMERA_ORDER = [7, 6, 1, 2, 3, 4, 5]      # ring first (the user's priority), then the stage, then backstage

ANIM_NAME = {}
for _n, _v in storyc.ANIMS.items():
    ANIM_NAME.setdefault(_v, []).append(_n)
ANIM_GROUPS = [  # (group, IDs, place, short label) -- 61 IDs in all; entrances on the stage, walks where doors or marks allow
    ("01", list(range(1, 10)), 7, "1-9"), ("02", list(range(11, 18)), 7, "11-17"),
    ("03", [18, 19, 20, 21, 24], 7, "TAUNTS"), ("04", [23, 25, 27, 28, 29, 30, 31, 32, 33], 7, "23-33"),
    ("05", list(range(34, 42)), 7, "34-41"), ("06", list(range(42, 49)), 7, "42-48"), ("07", list(range(49, 55)), 7, "49-54"),
    ("08", list(range(55, 61)), 7, "55-60"), ("09", [10, 22], 0, "WALKS"), ("10", [0, 26], 6, "ENTRANCES")]
CHARACTERS = [  # (story number base, role list, label) -- Vince first: the reported laugh problem
    (10, ["vince_mcmahon", "shane_mcmahon"], "VINCE"), (20, ["steve_austin", "triple_h"], "AUSTIN"),
    (30, ["chyna", "lita"], "CHYNA")]
FOIL = ["the_rock", "undertaker"]
WHO = {"vin": "Vince McMahon", "stv": "Steve Austin", "chy": "Chyna", "rck": "The Rock", "shn": "Shane McMahon",
       "stp": "Stephanie McMahon"}
OPPONENT_SPARE = "big_show"
UNSAFE_OPS = (0x80, 0x90, 0xA0)


def anim_label(i):
    names = [n for n in ANIM_NAME.get(i, []) if n not in ("taunt 1",)]
    if i in storyc.TAUNTS:
        return "%s (own taunt)" % (names[-1] if names else "taunt").upper()
    return names[0].upper() if names else "unnamed"


def place_of_mark():
    pm = {}
    for p, marks in storyc.SPOTS.items():
        for m in marks:
            pm[m] = p
    for p, doors in storyc.DOORS.items():
        for m in doors:
            pm.setdefault(m, p)
            pm.setdefault(m + 1, p)
    for m, p in ((42, 2), (0, 6), (28, 7)):
        pm.setdefault(m, p)
    return pm


def shot_designs(place):
    """{shot: [(kind, marks)]} for one place, straight from storyc's CLOSE / PAIR / SHOT1-3 / DOORCAM tables"""
    pm = place_of_mark()
    out = {}
    spots = storyc.SPOTS[place]
    for m, s in sorted(storyc.CLOSE.items(), key=lambda kv: (kv[0] not in spots, kv[0])):
        if pm.get(m) == place:
            out.setdefault(s, []).append(("close", (m,)))
    for (m1, m2), s in storyc.PAIR.items():
        if pm.get(m1) == place:
            out.setdefault(s, []).append(("pair", (m1, m2)))
    for m in storyc.DOORS.get(place, []):
        out.setdefault(storyc.DOORCAM[m], []).append(("door", (m,)))
    for kind, tab in (("one", storyc.SHOT1), ("two", storyc.SHOT2), ("wide", storyc.SHOT3)):
        out.setdefault(tab[place], []).append((kind, ()))
    return out


def design_text(ds):
    parts = []
    for kind, marks in ds:
        if kind == "close":
            parts.append("close m%d" % marks[0])
        elif kind == "pair":
            parts.append("pair m%d+m%d" % marks)
        elif kind == "door":
            parts.append("door m%d" % marks[0])
        elif kind not in [p for p in parts]:
            parts.append(kind)
    txt = "For: " + ", ".join(parts)
    while len(txt) > 48 and ", " in txt:
        txt = txt[:txt.rindex(", ")]
    return txt


def fit(line):
    n = len(re.sub(r"\{[^{}]+\}", "X" * storyc.NAME_LEN, line))
    if n > storyc.LINE_MAX:
        raise SystemExit("labgen: line too long (%d): %r" % (n, line))
    return line


class Story:
    def __init__(self, sid, file_stub, menu, lab, title, cast, about, risk="low", opponent=None, place_note=""):
        self.sid, self.lab, self.title, self.about, self.risk = sid, lab, title, about, risk
        self.file = "nmu_%s_%s.json" % (sid.lower(), file_stub)
        self.menu = menu
        if len(menu) > 24:
            raise SystemExit("labgen: menu %r longer than 24" % menu)
        self.cast = cast
        self.steps = []
        self.tests = []
        self.n = 0
        self.opponent = opponent or next(iter(cast))
        self.pos = {}
        self.place = None
        self.place_note = place_note

    # ---- steps ----
    def code(self):
        self.n += 1
        return "%s-%02d" % (self.sid, self.n)

    def test(self, code, what, test_ids, expect, record):
        self.tests.append(dict(code=code, what=what, tests=test_ids, expect=expect, record=record))

    def bubble(self, *lines):
        self.steps.append({"say": "\n".join(fit(l) for l in lines)})

    def wait(self, frames):
        self.steps.append({"wait": frames})

    def raw(self, hexs):
        hexs = hexs.upper()
        if not re.fullmatch(r"[0-9A-F]{8}", hexs):
            raise SystemExit("labgen: raw %r" % hexs)
        op = int(hexs[:2], 16)
        if op & 0xF0 in UNSAFE_OPS:
            raise SystemExit("labgen: raw %s uses a save-changing opcode" % hexs)
        if op & 0xF0 == 0x20 and op & 0x0F > 3:
            raise SystemExit("labgen: raw %s: actor nibble above 3" % hexs)
        self.steps.append({"raw": hexs})

    def set_place(self, place, cast, camera=None, fade=None):
        st = {"place": PLACE_JSON[place] if isinstance(place, int) and place <= 7 else place, "cast": cast}
        if camera is not None:
            st["camera"] = camera
        if fade is not None:
            st["fade"] = fade
        self.steps.append(st)
        self.place = place
        self.pos = {}
        for c in cast:
            who = c["who"] if isinstance(c, dict) else c
            if isinstance(c, dict) and "mark" in c:
                self.pos[who] = c["mark"]
            elif isinstance(c, dict) and "at" in c:
                self.pos[who] = storyc.SPOTS[place][c["at"] - 1]

    def act(self, who, do, **kw):
        st = {"who": who, "do": do}
        st.update(kw)
        self.steps.append(st)
        if "mark" in kw and do not in ("walk", "run", 10, 22):
            self.pos[who] = kw["mark"]
        elif "at" in kw:
            self.pos[who] = storyc.SPOTS[self.place][kw["at"] - 1]

    def put(self, who, mark):
        if self.pos.get(who) != mark:
            self.act(who, "stand", mark=mark)

    def cam(self, shot, on):
        self.steps.append({"camera": shot, "on": on})

    def cam_locked(self, shot, wait=0):
        self.raw("60%02X%04X" % (wait, shot))

    # ---- the story ----
    def json(self):
        opp = self.opponent
        return {
            "$comment": "%s (%s). Made by nmu-lab/phase2/tools/labgen.py: edit that, not this file." % (MARKER, VERSION),
            "title": "%s: %s" % (MARKER, self.title),
            "menu": self.menu,
            "championship": "world",
            "cast": self.cast,
            "start": "lab",
            "nodes": {"lab": {
                "scene": self.steps,
                "match": {"type": "single", "slots": ["player", [opp, OPPONENT_SPARE]],
                          "script": [{"when": "time 0:02", "do": "end", "winner": "player"}]},
                "requirement": "Lab story finished. This match should end\nby itself after about 2 s of match time.",
            }},
        }


STORIES = []


def add(st):
    STORIES.append(st)
    return st


# ------------------------------------------------------------------------------------------------ snapshot (Task 1)
def snapshot_story():
    s = add(Story("00", "snapshot", "LAB 00 SNAPSHOT", "snapshot", "RAM snapshot scene",
                  {"stv": ["steve_austin", "triple_h"], "vin": ["vince_mcmahon", "shane_mcmahon"],
                   "chy": ["chyna", "lita"], "rck": FOIL},
                  "Holds a scene on screen with Steve Austin, Vince McMahon, Chyna and The Rock (scene actors 0-3) "
                  "so the snapshot launcher can save the game's memory while the scene's tables are loaded.",
                  opponent="rck"))
    s.set_place(7, [{"who": "stv", "at": 1}, {"who": "vin", "at": 2}, {"who": "chy", "at": 3},
                    {"who": "rck", "at": 4}], camera="wide")
    c = s.code()
    s.bubble("LAB 00 SNAPSHOT SCENE. Leave this bubble up.",
             "Do NOT press A. The game closes by itself",
             "when the launcher's timer ends.")
    s.test(c, "Snapshot scene reached before the timer", ["T-ANI-01", "T-ANI-01b", "T-CAM-01", "T-LOC-01", "T-VIC-01"],
           "The game closes by itself while this bubble is up; the launcher then writes the report.",
           "Did the report open? Its first section says whether the scene tables were loaded.")
    for _ in range(12):   # (an A pressed by mistake still leaves the scene on screen)
        s.bubble("Still in the LAB 00 snapshot scene.", "Please wait: do not press A.")


# ------------------------------------------------------------------------------------------------ Camera Lab (Task 2)
def camera_stories():
    k = 1
    for place in CAMERA_ORDER:
        designs = shot_designs(place)
        for shot in SHOTS[place]:
            if shot not in designs:
                raise SystemExit("labgen: shot %d isn't one of %s's in storyc's tables" % (shot, PLACE_NAME[place]))
        if sorted(SHOTS[place]) != sorted(designs):
            raise SystemExit("labgen: %s's shots %s differ from storyc's %s" % (PLACE_NAME[place], SHOTS[place], sorted(designs)))
        for mode in ("track", "glide"):
            sid = "C%02d" % k
            k += 1
            pname = PLACE_NAME[place]
            short = {"LOCKER ROOM": "LOCKER", "BOILER ROOM": "BOILER", "POOL HALL": "POOL", "PARKING LOT": "PARKING"}.get(pname, pname)
            menu = "LAB %s %s %s" % (sid, short, "LOCK+TRK" if mode == "track" else "GLIDE")
            s = add(Story(sid, "cam_%s_%s" % (short.lower(), "lock_track" if mode == "track" else "glide"), menu, "camera",
                          "Camera %s, %s" % (pname.lower(), "locked vs tracking" if mode == "track" else "glide waits"),
                          {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                          ("Every known shot of the %s (%s). " % (pname.lower(), ", ".join(map(str, SHOTS[place]))) +
                           ("Each shot twice: LOCKED (raw 6000SSSS, mask 0: no tracking) then TRACKING (the compiler's "
                            "camera step, which follows the men named)." if mode == "track" else
                            "Each shot as a GLIDE-WAIT (raw 60FFSSSS, mask 0): the scene waits until the camera move "
                            "ends, so a glide shows its whole path and a cut ends at once.")),
                          opponent="foil"))
            s.set_place(place, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
            n_shots = len(SHOTS[place])
            if mode == "track":
                s.bubble("CAMERA LAB %s: %s, LOCKED vs TRACKING" % (sid, pname),
                         "%d shots, each locked then tracking." % n_shots,
                         "Each: read the label, A, look 2 s. A: start")
            else:
                s.bubble("CAMERA LAB %s: %s, GLIDE-WAIT" % (sid, pname),
                         "%d shots. After A, hands off until it stops." % n_shots,
                         "A: start")
            for shot in SHOTS[place]:
                ds = designs[shot]
                kind, marks = ds[0]
                spots = storyc.SPOTS[place]
                if kind == "close":
                    if s.pos.get("foil") == marks[0]:
                        s.put("foil", next(m for m in spots if m != marks[0]))
                    s.put("lead", marks[0])
                    targets = ["lead"]
                elif kind == "pair":
                    s.put("lead", marks[0]); s.put("foil", marks[1])
                    targets = ["lead", "foil"]
                elif kind == "door":
                    if s.pos.get("foil") == marks[0]:
                        s.put("foil", spots[1])
                    s.put("lead", marks[0])
                    targets = ["lead"]
                else:
                    s.put("lead", spots[0]); s.put("foil", spots[1])
                    targets = ["lead"] if kind == "one" else ["lead", "foil"]
                dtxt = design_text(ds)
                if mode == "track":
                    c = s.code()
                    s.cam_locked(shot)
                    s.bubble("%s  CAM %d  %s  LOCKED" % (c, shot, pname), dtxt, "A: look 1.5 s, then the tracking version")
                    s.wait(90)
                    s.test(c, "Shot %d, %s, locked (mask 0)" % (shot, pname.lower()), ["T-CAM-02"],
                           "A fixed framing (%s)" % dtxt[5:], "Screenshot. Who is in frame? Cut or glide?")
                    c = s.code()
                    s.cam(shot, targets)
                    who = " + ".join("{%s}" % t for t in targets)
                    s.bubble("%s  CAM %d  %s  TRACKING" % (c, shot, pname), "Tracks: " + who, "A: look 2.5 s, then the next shot")
                    s.wait(150)
                    s.test(c, "Shot %d, %s, tracking %s" % (shot, pname.lower(), "+".join(targets)), ["T-CAM-03"],
                           "Same position as locked, the view re-aims at the men over a few seconds",
                           "Different from locked? How?")
                else:
                    c = s.code()
                    s.bubble("%s  NEXT: CAM %d  %s  GLIDE-WAIT" % (c, shot, pname), dtxt, "A: start, then hands off until it stops")
                    s.raw("60FF%04X" % shot)
                    s.bubble("%s  CAM %d stopped. Glide or cut?" % (c, shot), "How many seconds did it move? (0 = cut)", "A: next shot")
                    s.wait(30)
                    s.test(c, "Shot %d, %s, glide-wait (60FF)" % (shot, pname.lower()), ["T-CAM-05"],
                           "A glide ends when the camera stops; a cut ends at once",
                           "Glide or cut; seconds of movement")
            s.bubble("End of %s. A: the match (it ends by itself)." % sid)
    # the free camera (T-CAM-04)
    sid = "C%02d" % k
    s = add(Story(sid, "free_camera_f6", "LAB %s F6 FREE CAMERA" % sid, "camera", "F6 free camera in scenes",
                  {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                  "Checks whether the bundled F6 free camera works during a scene: with a speech bubble up, during a "
                  "hold with no bubble, and when the scene cuts to a new shot while F6 is on. Ring, then hall.",
                  opponent="foil"))
    for place in (7, 1):
        pname = PLACE_NAME[place]
        s.set_place(place, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
        c = s.code()
        s.bubble("%s  F6 TEST, %s, bubble up:" % (c, pname), "F6, fly (mouse, W A S D), F6 again.", "Then A. (Keyboard A works only with F6 off.)")
        s.test(c, "F6 while a bubble is up, %s" % pname.lower(), ["T-CAM-04"],
               "Unknown: free camera works, or the picture goes black (mod/NOTES.md:2315)",
               "Free camera moved? Picture OK or black? Bubble still drawn?")
        c = s.code()
        s.bubble("%s  NEXT: 12 s with no bubble." % c, "Press F6 during it and fly around.", "A: start the hold")
        s.wait(254); s.wait(254); s.wait(254)
        s.test(c, "F6 during a 12 s hold, %s" % pname.lower(), ["T-CAM-04"], "As above", "As above")
        c = s.code()
        s.bubble("%s  F6 ON now, keep it on, then A:" % c, "the scene cuts to another shot.", "Did the cut take the camera back?")
        s.cam_locked(SHOTS[place][-1] if place == 7 else 82)
        s.wait(120)
        s.bubble("%s  Turn F6 OFF now. Then A." % c)
        s.test(c, "Scene cut while F6 is on, %s" % pname.lower(), ["T-CAM-04"], "Unknown",
               "Did the free camera stay, or did the cut win?")
    s.bubble("End of %s. A: the match (it ends by itself)." % sid)


# ------------------------------------------------------------------------------------------------ Animation Lab (Task 3)
def laugh_stories():
    four = {"vin": ["vince_mcmahon", "shane_mcmahon"], "stv": ["steve_austin", "triple_h"],
            "chy": ["chyna", "lita"], "rck": FOIL}
    for sid, stub, place, menu in (("A01", "laugh_hall", 1, "LAB A01 LAUGH HALL"), ("A02", "laugh_ring", 7, "LAB A02 LAUGH RING")):
        pname = PLACE_NAME[place]
        s = add(Story(sid, stub, menu, "animation", "Vince McMahon laugh investigation, %s" % pname.lower(), four,
                      "The reported problem: 'laugh' (ID 14) looks like a collapse on Vince McMahon. Vince, Austin, Chyna "
                      "and The Rock laugh one by one, then all together, then Vince with the number 14 and inside a "
                      "speech step (the two ways a story can ask for it). Hypothesis H1 (ANIMATION_REFERENCE.md): "
                      "ID 14 is an index into each man's own animation table, and Vince's table holds a different move there.",
                      risk="low", opponent="rck"))
        s.set_place(place, [{"who": "vin", "at": 1}, {"who": "stv", "at": 2}, {"who": "chy", "at": 3},
                            {"who": "rck", "at": 4}], camera="wide")
        s.bubble("ANIMATION LAB %s: THE LAUGH (ID 14), %s" % (sid, pname),
                 "One by one, then all four at once.", "A: start")
        for who in ("vin", "stv", "chy", "rck"):
            c = s.code()
            for w2, spot in (("vin", 1), ("stv", 2), ("chy", 3), ("rck", 4)):
                s.act(w2, "stand", at=spot)
            s.cam("close", [who])
            s.bubble("%s  {%s}  \"laugh\" (ID 14)" % (c, who), "%s, %s" % (pname.lower(), "close shot"), "A: play it (A again if it loops)")
            s.act(who, "laugh", wait=True)
            s.wait(45)
            s.test(c, "laugh (14) on %s, %s" % (WHO[who], pname.lower()), ["T-ANI-03"],
                   "H1: a different move on Vince than on the wrestlers; H2: the same move on everyone",
                   "Describe the move. Collapse? Laugh?")
        c = s.code()
        for w2, spot in (("vin", 1), ("stv", 2), ("chy", 3), ("rck", 4)):
            s.act(w2, "stand", at=spot)
        s.cam("wide", ["vin", "stv", "chy", "rck"])
        s.bubble("%s  ALL FOUR laugh at once (ID 14)" % c, "Compare Vince with the others.", "A: play")
        for w2 in ("stv", "chy", "rck"):
            s.act(w2, "laugh")
        s.act("vin", "laugh", wait=True)
        s.wait(60)
        s.test(c, "laugh (14) on all four at once, %s" % pname.lower(), ["T-ANI-03"],
               "Same as one by one", "Who does something different?")
        c = s.code()
        s.act("vin", "stand", at=1)
        s.cam("close", ["vin"])
        s.bubble("%s  {vince} with the NUMBER 14" % c, "(same bytes as \"laugh\": checked by the", "compilers). A: play")
        s.act("vin", 14, wait=True)
        s.wait(45)
        s.test(c, "ID 14 by number on Vince McMahon, %s" % pname.lower(), ["T-ANI-03"],
               "Identical to \"laugh\" (the compilers make the same bytes)", "Same as the laugh above?")
        c = s.code()
        s.act("vin", "stand", at=1)
        s.bubble("%s  NEXT: a speech step with do \"laugh\":" % c, "the camera goes close and the bubble", "comes up while he laughs. A: go")
        s.steps.append({"say": "%s  {vince} speaking with \"do\": \"laugh\".\nA: next" % c, "who": "vin", "do": "laugh"})
        s.test(c, "say + do laugh on Vince McMahon, %s" % pname.lower(), ["T-ANI-03"],
               "The same move as above, under the bubble", "Same move?")
        s.bubble("End of %s. A: the match (it ends by itself)." % sid)
        if sid == "A01":   # (every lab story ends this way; recorded once, here)
            s.test(s.code(), "The match after the scene ends by itself", ["T-DIR-01"],
                   "Entrances (skippable), then the match ends after about 2 s of match time, the player winning "
                   "(script \"time 0:02\", \"end\")", "Did it end by itself? After how long? Entrances played?")
    # the McMahons: is it Vince alone or the non-wrestlers?
    s = add(Story("A03", "laugh_mcmahons", "LAB A03 LAUGH McMAHONS", "animation", "Laugh on the McMahons",
                  {"vin": ["vince_mcmahon", "triple_h"], "shn": ["shane_mcmahon", "x_pac"],
                   "stp": ["stephanie_mcmahon", "lita"], "stv": ["steve_austin", "the_rock"]},
                  "Is the laugh problem Vince's alone, or every non-wrestler's? Vince, Shane and Stephanie McMahon "
                  "laugh next to Steve Austin (hall). H1 predicts each own table decides.",
                  opponent="shn"))
    s.set_place(1, [{"who": "vin", "at": 1}, {"who": "shn", "at": 2}, {"who": "stp", "at": 3},
                    {"who": "stv", "at": 4}], camera="wide")
    s.bubble("ANIMATION LAB A03: LAUGH (ID 14) ON THE McMAHONS", "One by one, then all at once. A: start")
    for who, spot in (("vin", 1), ("shn", 2), ("stp", 3), ("stv", 4)):
        c = s.code()
        s.act(who, "stand", at=spot)
        s.cam("close", [who])
        s.bubble("%s  {%s}  \"laugh\" (ID 14), hall" % (c, who), "A: play it (A again if it loops)")
        s.act(who, "laugh", wait=True)
        s.wait(45)
        s.test(c, "laugh (14) on %s, hall" % WHO[who], ["T-ANI-03"], "H1: per-person differences", "Describe the move")
    c = s.code()
    s.cam("wide", ["vin", "shn", "stp", "stv"])
    s.bubble("%s  ALL FOUR laugh at once" % c, "A: play")
    for w2 in ("shn", "stp", "stv"):
        s.act(w2, "laugh")
    s.act("vin", "laugh", wait=True)
    s.wait(60)
    s.test(c, "laugh (14) on all four McMahon test actors", ["T-ANI-03"], "", "Who differs?")
    s.bubble("End of A03. A: the match (it ends by itself).")


def anim_catalogue():
    for base, roles, cname in CHARACTERS:
        for gi, (g, ids, place, short) in enumerate(ANIM_GROUPS):
            sid = "A%02d" % (base + gi)
            idtxt = ", ".join(map(str, ids))
            stub = "%s_%s" % (cname.lower(), short.lower().replace("-", "_"))
            if short[0].isdigit():
                stub = "%s_ids_%s" % (cname.lower(), short.replace("-", "_"))
            menu = "LAB %s %s %s" % (sid, cname, short)
            about = ("%s: scene animation IDs %s. %s" %
                     (cname.title(), idtxt,
                      "Walks: through the ring from mark 3 to mark 4, then the hall's two doors, then the parking lot's "
                      "door 3 (walks out)." if g == "09" else
                      "Entrances on the stage (music and all): 0 alone, 26 with The Rock as the partner." if g == "10" else
                      "IDs 18-21 and 24 are pointed at the Superstar's own moveset taunts while a custom story runs (story.c)." if g == "03" else
                      "In the ring, The Rock standing opposite. Each ID: reset to stand, label, play to the end."))
            s = add(Story(sid, stub, menu, "animation", "%s animations %s" % (cname.title(), idtxt),
                          {"subj": roles, "foil": FOIL}, about, risk="medium" if g in ("05", "06", "07", "08") else "low",
                          opponent="foil"))
            if g == "09":
                walk_story(s, cname)
                continue
            if g == "10":
                entrance_story(s, cname)
                continue
            s.set_place(place, [{"who": "subj", "at": 1}, {"who": "foil", "at": 2}], camera=63)
            s.cam(63, ["subj"])
            s.bubble("ANIMATION LAB %s: {subj}, IDs %s" % (sid, short if short[0].isdigit() else "18-21, 24"),
                     "Each: label, A, the move plays to its end.",
                     "If one keeps looping, press A once more.")
            for i in ids:
                c = s.code()
                s.act("subj", "stand", at=1)
                s.act("foil", "stand", at=2)
                s.bubble("%s  ANIM %d  %s" % (c, i, anim_label(i)), "{subj}, ring spot 1 (mark 3)", "A: play it")
                s.act("subj", i, wait=True)
                s.wait(45)
                s.test(c, "ID %d (%s) on %s" % (i, anim_label(i), cname.title()), ["T-ANI-02"] + (["T-ANI-04"] if i in storyc.TAUNTS else []),
                       "Unknown look (named: %s)" % anim_label(i) if anim_label(i) != "unnamed" else "Unknown (unnamed ID)",
                       "What the move looks like; object in hand?; loops?; ends where?")
            s.act("subj", "stand", at=1)
            s.bubble("End of %s. A: the match (it ends by itself)." % sid)


def walk_story(s, cname):
    # ring: walk / run from mark 3 to mark 4 (the foil moved off mark 4 first)
    s.set_place(7, [{"who": "subj", "at": 1}, {"who": "foil", "at": 3}], camera=63)
    s.bubble("ANIM LAB %s: {subj}, WALK 10, RUN 22" % s.sid, "Ring marks 3 -> 4, then doors. A: start")
    for i in (10, 22):
        c = s.code()
        s.act("subj", "stand", at=1)
        s.cam(63, ["subj"])
        s.bubble("%s  ANIM %d  %s, ring mark 3 -> mark 4" % (c, i, anim_label(i)), "{subj}", "A: play it")
        s.act("subj", i, mark=3, wait=True)
        s.wait(45)
        s.test(c, "ID %d (%s) ring mark 3 to 4, %s" % (i, anim_label(i), cname.title()), ["T-ANI-02"],
               "Moves from mark 3 to mark 4", "Path, speed, where it stops, facing")
    s.set_place(1, [{"who": "foil", "at": 2}])
    for door in (1, 2):
        for i in (10, 22):
            c = s.code()
            s.bubble("%s  ANIM %d  %s through HALL door %d" % (c, i, anim_label(i), door), "{subj}", "A: play it")
            s.act("subj", anim_label(i).lower(), door=door, wait=True)
            s.wait(45)
            s.test(c, "ID %d (%s) hall door %d, %s" % (i, anim_label(i), door, cname.title()), ["T-ANI-02", "T-LOC-01"],
                   "In through the door to its walk end", "Where the walk stops")
    s.set_place(5, [{"who": "foil", "at": 2}])
    c = s.code()
    s.bubble("%s  ANIM 10  WALK through PARKING door 3" % c, "{subj} walks OUT (door 3, mark 74 -> 75)", "A: play it")
    s.act("subj", "walk", door=3, wait=True)
    s.wait(45)
    s.test(c, "ID 10 walk out, parking door 3, %s" % cname.title(), ["T-ANI-02"], "Walks out of the set", "Out of sight?")
    s.bubble("End of %s. A: the match (it ends by itself)." % s.sid)


def entrance_story(s, cname):
    s.set_place(6, [{"who": "subj", "at": 1}, {"who": "foil", "at": 2}])
    s.bubble("ANIMATION LAB %s: {subj}, ENTRANCES (stage)" % s.sid, "0 alone, then 26 with {foil}.", "A ends one early. A: start")
    c = s.code()
    s.bubble("%s  ANIM 0  ENTRANCE  {subj}" % c, "music and all. A: play it")
    s.act("subj", "entrance", wait=True)
    s.wait(30)
    s.test(c, "ID 0 entrance, %s" % cname.title(), ["T-ANI-02"], "The Superstar's own entrance on the stage", "Music, Titantron, path")
    s.set_place(6, [{"who": "subj", "at": 1}, {"who": "foil", "at": 2}])
    c = s.code()
    s.bubble("%s  ANIM 26  TAG ENTRANCE" % c, "{subj} with {foil}. A: play it")
    s.act("subj", "tag entrance", **{"with": "foil", "wait": True})
    s.wait(30)
    s.test(c, "ID 26 tag entrance, %s + The Rock" % cname.title(), ["T-ANI-02"], "Both come out together", "Whose music? Both walk?")
    s.set_place(6, [{"who": "subj", "at": 1}, {"who": "foil", "at": 2}])
    s.bubble("End of %s. A: the match (it ends by itself)." % s.sid)


# ------------------------------------------------------------------------------------------------ Location Lab (Task 4)
def location_stories():
    k = 1
    for place in (1, 2, 3, 4, 5, 6, 7):
        sid = "L%02d" % k
        k += 1
        pname = PLACE_NAME[place]
        spots = storyc.SPOTS[place]
        s = add(Story(sid, "spots_%s" % PLACE_JSON[place].replace(" ", "_"), "LAB %s SPOTS %s" % (sid, pname.split()[0]), "location",
                      "Spots and facing, %s" % pname.lower(), {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                      "Every documented spot of the %s (%s): Steve Austin stands on each, wide shot then the compiler's "
                      "close shot, so his position and facing can be recorded. The Rock stays on spot 2 (spot 1 when "
                      "Austin is on 2)." % (pname.lower(), ", ".join("%d=m%d" % (i + 1, m) for i, m in enumerate(spots))),
                      opponent="foil"))
        s.set_place(place, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}], camera="wide")
        s.bubble("LOCATION LAB %s: %s, %d SPOTS" % (sid, pname, len(spots)), "Note where {lead} stands and faces.", "A: start")
        for i, m in enumerate(spots):
            c = s.code()
            if i == 1:
                s.act("foil", "stand", at=1)
            elif i == 2:
                s.act("foil", "stand", at=2)
            s.act("lead", "stand", at=i + 1)
            s.cam("wide", ["lead", "foil"])
            s.bubble("%s  %s spot %d = mark %d (wide)" % (c, pname, i + 1, m), "Where is {lead}? Which way does he face?", "A: close shot")
            s.cam("close", ["lead"])
            s.bubble("%s  spot %d, the compiler's close shot" % (c, i + 1), "A: next spot")
            s.test(c, "%s spot %d (mark %d)" % (pname.lower(), i + 1, m), ["T-LOC-01"],
                   "Spots 1 and 2 face each other (documented)", "Screenshot; facing (toward camera / away / left / right)")
        s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # doors
    for place in (1, 5):
        sid = "L%02d" % k
        k += 1
        pname = PLACE_NAME[place]
        s = add(Story(sid, "doors_%s" % PLACE_JSON[place].replace(" ", "_"), "LAB %s DOORS %s" % (sid, pname.split()[0]), "location",
                      "Doors, %s" % pname.lower(), {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                      "Each door of the %s (marks %s), walking then running, with the compiler's door shot." %
                      (pname.lower(), ", ".join(str(m) for m in storyc.DOORS[place])), opponent="foil"))
        s.set_place(place, [{"who": "foil", "at": 2}], camera="wide")
        s.bubble("LOCATION LAB %s: %s DOORS" % (sid, pname), "Walk, then run, through each door.", "A: start")
        for d, m in enumerate(storyc.DOORS[place], 1):
            for do in ("walk", "run"):
                c = s.code()
                s.bubble("%s  %s door %d (mark %d -> %d), %s" % (c, pname, d, m, m + 1, do.upper()), "{lead}, door shot %d" % storyc.DOORCAM[m], "A: play it")
                s.act("lead", do, door=d, wait=True)
                s.wait(45)
                s.test(c, "%s door %d %s (mark %d to %d)" % (pname.lower(), d, do, m, m + 1), ["T-LOC-01"],
                       "In through the door to mark %d%s" % (m + 1, " (door 3 walks out)" if (place, d) == (5, 3) else ""),
                       "Where he stops; does the door shot frame it?")
        s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # waypoint walk (raw, actor 0 = lead)
    sid = "L%02d" % k
    k += 1
    s = add(Story(sid, "waypoint_walk", "LAB %s WAYPOINT WALK" % sid, "location", "Waypoint walk (raw)",
                  {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                  "TEST_PLAN T-WLK-01: two actor commands in a row for the same actor and the same walk animation make "
                  "one walk through every mark between (RAW_COMMAND_REFERENCE section 5.1). Parking lot, actor 0: "
                  "raw 20FF460A + 2000490A = walk from mark 70 through 71 and 72 to 73; then the run version (16 = 22).",
                  risk="medium", opponent="foil"))
    s.set_place(5, [{"who": "lead", "at": 1}, {"who": "foil", "at": 3}], camera="wide")
    s.bubble("LOCATION LAB %s: WAYPOINT WALK (raw)" % sid, "Parking lot, marks 70 -> 71 -> 72 -> 73.", "A: start")
    for anim, word in ((10, "WALK"), (22, "RUN")):
        c = s.code()
        s.act("lead", "stand", at=1)
        s.cam("wide", ["lead", "foil"])
        s.bubble("%s  %s 70 -> 73 in one go (raw)" % (c, word), "20FF46%02X + 200049%02X" % (anim, anim), "A: play it")
        s.raw("20FF46%02X" % anim)
        s.raw("200049%02X" % anim)
        s.wait(45)
        s.test(c, "Waypoint %s marks 70 to 73 (raw)" % word.lower(), ["T-WLK-01"],
               "One walk 70 -> 71 -> 72 -> 73 (source); the path between them is unknown",
               "Does he stop at 73? Path? Any hitch at 71/72?")
    c = s.code()
    s.act("lead", "stand", at=1)
    s.bubble("%s  COMPARE: door 1 then door 2, compiled" % c, "(two separate walks). A: play")
    s.act("lead", "walk", door=1, wait=True)
    s.act("lead", "walk", door=2, wait=True)
    s.wait(45)
    s.test(c, "Two compiled walks, doors 1 and 2", ["T-WLK-01"], "Two walks with a jump between", "Compare with the raw walk")
    s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # synchronized hits, hall and ring
    for place in (1, 7):
        sid = "L%02d" % k
        k += 1
        pname = PLACE_NAME[place]
        s = add(Story(sid, "sync_%s" % PLACE_JSON[place], "LAB %s SYNC HITS %s" % (sid, pname), "location",
                      "Synchronized attacks and reactions, %s" % pname.lower(),
                      {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                      "TEST_PLAN T-INT-01: attacker on spot 1, receiver on spot 2. Same-frame starts (wait 0) and a "
                      "12-frame delay, for the named pairs in INTERACTION_REFERENCE section 3.", opponent="foil"))
        s.set_place(place, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}], camera="two")
        s.bubble("LOCATION LAB %s: SYNC HITS, %s" % (sid, pname), "{lead} attacks, {foil} reacts.", "A: start")
        beats = [("punch", 0, "hurt"), ("punch", 12, "hurt"), ("punch", 0, "fall"), ("punch", 12, "fall"),
                 ("swing", 0, "fall"), ("swing", 12, "fall"), ("bring it", 0, "shout"), ("hold out mic", 0, "interview")]
        for att, delay, rec in beats:
            c = s.code()
            s.act("lead", "stand", at=1)
            s.act("foil", "stand", at=2)
            s.cam("two", ["lead", "foil"])
            s.bubble("%s  %s -> %s, %s" % (c, att.upper(), rec.upper(), "same frame" if not delay else "%d frames later" % delay),
                     "{lead} -> {foil}, %s" % pname.lower(), "A: play")
            s.act("lead", att, wait=delay)
            s.act("foil", rec, wait=True)
            if rec == "fall":
                s.act("foil", "down", wait=40)
                s.act("foil", "get up", wait=True)
            s.wait(45)
            s.test(c, "%s -> %s, delay %d, %s" % (att, rec, delay, pname.lower()), ["T-INT-01"],
                   "Starts together (or %d frames apart); contact depends on the marks' distance" % delay,
                   "Does the hit connect? Good timing? Best delay?")
        s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # objects in hands
    sid = "L%02d" % k
    k += 1
    s = add(Story(sid, "objects_in_hands", "LAB %s OBJECTS IN HAND" % sid, "location", "Objects held by animations",
                  {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                  "TEST_PLAN T-INT-03: mic (3), interview (7), hold out mic (27) and drink (13), hall then ring. Each "
                  "animation's flags pick the object in his hands (ANIMATION_REFERENCE section 1.2).", opponent="foil"))
    for place in (1, 7):
        pname = PLACE_NAME[place]
        s.set_place(place, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
        for do in ("mic", "interview", "hold out mic", "drink", "stand"):
            c = s.code()
            s.act("lead", "stand", at=1)
            s.cam("close", ["lead"])
            s.bubble("%s  %s (ID %d), %s" % (c, do.upper(), storyc.ANIMS[do], pname.lower()), "{lead}: what is in his hands?", "A: play")
            s.act("lead", do, wait=150)
            s.test(c, "%s (%d), %s" % (do, storyc.ANIMS[do], pname.lower()), ["T-INT-03"],
                   "A microphone for mic / interview / hold out mic (likely); nothing for stand",
                   "Object seen (mic / bottle / none / other)")
    s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # spawn / reposition / remove
    sid = "L%02d" % k
    k += 1
    s = add(Story(sid, "spawn_remove", "LAB %s SPAWN+REMOVE" % sid, "location", "Spawning, repositioning, removing",
                  {"lead": ["steve_austin", "triple_h"], "foil": FOIL, "third": ["chyna", "lita"],
                   "fourth": ["kurt_angle", "x_pac"]},
                  "INTERACTION_REFERENCE section 2: one Superstar, then up to four appear one by one; a cut to another spot; "
                  "one walked out through the parking lot's door 3; the place re-cut without them.", opponent="foil"))
    s.set_place(5, [{"who": "lead", "at": 1}], camera="wide")
    s.bubble("LOCATION LAB %s: SPAWN, MOVE, REMOVE" % sid, "Parking lot. A: start")
    for who, spot in (("foil", 2), ("third", 3), ("fourth", 4)):
        c = s.code()
        s.bubble("%s  {%s} appears on spot %d" % (c, who, spot), "A: go")
        s.act(who, "stand", at=spot)
        s.cam("wide", ["lead", "foil", "third", "fourth"][: ("foil", "third", "fourth").index(who) + 2])
        s.wait(60)
        s.test(c, "%s appears on parking spot %d" % (who, spot), ["T-LOC-01"], "Appears at once", "Pop-in OK?")
    c = s.code()
    s.bubble("%s  {lead} cuts from spot 1 to spot 5" % c, "A: go")
    s.act("lead", "stand", at=5)
    s.wait(60)
    s.test(c, "Reposition by a new mark (cut)", ["T-LOC-01"], "Placed at once", "Instant?")
    c = s.code()
    s.bubble("%s  {fourth} walks out through door 3" % c, "A: go")
    s.act("fourth", "walk", door=3, wait=True)
    s.wait(45)
    s.test(c, "Remove by walking out (door 3)", ["T-LOC-01"], "Leaves the set", "Gone from view?")
    c = s.code()
    s.bubble("%s  The place again, without {fourth}" % c, "A: go")
    s.set_place(5, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}, {"who": "third", "at": 3}], camera="wide")
    s.wait(60)
    s.test(c, "Remove by re-cutting the place", ["T-LOC-01"], "Three Superstars; the fourth is gone", "Correct?")
    s.bubble("End of %s. A: the match (it ends by itself)." % sid)


# ------------------------------------------------------------------------------------------------ Experimental (Task 4)
def experimental_stories():
    venues = [a.upper() for a in storyc.ARENAS]
    k = 1
    for p in range(9, 16):
        sid = "X%02d" % k
        k += 1
        s = add(Story(sid, "raw_place_%d" % p, "LAB %s RAW PLACE %d" % (sid, p), "experimental", "Raw place %d" % p,
                      {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                      "EXPERIMENTAL (TEST_PLAN T-LOC-02). Raw place command %02X000002 (place %d). The source makes it scene "
                      "index %d, which should be the stage set of venue %d (%s) whatever the match's arena (RAW IS WAR "
                      "here). The men are put back on the stage marks 33 and 34, then the four stage shots, locked." %
                      (0x10 | p, p, p, p - 6, venues[p - 6]), risk="medium", opponent="foil"))
        s.set_place(6, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
        c = s.code()
        s.bubble("EXPERIMENT %s: RAW PLACE %d (%02X000002)" % (sid, p, 0x10 | p),
                 "Expected: %s's stage set" % venues[p - 6].title(), "This one may crash. A: go")
        s.raw("%02X000002" % (0x10 | p))
        s.act("lead", "stand", mark=33)
        s.act("foil", "stand", mark=34)
        s.cam_locked(74)
        s.wait(60)
        s.bubble("%s  RAW PLACE %d, shot 74 locked" % (c, p), "Which set is this?", "A: the other stage shots")
        s.test(c, "Raw place %d (expected %s stage)" % (p, venues[p - 6].title()), ["T-LOC-02"],
               "The stage set of venue %d (%s)" % (p - 6, venues[p - 6].title()), "Which set? Men visible? Crash?")
        for shot in (73, 75, 76):
            c = s.code()
            s.cam_locked(shot)
            s.bubble("%s  RAW PLACE %d, shot %d locked" % (c, p, shot), "A: next")
            s.test(c, "Raw place %d, stage shot %d" % (p, shot), ["T-LOC-02", "T-CAM-02"], "A stage framing", "Screenshot")
        s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # safe sounds, music, fade to black
    sid = "X%02d" % k
    k += 1
    s = add(Story(sid, "fx_sounds_music", "LAB %s FX SOUND+MUSIC" % sid, "experimental", "Effects 0, 1, 2, 3, 7, 8, 9",
                  {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                  "EFFECTS_REFERENCE section 1, the effects that only play sounds, music or a fade: 1 and 2 (menu sounds "
                  "0x4A, 0x49), 3 (the 'wait' step's crowd cue), 7 / 8 (scene music on / off), 9 (raw 59F00000: music "
                  "off, then song 0x3E after 40 frames), 0 (fade to black), in the hall.", opponent="foil"))
    s.set_place(1, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
    s.bubble("EXPERIMENT %s: SOUNDS, MUSIC, FADE" % sid, "Sound ON. Hall. A: start")
    for code, lines, steps, tid, exp in (
        ("1", ("EFFECT 1 (menu sound 0x4A)",), [{"effect": 1}], "T-FX-03", "A menu sound"),
        ("2", ("EFFECT 2 (menu sound 0x49)",), [{"effect": 2}], "T-FX-03", "A menu sound"),
        ("3", ("EFFECT 3 = the 'wait' step, 240 frames", "(crowd cue 0x4F every frame)"), [{"wait": 240}], "T-FX-03", "Crowd sound?"),
        ("7", ("MUSIC ON (effect 7, backstage song 7)",), [{"music": "on"}, {"wait": 180}], "T-FX-03", "Backstage music"),
        ("8", ("MUSIC OFF (effect 8)",), [{"music": "off"}, {"wait": 90}], "T-FX-03", "Music stops"),
        ("9", ("EFFECT 9 (raw 59F00000): music off,", "song 0x3E after 40 frames, 240 frames"), [{"raw": "59F00000"}], "T-FX-01", "A song starts after ~0.7 s"),
    ):
        c = s.code()
        s.bubble("%s  %s" % (c, lines[0]), *(list(lines[1:]) + ["A: play"]))
        s.steps.extend(steps)
        s.bubble("%s  What did you hear? A: next" % c)
        s.test(c, "Effect %s: %s" % (code, " ".join(lines)), [tid], exp, "Describe the sound")
    s.steps.append({"music": "off"})
    c = s.code()
    s.bubble("%s  EFFECT 0: fade to black" % c, "then the hall cuts back in. A: play")
    s.steps.append({"effect": 0})
    s.wait(90)
    s.set_place(1, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
    s.wait(60)
    s.test(c, "Effect 0 fade to black, then a place", ["T-FX-03", "T-FX-02"], "Black, menu sound 0x15, then the hall", "Fade speed; sound")
    s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # entrance effects 5, 6, 10: ring and stage together, the hall one at a time (higher risk)
    def fx_story(place, effects, risk):
        nonlocal k
        sid = "X%02d" % k
        k += 1
        pname = PLACE_NAME[place]
        tag = "+".join(map(str, effects))
        s = add(Story(sid, "fx_%s_%s" % ("_".join(map(str, effects)), PLACE_JSON[place].replace(" ", "_")),
                      "LAB %s FX %s %s" % (sid, tag, pname.split()[0]), "experimental",
                      "Entrance effects %s, %s" % (tag, pname.lower()), {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                      "EXPERIMENTAL (TEST_PLAN T-FX-01). Effects %s start the arena entrance-effect system "
                      "(set_up_entrance_effects, N64 func_8011D2F8) for the current set; each is run as a raw command with "
                      "a 240-frame wait so its per-frame part runs. That function reads a per-arena table by set number "
                      "(mod/src/arena.c:115), so a backstage set may read past it: %s." %
                      (tag, "ring and stage are the expected use" if risk != "high" else "THIS STORY MAY CRASH THE GAME"),
                      risk=risk, opponent="foil"))
        s.set_place(place, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}], camera="wide")
        s.bubble("EXPERIMENT %s: EFFECTS %s, %s" % (sid, tag, pname),
                 "Sound ON. %s" % ("THIS ONE MAY CRASH THE GAME." if risk == "high" else "Look at the whole set."), "A: start")
        for e in effects:
            c = s.code()
            s.bubble("%s  EFFECT %d, 240 frames (raw 5%XF00000)" % (c, e, e), "A ignored while it runs. A: play")
            s.raw("5%XF00000" % e)
            s.bubble("%s  What did effect %d show or play?" % (c, e), "A: next")
            s.test(c, "Effect %d, %s" % (e, pname.lower()), ["T-FX-01"],
                   "Pyro / lights of the arena entrance (presumed); backstage unknown", "Describe; crash?")
        s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    fx_story(7, [5, 6, 10], "medium")
    fx_story(6, [5, 6, 10], "medium")
    for e in (5, 6, 10):
        fx_story(1, [e], "high")

    # fades between places
    sid = "X%02d" % k
    k += 1
    s = add(Story(sid, "fades", "LAB %s FADES 0-3" % sid, "experimental", "Place transitions 0-3",
                  {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                  "TEST_PLAN T-FX-02: hall -> locker room with each of the place command's four transitions "
                  "(\"fade\": 0, 1, 2, 3; 2 is the default).", opponent="foil"))
    s.set_place(1, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
    s.bubble("EXPERIMENT %s: FADES 0-3 between places" % sid, "Hall -> locker room, four times. A: start")
    for f in range(4):
        c = s.code()
        s.bubble("%s  NEXT: cut to the locker room, fade %d" % (c, f), "A: go")
        s.set_place(2, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}], fade=f)
        s.wait(90)
        s.bubble("%s  That was fade %d. A: back to the hall" % (c, f))
        s.set_place(1, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
        s.test(c, "Place transition %d (hall to locker room)" % f, ["T-FX-02"], "A different fade per value",
               "Black / white? Speed?")
    s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # auto-closing bubble (raw 30 WW TTTT with the compiler's own text ID)
    sid = "X%02d" % k
    k += 1
    s = add(Story(sid, "auto_bubble", "LAB %s AUTO BUBBLE" % sid, "experimental", "Self-closing speech bubble",
                  {"lead": ["steve_austin", "triple_h"], "foil": FOIL},
                  "TEST_PLAN T-TXT-01: a bubble command with a frame count (raw 30B4TTTT, 180 frames) instead of 0xFF "
                  "closes by itself and ignores A (wait_scene_command, op 0x30). TTTT is the text ID the compiler gave "
                  "the same line in the step before it (labgen.py finds it with storyc.py, both compilers agree).",
                  risk="medium", opponent="foil"))
    s.set_place(1, [{"who": "lead", "at": 1}, {"who": "foil", "at": 2}])
    auto_text = "This bubble should close by itself in 3 s."
    s.bubble("EXPERIMENT %s: AUTO BUBBLE" % sid, "First the line as a normal bubble (A).", "A: start")
    c = s.code()
    s.bubble(auto_text)
    s.steps.append({"raw": "30B4E000"})          # placeholder, fixed below from the compiled text IDs
    s.bubble("%s  Did it close by itself after ~3 s?" % c, "A: next")
    s.test(c, "Raw 30B4 bubble (180 frames)", ["T-TXT-01"], "Closes after 3 s without A", "Closed by itself? Text right?")
    s.bubble("End of %s. A: the match (it ends by itself)." % sid)
    pk = storylib.py_pack(s.json(), s.file)
    tid = storyc.TEXT0 + pk.strings.index(auto_text)
    s.steps[-3]["raw"] = "30B4%04X" % tid


# ------------------------------------------------------------------------------------------------ output
# ------------------------------------------------------------------------------------------------ Follow-up Lab (after snapshot 1)
# Read from the user's first snapshot (2026-12-15, nmu-lab/SNAPSHOT_1_FINDINGS.md): the camera move table holds 37 scene
# moves from page 0x37 that no compiler names (besides the 44 known and 0x89, the title card). Value: (motion, frames).
NEW_SHOTS = {56: ("glide", 182), 62: ("spline", 1152), 64: ("spline", 364), 66: ("cut", 20), 68: ("cut", 20),
             69: ("spline", 184), 70: ("cut", 20), 72: ("spline", 480),
             80: ("glide", 182), 85: ("glide", 182), 88: ("glide", 182), 90: ("cut", 20), 91: ("glide", 182),
             92: ("glide", 182), 95: ("glide", 182), 100: ("cut", 20), 102: ("cut", 20), 104: ("cut", 20),
             105: ("glide", 182), 110: ("glide", 182), 116: ("cut", 20),
             121: ("cut", 20), 122: ("glide", 402), 123: ("cut", 20), 124: ("cut", 20), 125: ("glide", 402),
             126: ("cut", 20), 127: ("glide", 602), 128: ("glide", 482), 129: ("cut", 20), 130: ("cut", 20),
             131: ("glide", 262), 132: ("cut", 20), 133: ("glide", 242), 134: ("cut", 20), 135: ("cut", 20),
             136: ("cut", 20)}
# where each new shot is tried: by its number's neighbours (an inference: the table says nothing of places)
NEW_SHOT_PLACES = [(7, [56, 62, 64, 66, 68, 69, 70, 72]), (1, [80, 85, 104, 105]), (2, [88, 90, 91, 92, 95]),
                   (4, [100, 102, 104, 105]), (5, [110, 116])]
UNPLACED_SHOTS = list(range(121, 137))        # numbered after every place's own shots: tried in the ring first
# scene animation IDs whose look is still unknown (all absolute: one file for everybody, so one Superstar is enough)
FOLLOWUP_ANIMS = [("F03", [12, 28, 29, 30, 35, 37, 38, 39]), ("F04", [43, 44, 45, 46, 47, 48, 49, 50]),
                  ("F05", [51, 52, 53, 55, 56, 57, 58, 59, 60])]
FOLLOWUP_FILE = {12: 0x333C, 14: 0x313B, 28: 0x3331, 29: 0x3121, 30: 0x3127, 31: 0x2E70, 32: 0x37EE, 33: 0x37EF,
                 34: 0x2E0C, 35: 0x3126, 36: 0x2E71, 37: 0x325F, 38: 0x43CF, 39: 0x43CE, 40: 0x4469}


def chunked_wait(s, frames):
    while frames > 0:
        s.wait(min(frames, 250))
        frames -= 250


def shot_text(shot):
    motion, t = NEW_SHOTS[shot]
    return "cut" if motion == "cut" else "%s, about %d s" % (motion, round(t / 60.0))


def followup_stories():
    stv, vin, rck = ["steve_austin", "triple_h"], ["vince_mcmahon", "shane_mcmahon"], FOIL
    # F01: the laugh
    s = add(Story("F01", "laugh_check", "LAB F01 LAUGH CHECK", "followup", "Laugh (ID 14) on Austin and Vince",
                  {"stv": stv, "vin": vin},
                  "Snapshot 1: ID 14 'laugh' is file 0x313B for EVERYBODY, the match's 'dazed after a move' animation "
                  "(wrestler state 46), with the low camera flag 0x8000. Expected: Austin staggers or sinks the same "
                  "way Vince did, so the name is wrong, not Vince.", opponent="vin"))
    s.set_place(7, [{"who": "stv", "at": 1}, {"who": "vin", "at": 2}], camera="two")
    s.bubble("FOLLOW-UP F01: \"laugh\" (ID 14)", "Austin, then Vince. A: start")
    for who in ("stv", "vin"):
        c = s.code()
        s.act("stv", "stand", at=1)
        s.act("vin", "stand", at=2)
        s.cam("close", [who])
        s.bubble("%s  {%s}  ID 14 \"laugh\"" % (c, who), "A: play it (A again if it loops)")
        s.act(who, 14, wait=True)
        s.wait(45)
        s.test(c, "ID 14 on %s" % WHO[who], ["T-ANI-03"],
               "The same stagger / collapse on both (file 0x313B, 'dazed after a move')", "Laugh, stagger or collapse? Same as the other?")
    c = s.code()
    s.act("stv", "stand", at=1)
    s.act("vin", "stand", at=2)
    s.cam("two", ["stv", "vin"])
    s.bubble("%s  BOTH at once, ID 14" % c, "A: play")
    s.act("stv", 14)
    s.act("vin", 14, wait=True)
    s.wait(45)
    s.test(c, "ID 14 on both at once", ["T-ANI-03"], "Identical moves", "Identical?")
    s.bubble("End of F01. A: the match (it ends by itself).")
    s.test(s.code(), "The match after the scene ends by itself", ["T-DIR-01"],
           "Entrances (skippable), then the match ends after about 2 s of match time, the player winning",
           "Did it end by itself? After how long? Entrances played?")

    # F02: two-man animations
    s = add(Story("F02", "pairs", "LAB F02 STUNNER+PAIRS", "followup", "Two-man animations in a scene",
                  {"stv": stv, "rck": rck},
                  "Snapshot 1: IDs 32 and 33 are files 0x37EE / 0x37EF, the Stone Cold Stunner and its receiver "
                  "(native_test/tools/export.py); IDs 31 and 36 are 0x2E70 / 0x2E71, a strike reversal: the reverser "
                  "and the striker (wrestler states 105 / 106). Marks 11 and 12 face each other 70 units apart, the "
                  "closest pair in the ring. Each pair starts in the same frame.", risk="medium", opponent="rck"))
    beats = [(11, 12, 32, 33, "STUNNER 32 + 33", "Stunner (32 + 33) on marks 11 / 12"),
             (3, 4, 32, 33, "STUNNER 32 + 33", "Stunner (32 + 33) on marks 3 / 4"),
             (11, 12, 31, 36, "REVERSAL 31 + 36", "Strike reversal: Austin 31, Rock 36, marks 11 / 12"),
             (11, 12, 15, 23, "PUNCH 15 + HURT 23", "Punch 15 + hurt 23 on marks 11 / 12")]
    s.set_place(7, [{"who": "stv", "mark": 11}, {"who": "rck", "mark": 12}], camera="two")
    s.bubble("FOLLOW-UP F02: TWO-MAN ANIMATIONS", "{stv} attacks, {rck} receives.", "A: start")
    for ma, mb, ia, ib, label, what in beats:
        c = s.code()
        s.act("stv", "stand", mark=ma)
        s.act("rck", "stand", mark=mb)
        s.cam("two", ["stv", "rck"])
        s.bubble("%s  %s, marks %d / %d" % (c, label, ma, mb), "Same frame. A: play")
        s.act("stv", ia)
        s.act("rck", ib, wait=True)
        s.wait(60)
        s.test(c, what, ["T-INT-01"] if ia == 15 else ["T-INT-04"], "Both play together; contact depends on the marks",
               "Does it read as the move? Aligned? Where do both end up?")
    s.act("stv", "stand", mark=11)
    s.act("rck", "stand", mark=12)
    s.bubble("End of F02. A: the match (it ends by itself).")

    # F03-F05: the unknown animations, one Superstar
    for sid, ids in FOLLOWUP_ANIMS:
        menu = "LAB %s ANIMS %d-%d" % (sid, ids[0], ids[-1])
        s = add(Story(sid, "anims_%d_%d" % (ids[0], ids[-1]), menu, "followup",
                      "Unknown animations %s" % ", ".join(map(str, ids)), {"subj": stv, "foil": rck},
                      "Snapshot 1: these IDs play the same file on everybody, so Steve Austin alone is enough. Looks "
                      "unknown: name each one. IDs with the low camera flag 0x8000 are likely low poses (kneeling, "
                      "sitting, lying).", risk="medium", opponent="foil"))
        s.set_place(7, [{"who": "subj", "at": 1}, {"who": "foil", "at": 2}], camera=63)
        s.cam(63, ["subj"])
        s.bubble("FOLLOW-UP %s: {subj}" % sid, "IDs " + " ".join(map(str, ids)),
                 "Each: A plays it. If it loops, A once more.")
        for i in ids:
            c = s.code()
            s.act("subj", "stand", at=1)
            s.act("foil", "stand", at=2)
            s.bubble("%s  ANIM %d  %s" % (c, i, anim_label(i)), "A: play it")
            s.act("subj", i, wait=True)
            s.wait(45)
            s.test(c, "ID %d (%s)" % (i, anim_label(i)), ["T-ANI-02"], "Unknown look",
                   "Short name for it (e.g. clap, kneel, sit); object in hand?; loops?")
        s.act("subj", "stand", at=1)
        s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    # F06: walk types and a path of marks
    s = add(Story("F06", "walks_path", "LAB F06 WALKS + PATH", "followup", "Walk types 34 and 40; walk 24 to 28",
                  {"stv": stv, "rck": rck},
                  "Snapshot 1: IDs 34 (0x2E0C) and 40 (0x4469, next to walk 0x4468) carry the walk flag 0x800: two "
                  "more ways to move from a mark to the next one. Marks 24-28 form a half circle at the ropes, each "
                  "facing the next: raw 20FF180A + 20001C0A should walk through all five in one go (T-WLK-01).",
                  risk="medium", opponent="rck"))
    s.set_place(7, [{"who": "stv", "at": 1}, {"who": "rck", "at": 3}], camera=63)
    s.bubble("FOLLOW-UP F06: WALKS AND A PATH", "A: start")
    for i in (34, 40):
        c = s.code()
        s.act("stv", "stand", at=1)
        s.cam(63, ["stv"])
        s.bubble("%s  ANIM %d, mark 3 -> mark 4" % (c, i), "A: play it")
        s.act("stv", i, mark=3, wait=True)
        s.wait(45)
        s.test(c, "ID %d from mark 3 to mark 4" % i, ["T-ANI-02"], "A walk of some kind, ending on mark 4",
               "Walk, run, limp, crawl, other? Ends on mark 4?")
    c = s.code()
    s.act("stv", "stand", at=1)
    s.cam(63, ["stv"])
    s.bubble("%s  WALK 10 through marks 24 -> 28" % c, "(raw 20FF180A + 20001C0A). A: play it")
    s.raw("20FF180A")
    s.raw("20001C0A")
    s.wait(45)
    s.test(c, "Waypoint walk, marks 24 to 28 (raw)", ["T-WLK-01"], "One walk along the ropes, stopping on mark 28",
           "Path? Stops at 28? Hitches?")
    s.act("stv", "stand", at=1)
    s.bubble("End of F06. A: the match (it ends by itself).")

    # F07: new marks
    s = add(Story("F07", "new_marks", "LAB F07 NEW MARKS", "followup", "Ring marks no compiler uses",
                  {"stv": stv, "vin": vin, "chy": ["chyna", "lita"], "rck": rck},
                  "Snapshot 1: the mark table's ring entries 29-32 (a row of four facing the centre), 82 / 83 (two "
                  "corners), 13 and 15 (far off, height 180 and 0) and 98 (1000 up, 5000 away: likely a place to hide "
                  "an actor).", opponent="rck"))
    s.set_place(7, [{"who": "stv", "at": 1}, {"who": "vin", "at": 2}, {"who": "chy", "at": 3}, {"who": "rck", "at": 4}],
                camera="wide")
    s.bubble("FOLLOW-UP F07: NEW RING MARKS", "A: start")
    c = s.code()
    s.bubble("%s  All four on marks 29, 30, 31, 32" % c, "A: go")
    for who, m in (("stv", 29), ("vin", 30), ("chy", 31), ("rck", 32)):
        s.act(who, "stand", mark=m)
    s.cam(63, ["stv", "vin", "chy", "rck"])
    s.wait(90)
    s.bubble("%s  Screenshot. A: next" % c)
    s.test(c, "Marks 29-32: a line-up?", ["T-LOC-03"], "A row of four along one side, facing in", "Where exactly? Facing?")
    c = s.code()
    s.bubble("%s  Marks 82 and 83 (corners?)" % c, "{stv} on 82, {rck} on 83. A: go")
    s.act("vin", "stand", at=2)
    s.act("chy", "stand", at=3)
    s.act("stv", "stand", mark=82)
    s.act("rck", "stand", mark=83)
    s.cam(63, ["stv", "rck"])
    s.wait(90)
    s.bubble("%s  Screenshot. A: next" % c)
    s.test(c, "Marks 82 / 83: corners?", ["T-LOC-03"], "Opposite corners, facing the turnbuckles", "Where? Facing?")
    for m, what in ((13, "far off, height 180"), (15, "far off, floor"), (98, "the hiding place?")):
        c = s.code()
        s.act("stv", "stand", at=1)
        s.act("rck", "stand", at=4)
        s.cam(63, ["stv", "rck"])
        s.bubble("%s  {rck} to mark %d" % (c, m), "(%s) A: go" % what)
        s.act("rck", "stand", mark=m)
        s.wait(90)
        s.bubble("%s  Is {rck} visible? A: next" % c)
        s.test(c, "Mark %d" % m, ["T-LOC-03"],
               "Gone from view (mark 98 at y 1000, z -5000)" if m == 98 else "Unknown: far end of the arena or off screen",
               "Visible? Where? Any glitch?")
    c = s.code()
    s.bubble("%s  {rck} back from mark 98" % c, "to spot 2. A: go")
    s.act("rck", "stand", at=2)
    s.wait(60)
    s.test(c, "Back from mark 98", ["T-LOC-03"], "Reappears on spot 2 at once", "OK?")
    s.bubble("End of F07. A: the match (it ends by itself).")

    # F08-F10: the camera moves no compiler names
    def shot_story(sid, stub, menu, title, about, groups):
        s = add(Story(sid, stub, menu, "followup", title, {"stv": stv, "rck": rck}, about, opponent="rck"))
        for place, shots in groups:
            pname = PLACE_NAME[place]
            s.set_place(place, [{"who": "stv", "at": 1}, {"who": "rck", "at": 2}], camera="two")
            s.bubble("FOLLOW-UP %s: NEW SHOTS, %s" % (sid, pname), "Each: label, A, the shot (locked) plays,",
                     "then a bubble: screenshot, A for the next.")
            for shot in shots:
                c = s.code()
                s.bubble("%s  NEXT: CAM %d, %s" % (c, shot, pname), "(%s). A: show it" % shot_text(shot))
                s.cam_locked(shot)
                chunked_wait(s, NEW_SHOTS[shot][1] + 40)
                s.bubble("%s  CAM %d, end. Screenshot, A: next" % (c, shot))
                s.test(c, "Shot %d, %s (%s)" % (shot, pname.lower(), shot_text(shot)), ["T-CAM-06"],
                       "Unknown framing (snapshot: %s)" % shot_text(shot),
                       "Useful here? What it frames; good / bad / wrong place")
        s.bubble("End of %s. A: the match (it ends by itself)." % sid)

    shot_story("F08", "new_shots_ring", "LAB F08 NEW SHOTS RING", "New camera shots 56-72, ring",
               "Snapshot 1: eight scene camera moves numbered among the ring's shots that no compiler uses: cuts, a "
               "straight glide and four spline moves (62 is a 19 s move through 10 points, 72 an 8 s sweep). Austin "
               "on spot 1, The Rock on spot 2; each shot locked (raw 6000SSSS).", [NEW_SHOT_PLACES[0]])
    shot_story("F09", "unplaced_shots_ring", "LAB F09 SHOTS 121-136", "Camera shots 121-136, tried in the ring",
               "Snapshot 1: sixteen scene camera moves numbered after every place's own shots; their place is unknown. "
               "Tried in the ring first: note which ones frame the ring well.", [(7, UNPLACED_SHOTS)])
    shot_story("F10", "new_shots_backstage", "LAB F10 SHOTS BACKSTAGE", "New camera shots, backstage",
               "Snapshot 1: thirteen scene camera moves numbered among the backstage places' shots. Each is tried in "
               "the place its number suggests (104 and 105 in both the hall and the pool hall).",
               NEW_SHOT_PLACES[1:])


def make_all():
    del STORIES[:]
    snapshot_story()
    camera_stories()
    laugh_stories()
    anim_catalogue()
    location_stories()
    experimental_stories()
    followup_stories()
    files = {}
    for s in STORIES:
        rel = os.path.join(s.lab, s.file)
        files[rel] = json.dumps(s.json(), indent=1, ensure_ascii=False) + "\n"
    manifest = {"version": VERSION, "marker": MARKER, "stories": [
        {"id": s.sid, "file": s.file, "lab": s.lab, "menu": s.menu, "title": s.title, "about": s.about, "risk": s.risk,
         "tests": s.tests} for s in STORIES]}
    files["manifest.json"] = json.dumps(manifest, indent=1, ensure_ascii=False) + "\n"
    files.update(results_templates(manifest))
    return files


LAB_TITLES = {"snapshot": "Runtime Table Extraction (snapshot)", "camera": "Camera Lab", "animation": "Animation Lab",
              "location": "Location and Interaction Lab", "experimental": "Experimental Lab",
              "followup": "Follow-up Lab (after snapshot 1)"}


def results_templates(manifest):
    out = {}
    cols = ["Code", "Story file", "Menu name", "Test plan IDs", "What is tested", "Expected (source / docs)",
            "Record", "Result (OK / DIFFERENT / CRASH / FREEZE / NOT RUN)", "What you saw", "Video time", "Notes"]
    rows_all = []
    for lab in LAB_TITLES:
        rows = []
        for st in manifest["stories"]:
            if st["lab"] != lab:
                continue
            for t in st["tests"]:
                rows.append([t["code"], st["file"], st["menu"], " ".join(t["tests"]), t["what"], t["expect"], t["record"],
                             "", "", "", ""])
        rows_all += rows
        out[os.path.join("results", "results_%s.csv" % lab)] = to_csv(cols, rows)
    out[os.path.join("results", "results_all.csv")] = to_csv(cols, rows_all)
    # one plain-text sheet a person can fill in without Excel (all labs, and the follow-up lab alone)
    out[os.path.join("results", "results_sheet.txt")] = sheet(manifest, LAB_TITLES)
    out[os.path.join("results", "results_sheet_followup.txt")] = sheet(manifest, ["followup"])
    return out


def sheet(manifest, labs):
    lines = ["NMU Cutscene Lab Phase 2 - test results (%s)" % VERSION, "",
             "Fill in one line per code. Result: OK / DIFFERENT / CRASH / FREEZE / NOT RUN.",
             "Game version: Ultimate No Mercy 0.87.0    Date:            Tester:", ""]
    for lab in labs:
        lines += ["=" * 78, LAB_TITLES[lab], "=" * 78]
        for st in manifest["stories"]:
            if st["lab"] != lab:
                continue
            lines += ["", "%s  %s  (%s)" % (st["menu"], st["title"], st["file"])]
            for t in st["tests"]:
                lines.append("  %-7s %-60s Result: ______  Notes:" % (t["code"], t["what"][:60]))
        lines.append("")
    return "\r\n".join(lines) + "\r\n"


def to_csv(cols, rows):
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator="\r\n")
    w.writerow(cols)
    w.writerows(rows)
    return "﻿" + buf.getvalue()      # (a BOM so Excel opens it as UTF-8)


def main():
    files = make_all()
    check = "--check" in sys.argv
    bad = 0
    want = set()
    for rel, text in sorted(files.items()):
        path = os.path.join(LABS, rel)
        want.add(os.path.normpath(path))
        old = open(path, encoding="utf-8", newline="").read() if os.path.exists(path) else None
        if old != text:
            if check:
                print("labgen --check: %s is not current" % rel)
                bad += 1
            else:
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "w", encoding="utf-8", newline="") as f:
                    f.write(text)
    for root, _, names in os.walk(LABS):
        for n in names:
            p = os.path.normpath(os.path.join(root, n))
            if p not in want:
                if check:
                    print("labgen --check: %s is not made by labgen" % os.path.relpath(p, LABS))
                    bad += 1
                else:
                    os.remove(p)
    n = sum(1 for r in files if r.endswith(".json") and r != "manifest.json")
    t = sum(len(s.tests) for s in STORIES)
    print("labgen: %d stories, %d test items%s" % (n, t, " (check: %d stale)" % bad if check else ""))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
