#!/usr/bin/env python3
"""M5.1 -- Native Backstage Production: writes the five short test stories (stories/nmu_m51_t1_hallway.json ... t5).

Why a generator: every camera and every position in these tests is a number in the backstage sets' own coordinates
(data/backstage_geometry.json: the marks and the native camera eyes read from the game by Snapshot 1). The script
keeps the choreography and the numbers in one place, solves each shot's look height so no head is in the speech
bubble's part of the picture (reference section 5), and prints one line per shot: distance to each wrestler, the
angle between a wrestler's facing and the camera, and where the head lands. The JSON files are the product; this
script only makes them again. Nothing here is checked in the game.

    python3 nmu-lab/directing/tools/gen_m51.py            # write the five stories
    python3 nmu-lab/directing/tools/gen_m51.py --report   # also print the shot report
"""

import json, math, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
DIR = os.path.dirname(HERE)
GEO = json.load(open(os.path.join(DIR, "data", "backstage_geometry.json"), encoding="utf-8"))
OUT = os.path.join(DIR, "stories")
TV = math.tan(math.radians(16.5))
TH = TV * 4 / 3
REPORT = []


# ---------------------------------------------------------------- raw blocks
def v(n):
    n = int(round(n))
    if abs(n) > 9999:
        raise SystemExit("value %d is out of the 4-digit range" % n)
    return {"raw": ("7C00%04d" if n >= 0 else "7D00%04d") % abs(n)}


def cmd(head, *vals):
    return [{"raw": head}] + [v(x) for x in vals]


def carried(head, *vals):          # a MUSIC-like command: right behind the do-nothing step 5B000000
    return [{"raw": "5B000000"}] + cmd(head, *vals)


def pause(frames):
    out = []
    while frames > 0:
        n = min(frames, 254)
        out.append({"raw": "5B%02X0000" % n})
        frames -= n
    return out


def POS(x, y, z, f): return cmd("7E000100", x, y, z, f)
def FACE(f): return cmd("7E000300", f)
def CAM(eye, look): return cmd("7E000200", *eye, *look)
def GLIDE(eye, look, frames): return cmd("7E000600", *eye, *look, frames)
def FOLLOW(w, mode, ex, ey, ez, ly): return cmd("7E000800", w, mode, ex, ey, ez, ly)
def TURN(f): return cmd("7E000500", f)
def WALK(pts, final): return cmd("7E0004%02d" % len(pts), *[c for p in pts for c in p], final)
def CROWD(cue, level, delay): return carried("7E000A00", cue, level, delay)
def MIX(music, loop): return carried("7E000B00", music, loop)
def MOVE(a, b, fa, fb, end): return carried("7E000D00", a, b, fa, fb, end)
def ANIM(w, anim, end, delay): return carried("7E000C00", w, anim, end, delay)


# ---------------------------------------------------------------- geometry
def mark(m): return GEO["marks"][str(m)]
def yaw(dx, dz): return math.degrees(math.atan2(dx, dz)) % 360
def angdiff(a, b): return abs((a - b + 180) % 360 - 180)
def deg(f4096): return f4096 * 360.0 / 4096


def project(eye, look, p):
    f = [look[k] - eye[k] for k in range(3)]
    n = math.sqrt(sum(c * c for c in f)); f = [c / n for c in f]
    r = [f[2], 0.0, -f[0]]; rn = math.hypot(r[0], r[2]); r = [r[0] / rn, 0.0, r[2] / rn]
    u = [f[1] * r[2] - f[2] * r[1], f[2] * r[0] - f[0] * r[2], f[0] * r[1] - f[1] * r[0]]
    if u[1] < 0: u = [-c for c in u]
    d = [p[k] - eye[k] for k in range(3)]
    z = sum(d[k] * f[k] for k in range(3))
    if z < 1: return None
    return sum(d[k] * r[k] for k in range(3)) / z / TH, sum(d[k] * u[k] for k in range(3)) / z / TV, z


def look_height(eyes, at_xz, actors, head=0.22, must=()):
    """the lowest look y at which, from every eye given (the ends of a glide), each wrestler in `must` is in the picture
    (face inside it) and no head that is in the picture is above `head` (1 = the picture's top; the bubble starts at 0.34)"""
    if isinstance(eyes[0], (int, float)): eyes = [eyes]
    for y in range(40, 300, 2):
        ok = True
        for eye in eyes:
            look = (at_xz[0], y, at_xz[1])
            for r, (x, z, f) in actors.items():
                face, top = project(eye, look, (x, 160, z)), project(eye, look, (x, 178, z))
                inside = face is not None and abs(face[0]) <= 0.95 and abs(face[1]) <= 0.95
                if r in must and not inside:
                    ok = False
                if face and abs(face[0]) <= 1 and abs(face[1]) <= 1 and top[1] > head:
                    ok = False
        if ok:
            return y
    raise SystemExit("no look height for eye %s looking at %s" % (eyes, at_xz))


def glide_looks(eye0, eye1, at0, at1, actors, must, head=0.12):
    """look points for the two ends of a GLIDE (each solved at its own eye) and a sampled check of the frames between:
    the eye and the look both move between the ends (smoothstep), every head in the picture stays below 0.34"""
    l0 = (at0[0], look_height([eye0], at0, actors, head, must), at0[1])
    l1 = (at1[0], look_height([eye1], at1, actors, head, must), at1[1])
    for k in range(1, 20):
        t = k / 20.0
        t = t * t * (3 - 2 * t)
        eye = [eye0[c] + (eye1[c] - eye0[c]) * t for c in range(3)]
        look = [l0[c] + (l1[c] - l0[c]) * t for c in range(3)]
        for r, (x, z, f) in actors.items():
            top, face = project(eye, look, (x, 178, z)), project(eye, look, (x, 160, z))
            if top and face and abs(face[0]) <= 1 and abs(face[1]) <= 1 and top[1] > 0.34:
                raise SystemExit("glide frame %d/20: %s's head at %.2f" % (k, r, top[1]))
    return l0, l1


class Demo:
    def __init__(self, name, menu, title, cast, order, comment, requirement):
        self.name, self.menu, self.title, self.cast, self.order = name, menu, title, cast, order
        self.comment, self.requirement = comment, requirement
        self.steps, self.actors, self.speaker = [], {}, None

    def n(self, role): return self.order.index(role)

    def add(self, *items):
        for it in items:
            self.steps.extend(it if isinstance(it, list) else [it])

    def at(self, role, x, z, f):
        self.actors[role] = (x, z, f)

    def place(self, role, spot, x, z, f, y=0):
        """the wrestler stands on spot `spot` (a native mark) and is directed to x, z, f (degrees)"""
        self.add({"who": role, "do": "stand", "at": spot}, POS(x, y, z, f))
        self.at(role, x, z, f)

    def shot(self, label, on, eye, at_xz, kind="close", head=0.22, roles=None, look_y=None, must=None):
        """a camera step with a fixed CAM; the look height solved so every head in the picture is below the bubble"""
        roles = roles or list(self.actors)
        sub = {r: self.actors[r] for r in roles if r in self.actors}
        if must is None:
            must = [r for r in on if r in sub] if kind in ("two", "wide") else [roles[0]]
        ly = look_y if look_y is not None else look_height(eye, at_xz, sub, head, must)
        look = (at_xz[0], ly, at_xz[1])
        self.add({"camera": kind, "on": on}, CAM(eye, look))
        self.log(label, eye, look, sub)
        return eye, look

    def log(self, label, eye, look, sub):
        lines = ["%s / %s: eye %s look %s" % (self.name, label, tuple(round(c) for c in eye), tuple(round(c) for c in look))]
        for r, (x, z, f) in sub.items():
            fc, tp, ft = project(eye, look, (x, 160, z)), project(eye, look, (x, 178, z)), project(eye, look, (x, 0, z))
            d = math.hypot(eye[0] - x, eye[2] - z)
            off = angdiff(yaw(eye[0] - x, eye[2] - z), f)
            in_pic = fc is not None and abs(fc[0]) <= 1 and abs(fc[1]) <= 1
            lines.append("    %-4s %4.0f from the eye, %3.0f deg off his facing, %s" % (
                r, d, off, ("face (%.2f, %.2f) head %.2f feet %.2f" % (fc[0], fc[1], tp[1], ft[1])) if in_pic else "not in the picture"))
        REPORT.extend(lines)

    def say(self, role, text):
        self.add({"who": role, "say": text, "camera": False})

    def stand(self, role, wait=None):
        s = {"who": role, "do": "stand"}
        if wait: s["wait"] = wait
        self.add(s)

    def walk(self, role, m, pts, final, wait=True, kind="walk", camera=None):
        st = {"who": role, "do": kind, "mark": m, "wait": wait}
        if camera is False: st["camera"] = False         # a door mark's own shot is not wanted: the custom camera stays
        self.add(st, WALK(pts, final))

    def write(self):
        node = {"scene": self.steps,
                "match": {"type": "single", "slots": ["player", ["big_show", "kane"]]},
                "requirement": self.requirement}
        story = {"$comment": self.comment, "title": self.title, "menu": self.menu, "championship": "world",
                 "cast": self.cast, "start": "demo", "nodes": {"demo": node}}
        path = os.path.join(OUT, self.name + ".json")
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            json.dump(story, f, indent=1, ensure_ascii=False)
            f.write("\n")
        return path


def scan_order(steps):
    """the compiler's numbering: the order the steps name a wrestler (who, with, on)"""
    seen = []
    for st in steps:
        if not isinstance(st, dict): continue
        for k in ("who", "with"):
            if k in st and st[k] not in seen: seen.append(st[k])
        if "on" in st:
            for w in (st["on"] if isinstance(st["on"], list) else [st["on"]]):
                if w not in seen: seen.append(w)
    return seen


NOTE = ("NMU Directing M5.1 (add-on 0.7.0, unchanged), non-canon, %s. Built by tools/gen_m51.py from the backstage sets' own "
        "marks and camera eyes (data/backstage_geometry.json, Snapshot 1). STATIC checks only: nothing here has been seen in the game.")


# ================================================================= T1 HALLWAY
def t1():
    d = Demo("nmu_m51_t1_hallway", "NMU M51 T1 - HALLWAY", "NMU Directing M5.1 T1: the hallway (Triple H, Vince McMahon)",
             {"vin": "vince_mcmahon", "hhh": "triple_h"}, ["vin", "hhh"], NOTE % "T1 the hallway",
             "Hallway test finished. The match is a normal\nmatch; you can quit the game here.")
    # evidence: marks 55 (0,-600) door 1, 56 (0,-50), 59 (0,-60), 60 (0,60), 62 (-75,-150); native eyes 106 (-21,164,552),
    # 79 (-118,201,137), 81 (-118,45,-113), 82 start (230,169,-130). Inferred: the floor at (0, 60..170) is the same floor.
    W = (-21, 164, 552)                               # native eye 106, looking down the hall
    d.add({"place": "hall"})
    d.add({"music": "on"}, MIX(28, -1))               # R1: the backstage song kept (the R0 audio had it), lowered from 128 to 28 (-13 dB)
    d.add(CROWD(0, 128, 0))                           # R1: the arena's loop at its top level, far off (backstage level of the game: 80-112)
    d.place("vin", 1, 0, 170, 180)                    # start of the approach (inferred floor); his own spot 1 = mark 59
    d.shot("opening wide", ["vin"], W, (0, -20), "wide")
    d.add(pause(90))
    d.add(CROWD(74, 36, 0))                           # R1: one soft low murmur (cue 74, type UNVERIFIED) as the door opens
    d.add({"who": "hhh", "do": "walk", "wait": True})            # the game's own door 1 walk (mark 55 -> 56) and its shot 77
    d.at("hhh", 0, -50, 0)
    d.stand("hhh")
    d.shot("wide, both", ["hhh", "vin"], W, (0, 60), "wide", head=0.30)
    d.add(pause(30))
    d.walk("vin", 59, [(0, 0, 60)], 180)
    d.at("vin", 0, 60, 180)
    d.stand("vin")
    d.add(pause(15))
    CH = (-118, 150, 137)                             # native eye 79's place (close on mark 56/59)
    CV = (-118, 120, -113)                            # native eye 81's place, raised from 45 to 120
    TWO = (230, 169, -130)                            # native eye 82 start (the game's two-shot)
    lines = [("hhh", "Mr. McMahon. You wanted to see me?"),
             ("vin", "I did. Tonight's main event just changed."),
             ("hhh", "Changed how?"),
             ("vin", "That is for me to know and for you to win.")]
    for who, text in lines:
        if who == "hhh": d.shot("close Triple H", ["hhh"], CH, (0, -50), roles=["hhh"])
        else: d.shot("close Vince", ["vin"], CV, (0, 60), roles=["vin"])
        d.say(who, text)
    d.shot("two-shot", ["hhh", "vin"], TWO, (0, 5), "two", head=0.30)
    d.say("hhh", "Then I will see you after the show.")
    d.say("vin", "Make it a good show.")
    d.stand("hhh"); d.stand("vin")
    d.add(pause(20))
    d.shot("exit wide", ["hhh", "vin"], W, (-30, -150), "wide", head=0.30)
    d.add(CROWD(73, 30, 0))                           # R1: a second, softer murmur (cue 73, UNVERIFIED)
    d.add(pause(20))
    d.walk("hhh", 62, [(-75, 0, -150), (-75, 0, -450)], 180)     # off along door 2's line (57 -> 58), away from Vince
    d.at("hhh", -75, -450, 180)
    d.stand("hhh")
    d.add({"music": "off"})                           # the song's own fade (effect 8) as before
    # closing: Vince alone, fixed close from the -z side (native eye 81's place), held 4 s
    CL = (-118, 120, -113)
    d.shot("closing, Vince", ["vin"], CL, (0, 60), roles=["vin"])
    d.add(pause(120))
    return d


# ================================================================= T2 LOCKER ROOM
def t2():
    d = Demo("nmu_m51_t2_locker_room", "NMU M51 T2 - LOCKER ROOM", "NMU Directing M5.1 T2: the locker room (four wrestlers)",
             {"hhh": "triple_h", "xpc": "x_pac", "rdd": "road_dogg", "ass": "mr_ass"}, ["hhh", "rdd", "xpc", "ass"],
             NOTE % "T2 the locker room", "Locker room test finished. The match is a normal\nmatch; you can quit the game here.")
    # marks: 47 (155,-180) f45, 48 (85,-180) f45, 46 (305,-90) f225, 45 (235,-90) f225, 44 (0,225) f0 (the way in);
    # eyes: 88 end (212,180,123) in front of the 47/48 row, 91 end (174,170,-295) in front of the 45/46 row, 94 (-40,76,445) wide.
    FB = (212, 180, 123)
    FA = (174, 170, -295)
    WIDE = (-40, 76, 445)
    d.add({"place": "locker room"})
    d.add(CROWD(0, 100, 0))                           # R1: the arena's loop, a little under the top (measured: about -46 dBFS)
    d.add({"music": "on"}, MIX(10, -1))               # R1: the game's backstage song (7) as a faint bed: 10/128 of its normal level
    d.place("hhh", 7, 155, -180, 45)                  # mark 47, native
    d.place("rdd", 8, 50, -180, 45)                   # 35 beyond mark 48 along the row (gap to hhh 105)
    d.place("xpc", 6, 340, -90, 225)                  # 35 beyond mark 46 along the row
    d.shot("opening group wide", ["hhh", "rdd", "xpc"], WIDE, (190, -135), "wide", head=0.30)
    d.add(pause(75))
    CH = (FB[0] + (155 - FB[0]) * 0.2, FB[1], FB[2] + (-180 - FB[2]) * 0.2)
    CR = (FB[0] + (50 - FB[0]) * 0.2, FB[1], FB[2] + (-180 - FB[2]) * 0.2)
    CX = CA = FA                                      # (a point nearer them would be under 100 from Triple H)
    d.shot("Road Dogg", ["rdd"], CR, (50, -180), roles=["rdd", "hhh", "xpc"])
    d.say("rdd", "Listen up. Ten minutes until we are out there.")
    d.shot("Triple H", ["hhh"], CH, (155, -180), roles=["hhh", "rdd", "xpc"])
    d.say("hhh", "Then we do it my way. Same plan as last week.")
    d.shot("X-Pac", ["xpc"], CX, (340, -90), roles=["xpc", "hhh", "rdd"])
    d.say("xpc", "Same plan? I never saw a plan.")
    d.stand("rdd"); d.stand("hhh"); d.stand("xpc")
    d.add(pause(20))
    # Mr. Ass comes in by the room's own way in (mark 44 -> 45), the wide shot holding: the one controlled movement
    d.at("ass", 0, 225, 143)
    d.shot("wide, a man at the door", ["hhh", "rdd", "xpc"], WIDE, (190, -135), "wide", head=0.30, roles=["hhh", "rdd", "xpc", "ass"])
    d.add(pause(1))
    d.add({"who": "ass", "do": "stand", "at": 4}, POS(0, 0, 225, 143))
    d.add(pause(30))
    d.walk("ass", 44, [(235, 0, -90)], 225)
    d.at("ass", 235, -90, 225)
    d.stand("ass")
    d.add(pause(15))
    d.shot("Mr. Ass", ["ass"], CA, (235, -90), roles=["ass", "hhh", "rdd", "xpc"])
    d.say("ass", "Sorry I am late. Did I miss the plan?")
    d.shot("two-shot, Triple H and Mr. Ass", ["hhh", "ass"], (346, 210, -346), (195, -135), "two", head=0.30)
    d.say("hhh", "Right on time. Close in.")
    d.shot("Road Dogg", ["rdd"], CR, (50, -180), roles=["rdd", "hhh", "xpc", "ass"])
    d.say("rdd", "Everyone clear? Then let us go to work.")
    d.stand("rdd"); d.stand("hhh"); d.stand("ass"); d.stand("xpc")
    d.add(pause(20))
    # closing: the group wide, fixed (native eye 94), held 4 s
    d.shot("closing group wide", ["hhh", "rdd", "xpc", "ass"], WIDE, (190, -135), "wide", head=0.30)
    d.add({"music": "off"})                           # R1: the song's own fade (effect 8)
    d.add(pause(120))
    return d


# ================================================================= T3 BAR
def t3():
    d = Demo("nmu_m51_t3_bar", "NMU M51 T3 - BAR", "NMU Directing M5.1 T3: the pool hall / bar (Bradshaw, Faarooq)",
             {"brad": "bradshaw", "faa": "faarooq"}, ["brad", "faa"], NOTE % "T3 the bar",
             "Bar test finished. The match is a normal\nmatch; you can quit the game here.")
    # marks 51 (-30,135) f45 and 52 (50,200) f225 are the game's own pair; 54 (-125,135) f180 on the same row as 51.
    # eyes: 97 (122,250,6) -> (200,253,354) high glide, 99 (43,142,311) close on 51, 101 (134,188,-27) close on 52,
    # 98 (-287,160,-6) wide, 103 (-216,205,-37) close on 53.
    d.add({"place": "bar"})
    d.add(CROWD(0, 112, 0))                           # R1 (was 14: measured -63 dBFS, inaudible; level is linear, 112 = about -45)
    d.place("brad", 1, -30, 135, 45)                  # mark 51, native
    d.place("faa", 2, 50, 200, 225)                   # mark 52, native
    # overview: the game's own high glide (97), the look held on the middle of the room
    eye0, eye1 = (122, 250, 6), (200, 253, 354)
    look0, look1 = glide_looks(eye0, eye1, (10, 168), (10, 168), d.actors, ["brad", "faa"])
    d.add({"camera": "wide", "on": ["brad", "faa"]}, CAM(eye0, look0), GLIDE(eye1, look1, 150))
    d.log("overview glide, start", eye0, look0, d.actors)
    d.log("overview glide, end", eye1, look1, d.actors)
    d.add(pause(100))
    d.add(CROWD(74, 30, 0))                           # R1: one soft low murmur (cue 74, type UNVERIFIED) under the overview
    d.add(pause(80))
    B1, F1 = (43, 142, 311), (134, 188, -27)
    d.shot("Bradshaw", ["brad"], B1, (-30, 135), roles=["brad", "faa"])
    d.say("brad", "You are late. The first round is on you.")
    d.shot("Faarooq", ["faa"], F1, (50, 200), roles=["faa", "brad"])
    d.say("faa", "I have not decided to stay yet.")
    d.shot("Bradshaw", ["brad"], B1, (-30, 135), roles=["brad", "faa"])
    d.say("brad", "Nobody walks in here just to leave.")
    d.stand("brad"); d.stand("faa")
    d.add(pause(20))
    # controlled movement: Bradshaw walks along his own row (the game's 53 -> 54 segment), the camera on him alone
    d.shot("the walk", ["brad"], B1, (-75, 135), roles=["brad"])
    d.add(pause(1))
    d.walk("brad", 53, [(-125, 0, 135)], 70)
    d.at("brad", -125, 135, 70)
    d.stand("brad")
    d.add(pause(15))
    F2 = (-216 + (50 + 216) * 0.2, 205, -37 + (200 + 37) * 0.2)
    d.shot("Faarooq", ["faa"], F2, (50, 200), roles=["faa", "brad"])
    d.say("faa", "Then pour me one. And keep it short.")
    d.shot("Bradshaw", ["brad"], B1, (-125, 135), roles=["brad", "faa"])
    d.say("brad", "Short is how I tell everything.")
    d.stand("brad"); d.stand("faa")
    d.add(pause(20))
    # closing: Bradshaw alone, the game's own drink animation (13) once, bounded, the camera fixed (native close eye 99)
    d.shot("closing, Bradshaw", ["brad"], B1, (-125, 135), roles=["brad"])
    d.add({"who": "brad", "do": "drink", "wait": 90})
    d.stand("brad")
    d.add(pause(120))
    return d


# ================================================================= T4 PARKING LOT
def t4():
    d = Demo("nmu_m51_t4_parking_lot", "NMU M51 T4 - PARKING LOT", "NMU Directing M5.1 T4: the parking lot (Steve Austin, The Rock)",
             {"rck": "the_rock", "stv": "steve_austin"}, ["rck", "stv"], NOTE % "T4 the parking lot",
             "Parking lot test finished. The match is a normal\nmatch; you can quit the game here.")
    # marks 70 (-300,-100) f90 door 1 -> 71 (0,-100); 66 (0,-100) f90, 67 (120,-100) f270, 74 (0,-100) f270 door 3 -> 75 (-300,-100)
    # eyes: 108 (-116,188,-267) wide, 114 start (-100,109,-200) / end (200,109,-200), 112 (-138,114,-227) -> (162,114,-227),
    # 113 (202,163,-229) -> (-98,163,-229) door 3, 109 (-93,122,77), 111 (166,56,-241)
    d.add({"place": "parking lot"})
    d.add(CROWD(0, 96, 0))                            # R1: the arena's loop, outdoors a little lower (about -46 dBFS)
    d.place("rck", 2, 120, -100, 270)                 # mark 67, native
    d.add({"who": "stv", "do": "stand", "at": 5})     # mark 70, native (-300,-100) facing east: far outside the overview's picture
    d.add(pause(10))
    d.shot("overview", ["rck"], (-116, 188, -267), (30, -100), "wide", head=0.30, roles=["rck"])
    d.add(pause(90))
    # Austin from the first door (mark 70): the add-on's walk along the game's own door line, a FOLLOW shot on him.
    # FOLLOW mode 1 keeps the offset of the game's own door shot (112): eye = his place + (162, -127), eye y 114.
    d.add({"camera": "close", "on": "stv"}, FOLLOW(d.n("stv"), 1, 162, 114, -127, 165))
    d.add(pause(20))
    d.walk("stv", 70, [(0, 0, -100)], 90, camera=False)
    d.at("stv", 0, -100, 90)
    d.stand("stv")
    d.add(pause(20))
    A1, R1 = (200, 109, -200), (-100, 109, -200)
    d.shot("Austin", ["stv"], A1, (0, -100), roles=["stv", "rck"])
    d.say("stv", "You have got a lot of nerve showing up here.")
    d.shot("Rock", ["rck"], R1, (150, -122), roles=["rck", "stv"])     # (aimed past him so Austin, 141 from the eye, is out of the picture)
    d.say("rck", "You do not own this parking lot.")
    d.shot("Austin", ["stv"], A1, (0, -100), roles=["stv", "rck"])
    d.say("stv", "Maybe not. But I own what happens in it.")
    d.shot("Rock", ["rck"], R1, (150, -122), roles=["rck", "stv"])
    d.say("rck", "Then we will see who walks out first.")
    d.stand("stv"); d.stand("rck")
    d.add(pause(30))
    # Austin leaves along the third door's line (74 -> 75) toward -x, the game's own door shot (113) on him
    d.add({"who": "stv", "do": "walk", "mark": 74, "wait": True}, WALK([(-300, 0, -100)], 270))
    d.at("stv", -300, -100, 270)
    d.stand("stv")
    d.add(pause(30))
    d.shot("closing, The Rock", ["rck"], (-93, 122, 77), (120, -100), roles=["rck"])
    d.add(pause(120))
    return d


# ================================================================= T5 BOILER ROOM
def t5():
    d = Demo("nmu_m51_t5_boiler_room", "NMU M51 T5 - BOILER ROOM", "NMU Directing M5.1 T5: the boiler room (Mankind, Raven)",
             {"man": "mankind", "rav": "raven"}, ["man", "rav"], NOTE % "T5 the boiler room",
             "Boiler room test finished. The match is a normal\nmatch; you can quit the game here.")
    # marks 76 (-150,-75) f45 and 77 (-50,-10) f225 face each other 119 apart; eyes: 120 (127,103,-409) wide,
    # 118 start (0,172,-320) -> end (262,177,-102), 119 (-334,75,-8) close on 77.
    d.add({"place": "boiler room"})
    d.add(CROWD(0, 128, 0))                           # R1: the loop at its top level (about -44 dBFS): the only ambience the game has to give
    d.place("man", 3, -150, -75, 45)                  # mark 76, native
    d.place("rav", 1, -50, -10, 225)                  # mark 77, native
    W0, W1 = (127, 103, -409), (0, 172, -320)
    look, look1 = glide_looks(W0, W1, (-100, -42), (-100, -42), d.actors, ["man", "rav"])
    d.add({"camera": "wide", "on": ["man", "rav"]}, CAM(W0, look), GLIDE(W1, look1, 150))
    d.log("overview, start", W0, look, d.actors)
    d.log("overview, end", W1, look1, d.actors)
    d.add(pause(180))
    R_CAM = (-334 + (-50 + 334) * 0.2, 75, -8 + 2 * 0.2)                 # 20% from native eye 119 toward Raven
    M_CAM = (262 + (-150 - 262) * 0.35, 177, -102 + (-75 + 102) * 0.35)    # 35% from native eye 118 end toward Mankind
    d.shot("Mankind", ["man"], M_CAM, (-150, -75), roles=["man", "rav"])
    d.say("man", "You were not supposed to find this place.")
    d.shot("Raven", ["rav"], R_CAM, (-50, -10), roles=["rav", "man"])
    d.say("rav", "Everybody ends up in the dark eventually.")
    d.shot("Mankind", ["man"], M_CAM, (-150, -75), roles=["man", "rav"])
    d.say("man", "Then let me show you how it feels.")
    d.stand("man"); d.stand("rav")
    d.add(pause(20))
    # controlled approach: a fixed wide shot (native eye 120, which holds the whole fall), Mankind steps in to a lock-up distance (74) in front of
    # Raven, along the line toward native eye 118's end (the room's open side); Raven turns to meet him
    d.shot("the approach", ["man", "rav"], (127, 103, -409), (-35, -28), "two", head=0.30)
    d.add(pause(1))
    d.walk("man", 78, [(-121, 0, 11)], 106)           # (mark 78 -> 79: Raven keeps 77)
    d.at("man", -121, 11, 106)
    d.stand("man")
    d.add({"who": "rav", "do": "walk", "mark": 77, "wait": True}, TURN(1000))   # (Raven turns to Mankind, in place)
    d.at("rav", -50, -10, 286)
    d.stand("rav")
    d.add(pause(15))
    # the attack: the Stunner pair (4318 / 4319, end 1: Raven stays down); Mankind recovers (2171, then stands)
    d.shot("the attack", ["man", "rav"], (127, 103, -409), (-35, -28), "two", head=0.30)
    d.add(pause(10))
    d.add(MOVE(d.n("man"), d.n("rav"), 4318, 4319, 1))
    d.add(ANIM(d.n("man"), 2171, -1, -1))
    d.add(pause(140))
    # closing: fixed wide from the room's own wide eye (120), held 4 s; Raven is never named again
    d.shot("closing, wide", ["man"], (127, 103, -409), (-35, -28), "wide", head=0.30, roles=["man"], must=["man"])
    d.add(pause(120))
    return d


DEMOS = [t1, t2, t3, t4, t5]


def main(argv):
    for fn in DEMOS:
        d = fn()
        real = scan_order(d.steps)
        if real != d.order:
            raise SystemExit("%s: the compiler numbers the wrestlers %s, the script assumed %s" % (d.name, real, d.order))
        print("wrote", os.path.relpath(d.write()))
    if "--report" in argv:
        print("\n".join(REPORT))


if __name__ == "__main__":
    main(sys.argv[1:])
