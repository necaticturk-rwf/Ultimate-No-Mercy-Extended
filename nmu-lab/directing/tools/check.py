#!/usr/bin/env python3
"""check.py: static checks of the NMU Directing add-on (milestone 4.6). Nothing here runs the game.

    python3 nmu-lab/directing/tools/check.py [--nrm build/nmu_directing.nrm] [--out DIR] [--report FILE]

1. The demo story through both Ultimate No Mercy 0.87.0 story compilers (storyc.py and the game's arcade_stories.cpp):
   accepted, the same bytes.
2. Every directing block in it is well formed and sits right after its fallback step (POS / FACE after an actor
   command, CAM after a camera command), in the compiled commands.
3. The add-on's own C code (src/nmu_directing.c, built for this computer) on a model of a story scene's frames
   (test/host_test.c: the game's walk code ported line by line), over the compiled demo, with the wrestlers' update
   before and after the scene's frame: every placement and every first shot must be what an independent Python model of
   the rules expects, and every scene mark must be the game's again at each frame's start. Milestone 2, on the frames:
   a placement after a directed walk keeps him where he is; no jump and no step backwards; every WALK reaches its points
   and ends on its last one with its facing, every TURN with its facing; wrestlers never closer than MIN_APART; and each
   frame the add-on's camera writes, every wrestler in the picture has his head below the speech bubble, no camera
   closer than CAM_NEAR to anyone, a FOLLOW keeps its wrestler in the picture, a GLIDE ends on its framing, and no one
   speaks with his back to the camera. Milestone 3: every MUSIC acts once, in order, the frame after its step ran, with
   exactly the calls the rules give (a theme file of his: asked, then started the next frame; else the game's song;
   a stop: the game's fade and the player's), with a theme file for the second wrestler and without one. Milestone 3.1:
   every CROWD plays its cue once, its delay after its step, at its level; every MIX sets its levels once on each new
   handle of the game's song and of the crowd's loop, never on a song fading out, and the scene's end gives the loop
   the game's level back. Milestone 4: no actor step and no place step names a wrestler while an ANIM or MOVE plays on
   him (until "ANIM wrestler 0"); every ANIM, MOVE and BELT acts once, the frame after its step (plus an ANIM's delay);
   on the host test's made-up bones (two-man files sharing one origin, then each at its own man; a facing turning a
   pose's sides either way): no body ever jumps (a move's start, its hold, a get-up, a give-back), a MOVE's two bodies
   start 73.5 apart, a held receiver lies still where his move left him, and a BELT sets its bits and the belt model.
   M4 revision 2: an ANIM of the scene's own animation (1-60), played n times then held or given back by itself, and
   one chained after his animation (delay -1); no actor step names a wrestler before the add-on has given him back
   (on the host test's frames); a held animation stays held through the scene's fade-out (sequence 0x2E); the game's
   own entrance of a wrestler finds his BELT in the cast belt byte, and the bytes are the set-up's again after the
   scene. The crowd-cue test story: both compilers, the same bytes, every CROWD once at its delay.
   M4.6: BELT's optional third value, the title (-1 to 6); each entrance's caption on the host test's model of the game's
   (start_scene_entrance's carriers, the caption's timer and white-out, draw_entrance_caption_texts / carried_belt): with
   a BELT title for him earlier in the scene, the game's title text over his name on every frame it is up (till the
   white-out nears its end); without one, the game's own caption (his nickname line); title_on_the_line and the carriers
   never lent at a frame's start nor when an entrance is set up, -1 after the scene; the M4.6 demo and a unit scene
   (Steve Austin, Superstar 2, whose belt 0 the game carries as 7: the title text still the World Heavyweight one).
4. The same over every other story the compilers accept here (the Phase 2 labs, mod/stories): the add-on must change
   nothing (no directing blocks in them).
5. The built .nrm (with --nrm): exactly the two hooks (ovl_b func_80106AB0 entry, func_8010DD38 entry), no replaced
   function, two imports (the program's recomp_arcade_entrance_media and recomp_arcade_heap_note); and each hook is a place compiled into 0.87.0's converted code (lifted_changed.inc
   lift_hook_places). A hook anywhere else in a converted function is never called: that is why milestone 1 did nothing.
"""

import glob, json, math, os, struct, subprocess, sys, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
DIR = os.path.dirname(HERE)
REPO = os.path.abspath(os.path.join(DIR, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "nmu-lab", "phase2", "tools"))
import storylib  # noqa: E402

DEMO = os.path.join(DIR, "stories", "nmu_m1_directing_demo.json")
M46_DEMO = os.path.join(DIR, "stories", "nmu_m46_title_captions.json")   # (M4.6) the championship captions test
STAGED = [(os.path.join(DIR, "stories", n), t) for n, t in   # (M4.5 revision 1) the staged diagnostic tests 1-5
          (("nmu_m45r1_t1_four_native.json", 1), ("nmu_m45r1_t2_extra_check.json", 2), ("nmu_m45r1_t3_extra_hidden.json", 3),
           ("nmu_m45r1_t4_one_plus_extra.json", 4), ("nmu_m45r1_t5_five_static.json", 5),
           ("nmu_m45_dx_ambush_dynamic.json", 6))]   # (after R2's tests passed in the game) 6: the dynamic five-wrestler demo
CROWD_TEST = os.path.join(DIR, "stories", "nmu_m4_crowd_test.json")
FILES = (1737, 9458)                             # ANIM / MOVE: animation files 10000 + value, 0x2DD9-0x4C02
SCENE_ANIMS = (1, 60)                            # (M4 revision 2) ANIM: the scene's own animation values
PAIR_FRONT = 73.5
ENTRANCE, WALK = (0, 26), (10, 22, 34, 40)       # storyc.py ANIMS; walks 34 and 40: SNAPSHOT_1_FINDINGS.md
OVL_B = 0x81210
HOOKS = {(OVL_B, 0x80106AB0, 0), (OVL_B, 0x8010DD38, 0)}
LIFT_PLACES = os.path.join(REPO, "exe", "WWFNoMercyRecomp", "src", "game", "lifted_changed.inc")
SIZES = {1: 4, 2: 6, 3: 1, 5: 1, 6: 7, 7: 8, 8: 6, 9: 2, 10: 3, 11: 2, 12: 4, 13: 5, 14: 2, 15: 7, 17: 1}   # (WALK: 3 n + 1; XWALK: 3 n + 3)
NAMES = {1: "POS", 2: "CAM", 3: "FACE", 4: "WALK", 5: "TURN", 6: "GLIDE", 7: "ORBIT", 8: "FOLLOW", 9: "MUSIC",
         10: "CROWD", 11: "MIX", 12: "ANIM", 13: "MOVE", 14: "BELT", 15: "EXTRA", 16: "XWALK", 17: "DIAG"}
N_ACTORS, FIRST_EXTRA = 8, 4                     # (M4.5) wrestlers 0-3 the scene's, 4-7 the add-on's extra ones
IMPORTS = {"recomp_arcade_entrance_media", "recomp_arcade_heap_note"}   # (M4.5: the heap note)
CAST = [0x0100, 0x1101, 0x0102, 0x0103]           # the host test's cast words: Superstar 0x100 + slot, slot 1 in costume 1
TOWARD = 1000                                    # a facing 1000-1003: toward wrestler 0-3
MIN_APART, CAM_NEAR, HEAD_MAX = 100.0, 100.0, 0.36   # units, units, the head top's height in the picture (1 = its top)
LINE_APART = 65.0     # (M4.5 R4) two in a row, shoulder to shoulder, facing one way (the DX line-up, approved in the game)
PASS_APART = 75.0     # (M4.5 R4) one walking past another (the DX aisle and apron, approved in the game)
TITLE_TEXTS = [0xF11B + t for t in range(7)]   # (M4.6) 0x801254F0 in 0.87.0 (the user's RAM dumps): World Heavyweight,
NICK = -2                                        #   Tag Team, Intercontinental, European, Hardcore, Light Heavyweight,
N_TITLES = 7                                     #   Women's Champion; NICK: the caption's own line (his nickname)
TV = math.tan(math.radians(16.5))                # the scene lens: 33 degrees high, 4:3
TH = TV * 4 / 3


def words_of(pk):
    return [struct.unpack(">I", c)[0] for c in pk.cmds]


def starts_of(pk):
    return [struct.unpack(">HHBB", s)[1] for s in pk.scenes]


def value(w):
    b0 = w >> 24
    if b0 not in (0x7C, 0x7D) or (w >> 16) & 0xFF:
        return None
    digits = "%04X" % (w & 0xFFFF)
    if not digits.isdigit():
        return None
    return -int(digits) if b0 == 0x7D else int(digits)


def block(ws, i):
    """(kind, values) of a directing block at i, or None"""
    if i >= len(ws) or ws[i] >> 16 != 0x7E00:
        return None
    kind, cnt = (ws[i] >> 8) & 0xFF, ws[i] & 0xFF
    if kind == 4:
        if not 1 <= cnt <= 8:
            return None
        n = 3 * cnt + 1
    elif kind == 16:
        if not 0 <= cnt <= 8:
            return None
        n = 3 * cnt + 3
    elif kind in SIZES and cnt == 0:
        n = SIZES[kind]
    else:
        return None
    vals = [value(w) for w in ws[i + 1:i + 1 + n]]
    if len(vals) != n or None in vals:
        return None
    if kind == 14 and i + 1 + n < len(ws) and value(ws[i + 1 + n]) is not None:   # (M4.6) BELT's title
        vals.append(value(ws[i + 1 + n]))
    return kind, vals


def facing(deg):
    u = int((deg * 4096 + (180 if deg >= 0 else -180)) / 360)   # C: integer division toward zero
    return u & 4095


def structure(ws):
    """Every 0x7A-0x7F word must belong to a well-formed block right after its fallback command."""
    errs, blocks, i = [], 0, 0
    while i < len(ws):
        w = ws[i]
        if 0x7A <= w >> 24 <= 0x7F:
            b = block(ws, i)
            if b is None:
                errs.append("command %d: %08X is not the start of a well-formed directing block" % (i, w))
                i += 1
                continue
            prev = ws[i - 1] >> 24 if i else 0
            walk = prev >> 4 == 2 and (ws[i - 1] & 0xFF) in WALK
            if b[0] in (1, 3) and not (0x20 <= prev <= 0x23 and not walk):
                errs.append("command %d: %s not right after a standing actor command (%02X)" % (i, NAMES[b[0]], prev))
            if b[0] in (4, 5) and not (0x20 <= prev <= 0x23 and walk):
                errs.append("command %d: %s not right after a walk or run command" % (i, NAMES[b[0]]))
            if b[0] in (2, 7, 8) and prev >> 4 != 6:
                errs.append("command %d: %s not right after a camera command (%02X)" % (i, NAMES[b[0]], prev))
            if b[0] in (9, 10, 11, 12, 13, 14, 15, 16, 17) and (i == 0 or ws[i - 1] >> 28 in (0, 7) or ws[i - 1] >> 28 >= 0xB):
                errs.append("command %d: %s not right after an ordinary step" % (i, NAMES[b[0]]))
            if b[0] == 10 and not ((b[1][0] == 0 or 69 <= b[1][0] <= 88) and 0 <= b[1][1] <= 128 and 0 <= b[1][2] <= 600):
                errs.append("command %d: CROWD %s: cue 0 (the arena's loop, R3) or 69 to 88, level 0 to 128, delay 0 to 600 frames" % (i, b[1]))
            if b[0] == 11 and not (-1 <= b[1][0] <= 256 and -1 <= b[1][1] <= 128):
                errs.append("command %d: MIX %s: music -1 to 256, ambience -1 to 128" % (i, b[1]))
            v = b[1]
            if b[0] == 12 and not (0 <= v[0] < N_ACTORS and (v[1] in (0, -9) or FILES[0] <= v[1] <= FILES[1]
                                                       or SCENE_ANIMS[0] <= v[1] <= SCENE_ANIMS[1])
                                   and -9 <= v[2] <= 9 and (0 <= v[3] <= 600 or v[3] == -1)):
                errs.append("command %d: ANIM %s: wrestler 0-7, animation 0, -9, 1-60 or %d-%d, end -9 to 9, delay 0-600 "
                            "or -1" % ((i, v) + FILES))
            if b[0] == 13 and not (0 <= v[0] < N_ACTORS and 0 <= v[1] < N_ACTORS and v[0] != v[1] and FILES[0] <= v[2] <= FILES[1]
                                   and FILES[0] <= v[3] <= FILES[1] and v[4] in (0, 1)):
                errs.append("command %d: MOVE %s: two different wrestlers 0-7, animations %d-%d, end 0 or 1" % ((i, v) + FILES))
            if b[0] == 14 and not (0 <= v[0] <= 3 and -1 <= v[1] <= 8 and (len(v) == 2 or -1 <= v[2] < N_TITLES)):
                errs.append("command %d: BELT %s: wrestler 0-3, belt -1 to 8, title (M4.6, optional) -1 to 6" % (i, v))
            if b[0] == 9 and (not -1 <= b[1][0] < N_ACTORS or not 0 <= b[1][1] <= 600):
                errs.append("command %d: MUSIC %s: wrestler -1 to 7, fade 0 to 600 frames" % (i, b[1]))
            if b[0] == 8 and not 0 <= v[0] < N_ACTORS:
                errs.append("command %d: FOLLOW %s: wrestler 0-7" % (i, v))
            if b[0] == 15 and not (FIRST_EXTRA <= v[0] < N_ACTORS and -1 <= v[1] <= 4095 and 0 <= v[2] <= 3 and
                                   (-360 <= v[6] <= 360 or TOWARD <= v[6] < TOWARD + N_ACTORS)):
                errs.append("command %d: EXTRA %s: wrestler 4-7, Superstar -1 to 4095, costume 0-3, facing -360 to 360 "
                            "or 1000-1007" % (i, v))
            if b[0] == 17 and not 0 <= v[0] <= 2:
                errs.append("command %d: DIAG %s: level 0, 1 or 2" % (i, v))
            if b[0] == 16 and not (FIRST_EXTRA <= v[0] < N_ACTORS and v[1] in (0, 1) and
                                   (-360 <= v[-1] <= 360 or TOWARD <= v[-1] < TOWARD + N_ACTORS)):
                errs.append("command %d: XWALK %s: wrestler 4-7, run 0 or 1, facing -1, -360 to 360 or 1000-1007" % (i, v))
            if b[0] == 6 and not (i >= 8 and ws[i - 7] >> 24 == 0x7E and block(ws, i - 7) and block(ws, i - 7)[0] == 2
                                  and ws[i - 8] >> 28 == 6):
                errs.append("command %d: GLIDE not right after a CAM block" % i)
            if (w >> 16) & 0xFF:
                errs.append("command %d: byte 1 must be 0 (it is the game's skip count)" % i)
            blocks += 1
            i += 1 + len(b[1])
            continue
        i += 1
    return blocks, errs


def directed_walk(ws, j, flags):
    b = block(ws, j + 1)
    return bool(flags[j] & 2) and b is not None and b[0] in (4, 5)


def moves(b, who):
    """An ANIM or MOVE block that plays an animation on wrestler who, or gives him the scene's own back"""
    return bool(b) and ((b[0] == 12 and b[1][0] == who) or (b[0] == 13 and who in b[1][:2]))


def anim_rules(ws, starts):
    """Milestone 4: while an ANIM or MOVE plays on a wrestler (from its block to "ANIM wrestler 0"), no actor command
    names him and no place command comes (an actor command restarts the animation he plays; the compiler's narration and
    "if" steps place everyone again)"""
    errs = []
    for start in starts:
        on, i = set(), start
        while i < len(ws) and not (ws[i] >> 28 == 0 or ws[i] >> 28 >= 0xB):
            w = ws[i]
            b = block(ws, i + 1) if w >> 28 != 7 else None
            if w >> 28 == 2 and (w >> 24) & 0xF in on:
                errs.append("command %d: an actor command for wrestler %d while an ANIM / MOVE plays on him" % (i, (w >> 24) & 0xF))
            if w >> 28 == 1 and on:
                errs.append("command %d: a place command while ANIM / MOVE plays on wrestler(s) %s" % (i, sorted(on)))
            if b and b[0] == 12:                       # (end -1 to -9: given back by itself; the frames check when)
                (on.discard if b[1][1] == 0 or b[1][2] < 0 else on.add)(b[1][0])
            if b and b[0] == 13:
                on.update(b[1][:2])
            i += 1
    return errs


def chain(ws, i, start, flags):
    """The directed place of the standing actor command at i: its own block, or the last one before it in the script for
    the same wrestler on the same mark (a FACE keeps the position of a POS before it); a directed walk (WALK, TURN) that
    ended on this mark: where he is ("live"); another mark, any other walk or an entrance for him ends it.
    (position, "live" or None; degrees or None)"""
    who, m = (ws[i] >> 24) & 0xF, (ws[i] >> 8) & 0xFF
    pos = face = None
    for j in range(i, start - 1, -1):
        w = ws[j]
        if j != i and w >> 28 not in (2, 7) and moves(block(ws, j + 1), who):   # (milestone 4: where his animation left him)
            return "live", face
        if w >> 28 != 2 or (w >> 24) & 0xF != who:
            continue
        if j != i and directed_walk(ws, j, flags) and ((w >> 8) & 0xFF) + 1 == m:
            return "live", face
        if (w >> 8) & 0xFF != m or flags[j]:
            break
        b = block(ws, j + 1)
        if b and b[0] == 3 and face is None:
            face = b[1][0]
        if b and b[0] == 1:
            if face is None:
                face = b[1][3]
            pos = tuple(b[1][:3])
            break
    return pos, face


REAL_MARKS = {}      # (M5.1) mark -> (x, y, z, facing) the game's real values, for a backstage demo; else made-up (below)


def mark_tuple(m):
    """x, y, z, facing of mark m as the host test holds it: its real values when the demo has them, else made up"""
    return REAL_MARKS.get(m, (1000 + m, 2000 + m, 3000 + m, m * 8))


def model(ws, starts, flags):
    """The rules, written independently of the C code: the events the add-on must produce. A run's directed places are
    in their marks before it starts, so every placement on such a mark in that run gets it (the last one written). A
    placement where he is now ("live": after a directed walk, or a directed walk's start) can't be known here: LIVE, and
    the frame checks hold it to the wrestler's place just before. Only for a wrestler on screen before the run."""
    out = []
    for start in starts:
        out.append("SCENE %d" % start)
        pos, on = start, set()
        while True:
            i, shot, ended, places = pos, None, False, []
            on_before = set(on)
            while True:
                w = ws[i]
                op, lo, wt, prm = w >> 28, (w >> 24) & 0xF, (w >> 16) & 0xFF, w & 0xFFFF
                if op == 0 or op >= 0xB:
                    ended = True
                    break
                waits = wt != 0
                if op == 1:
                    on.clear()
                elif op == 2 and not flags[i] & 1:
                    places.append((i, lo, prm >> 8))
                    on.add(lo)
                    if flags[i] & 2:
                        nx = ws[i + 1]
                        if nx >> 24 == w >> 24 and nx & 0xFF == prm & 0xFF:
                            i += 1
                            waits = (nx >> 16) & 0xFF != 0
                elif op in (4, 0xA):
                    waits = True
                elif op == 5 and lo in (0, 1, 2, 7, 8):
                    waits = False
                elif op == 6:
                    shot = i
                elif op == 7:
                    waits = False
                    if wt and lo & 8:
                        hit = prm == 0                       # (the test's answer: 0 here, as the host test's memory)
                        if (not hit) if lo & 1 else hit:
                            i += wt
                    elif wt:
                        places.append(("NOTE condition at %d (skip %d) assumed not taken" % (i, wt),))
                elif op in (8, 9):
                    waits = False
                if waits:
                    break
                i += 1
            directed = {}
            for p in places:
                if len(p) != 3:
                    continue
                k, a, m = p
                if directed_walk(ws, k, flags):
                    if a in on_before:
                        directed[m] = "LIVE"
                        directed.pop(m + 1, None)
                    continue
                if flags[k]:
                    continue
                d_pos, d_face = chain(ws, k, start, flags)
                if d_pos == "live":
                    if a in on_before:
                        directed[m] = "LIVE"
                elif d_pos is not None or d_face is not None:
                    sx, sy, sz, sf = mark_tuple(m)
                    x, y, z = d_pos if d_pos is not None else (sx, sy, sz)
                    directed[m] = (x, y, z, facing(d_face) if d_face is not None else sf)
            for p in places:
                if len(p) == 1:
                    out.append(p[0])
                    continue
                k, a, m = p
                d = directed.get(m, mark_tuple(m))
                out.append("PLACE %d actor %d mark %d -> %s" % (k, a, m, "LIVE" if d == "LIVE" else "%d %d %d %d" % d))
            if ended:
                out.append("END %d" % i)
                break
            pos = i + 1
            if shot is not None:
                b = block(ws, shot + 1)
                if b and b[0] == 2:
                    e, l = b[1][:3], b[1][3:6]
                    e, l = (-e[0], e[1], e[2]), (-l[0], l[1], l[2])   # the camera's x mirrors the marks' (nmu_directing.c take_shot)
                    d = [l[k] - e[k] for k in range(3)]
                    n = math.sqrt(sum(c * c for c in d))
                    out.append("SHOT %d custom eye %d %d %d dir %s" % (pos, e[0], e[1], e[2],
                                                                       " ".join("%.4f" % (c / n) for c in d)))
                elif b and (b[0] == 7 or (b[0] == 8 and ((0 <= b[1][0] <= 3 and b[1][0] in on) or
                                                          FIRST_EXTRA <= b[1][0] < N_ACTORS))):   # (M4.5: an extra one)
                    out.append("SHOT %d custom *" % pos)
                else:
                    out.append("SHOT %d fallback %d mask %d" % (pos, ws[shot] & 0xFFFF, (ws[shot] >> 24) & 0xF))
    return out


EVENTS = ("SCENE", "PLACE", "SHOT", "END", "NOTE", "LEAK", "BAD")


def same_trace(got, want):
    """The events, line by line; the custom shot's direction within 0.002 (the add-on's own square root, as in story.c);
    a LIVE placement and a moving shot's first frame: any values (the frame checks look at them)."""
    got = [g for g in got if g.startswith(EVENTS)]
    if len(got) != len(want):
        return "the C code gives %d events, the model %d" % (len(got), len(want))
    for k, (g, w) in enumerate(zip(got, want)):
        if g == w:
            continue
        if w.endswith(" -> LIVE") and g.startswith(w[:-4]):
            continue
        if w.endswith(" custom *") and g.startswith(w[:-1]):
            continue
        gp, wp = g.split(), w.split()
        if len(gp) == len(wp) and "dir" in gp and gp[:gp.index("dir")] == wp[:wp.index("dir")]:
            if all(abs(float(a) - float(b)) <= 0.002 for a, b in zip(gp[gp.index("dir") + 1:], wp[wp.index("dir") + 1:])):
                continue
        return "event %d: C %r, model %r" % (k + 1, g, w)
    return None


def angle_units(dx, dz):
    return int(round(math.atan2(dx, dz) * 4096 / (2 * math.pi))) & 4095


def apart(a, b):
    d = (a - b) & 4095
    return min(d, 4096 - d)


def moving(F, fr, a):
    """(M4.5 R4) wrestler a stepped since the frame before"""
    p, q = F.get(fr - 1, {}).get(a), F[fr].get(a)
    return bool(p and q) and math.hypot(q[0] - p[0], q[2] - p[2]) > 0.5

def side_by_side(A, B):
    """(M4.5 R4) two wrestlers in a row: both facing one way (within 30 degrees), the line between them across that way
    (within 30 degrees of square to it). Frame tuples: x, y, z, facing, ..."""
    if apart(A[3], B[3]) > 0x155:
        return False
    across = apart(angle_units(B[0] - A[0], B[2] - A[2]), A[3])
    return abs(across - 1024) <= 0x155


def project(eye, look, p):
    """(x, y, depth) of point p in the picture of a camera at eye looking at look (mark space; screen right of a forward
    (fx, fz) is (fz, -fx)); x and y -1..1 across the picture"""
    f = [look[k] - eye[k] for k in range(3)]
    n = math.sqrt(sum(c * c for c in f))
    f = [c / n for c in f]
    r = [f[2], 0.0, -f[0]]
    rn = math.hypot(r[0], r[2])
    r = [r[0] / rn, 0.0, r[2] / rn]
    u = [f[1] * r[2] - f[2] * r[1], f[2] * r[0] - f[0] * r[2], f[0] * r[1] - f[1] * r[0]]
    if u[1] < 0:
        u = [-c for c in u]
    d = [p[k] - eye[k] for k in range(3)]
    z = sum(d[k] * f[k] for k in range(3))
    if z < 1:
        return None
    return sum(d[k] * r[k] for k in range(3)) / z / TH, sum(d[k] * u[k] for k in range(3)) / z / TV, z


def camera_cut_places(ws, flags, trace):
    """For each wrestler, the frames whose run of commands puts him on a mark with a standing actor command at a camera
    cut: the same run has a camera command, or one ran at most 2 frames before (the camera first, then the place: R39).
    A new place at a camera cut, not a jump on screen."""
    out, cams, runs = [set() for _ in range(N_ACTORS)], [], []
    for g in trace:
        if not g.startswith("RUN "):
            continue
        f, i = int(g.split()[1]), int(g.split()[2])
        cam, placed = False, set()
        while 0 <= i < len(ws):
            w = ws[i]
            op, lo, wt = w >> 28, (w >> 24) & 0xF, (w >> 16) & 0xFF
            if op == 0 or op >= 0xB:
                break
            waits = wt != 0
            if op == 6:
                cam = True
            elif op == 2 and not flags[i] & 1 and lo < 4:
                placed.add(lo)
            if op != 7:                                   # (M4.5) an EXTRA (comes, or moved): a new place too
                b = block(ws, i + 1)
                if b and b[0] == 15:
                    placed.add(b[1][0])
            elif op in (4, 0xA):
                waits = True
            elif op in (7, 8, 9) or (op == 5 and lo in (0, 1, 2, 7, 8)):
                waits = False
            if waits:
                break
            i += 1
        if cam:
            cams.append(f)
        runs.append((f, placed))
    for f, placed in runs:
        if any(0 <= f - c <= 2 for c in cams):
            for a in placed:
                out[a].add(f)
    return out


def frame_checks(ws, flags, trace):
    """Milestone 2's checks on the frames of the host test's trace (both orders). A list of failures, and notes."""
    fails, notes = [], []
    F, C, live_before, done, waits = {}, {}, {}, [], []
    cuts = {int(g.split()[1]) for g in trace if g.startswith("CUT ")}   # (a place cut: no jump to count, a stale camera)
    last_live = None
    for g in trace:
        p = g.split()
        if p[0] == "F":
            F.setdefault(int(p[1]), {})[int(p[2])] = (float(p[3]), float(p[4]), float(p[5]), int(p[6]), int(p[7]), int(p[8]))
        elif p[0] == "C":
            C[int(p[1])] = tuple(float(c) for c in p[2:8])
        elif p[0] == "LIVE":
            last_live = (int(p[1]), float(p[2]), float(p[3]), float(p[4]), int(p[5]))
        elif p[0] == "PLACE":
            k, a = int(p[1]), int(p[3])
            if last_live and last_live[0] == a:
                live_before[k] = (last_live, tuple(float(c) for c in p[7:10]) + (int(p[10]),))
            last_live = None
        elif p[0] == "DONE":
            done.append((int(p[1]), int(p[2]), float(p[3]), float(p[4]), float(p[5]), int(p[6])))
    frames = sorted(F)
    # a placement predicted LIVE keeps him where he was (and his facing, unless the step has its own FACE)
    for k, (lv, pl) in live_before.items():
        if not (directed_walk(ws, k, flags) or chain(ws, k, 0, flags)[0] == "live"):
            continue
        own = block(ws, k + 1)
        if any(abs(round(lv[1 + c]) - pl[c]) > 1 for c in range(3)) or (pl[3] != lv[4] and not (own and own[0] == 3)):
            fails.append("command %d: placed at %s, not where he was (%s)" % (k, pl, lv[1:]))
    # no jump, no step backwards, never too close (milestone 4: not for a wrestler while an ANIM / MOVE of the add-on
    # plays on him, nor the frame it gives him back, his body moved to where it lies: the body checks see to those; and
    # not between the two of a MOVE, who stand a lock-up apart)
    animated = anim_frames(trace)
    recut = camera_cut_places(ws, flags, trace)
    # a MOVE's two stand a lock-up apart from the step in before it (at most 120 frames before) to the end
    runs = [(int(g.split()[1]), int(g.split()[2])) for g in trace if g.startswith("RUN ")]
    pairs, last_anim = {}, None
    for j in range(len(ws)):
        b = block(ws, j)
        pr = None
        if b and b[0] == 13:
            pr = frozenset(b[1][:2])
        elif b and b[0] == 12 and b[1][1] != 0:           # (M4.5) a strike: an ANIM, then right after it (the next block)
            if last_anim and last_anim[0] == j - 6 and last_anim[1] != b[1][0]:   # one on another wrestler: his reaction
                pr = frozenset((last_anim[1], b[1][0]))
            last_anim = (j, b[1][0])
        if pr:                                            # (M4.5 R4: from the step's own frame; before, a pair whose two
            ran = [f for f, p in runs if p <= j - 1]      #  never started on one frame was let off from frame 0 on)
            at = ran[-1] + 1 if ran else 0
            pairs[pr] = min(pairs.get(pr, at - 120), at - 120)
    worst_gap, line_gap, pass_gap, back, back_at = 1e9, 1e9, 1e9, 0, None
    for a in range(N_ACTORS):
        prev = None
        for fr in frames:
            s = F[fr].get(a)
            if s is None or fr in cuts or fr - 1 in cuts or fr in animated[a] or fr in recut[a] or fr - 1 in recut[a]:
                # (the wrestlers' update after the cut: either order; a new place at a camera cut, R39)
                prev = None
                continue
            if prev is not None:
                dx, dz = s[0] - prev[0], s[2] - prev[2]
                d = math.hypot(dx, dz)
                if d > 13:
                    fails.append("frame %d: wrestler %d jumped %.0f units" % (fr, a, d))
                elif d > 0.5 and apart(angle_units(dx, dz), s[3]) > 0x2AA:
                    back += 1
                    back_at = back_at or (fr, a)
            prev = s
    if back:
        fails.append("%d frame(s) with a step more than 60 degrees off the way the wrestler faces (first: frame %d, "
                     "wrestler %d)" % ((back,) + back_at))
    for fr in frames:
        ks = sorted(F[fr])
        for i in range(len(ks)):
            for j in range(i + 1, len(ks)):
                pr = frozenset((ks[i], ks[j]))
                if (pr in pairs and fr >= pairs[pr]) or fr in animated[ks[i]] or fr in animated[ks[j]]:
                    continue
                A, B = F[fr][ks[i]], F[fr][ks[j]]
                d = math.hypot(A[0] - B[0], A[2] - B[2])
                if side_by_side(A, B):                    # (M4.5 R4) a row, both facing one way: LINE_APART
                    line_gap = min(line_gap, d)
                elif moving(F, fr, ks[i]) or moving(F, fr, ks[j]):   # (M4.5 R4) one walking past: PASS_APART
                    pass_gap = min(pass_gap, d)
                else:
                    worst_gap = min(worst_gap, d)
    if worst_gap < MIN_APART:
        fails.append("two wrestlers %.0f units apart (at least %.0f)" % (worst_gap, MIN_APART))
    if pass_gap < PASS_APART:
        fails.append("a wrestler walking %.0f units past another (at least %.0f)" % (pass_gap, PASS_APART))
    if pass_gap < 1e9:
        notes.append("closest a walking wrestler passed another: %.0f units" % pass_gap)
    if line_gap < LINE_APART:
        fails.append("two wrestlers side by side %.0f units apart (at least %.0f)" % (line_gap, LINE_APART))
    if line_gap < 1e9:
        notes.append("closest two wrestlers side by side, facing one way: %.0f units" % line_gap)
    notes.append("closest two wrestlers ever got: %s (a MOVE's two, a strike's two, from 120 frames before it on, aside)"
                 % ("%.0f units" % worst_gap if worst_gap < 1e8 else "-"))
    # every directed walk / turn: its DONE, in the order they ran
    every = [k for k in range(len(ws)) if flags[k] & 2]       # (M5.1) the game's own door walks end too: DONE for them
    walks = [k for k in every if directed_walk(ws, k, flags)]
    if len(done) < len(every):
        fails.append("%d walk step(s), %d ended" % (len(every), len(done)))
    for k, d in zip(every, done):
        if not directed_walk(ws, k, flags):
            continue
        kind, vals = block(ws, k + 1)
        a, fr = (ws[k] >> 24) & 0xF, d[0]
        fv = vals[-1]
        if fv >= TOWARD:
            o = F.get(fr, {}).get(fv - TOWARD) or F.get(fr - 1, {}).get(fv - TOWARD)
            want = angle_units(o[0] - d[2], o[2] - d[4]) if o else None
        else:
            want = None if fv == -1 else facing(fv)
        if want is not None and apart(want, d[5]) > 2:
            fails.append("command %d (%s): ends facing %d, not %d" % (k, NAMES[kind], d[5], want))
        if kind == 4:
            pts = [vals[3 * c:3 * c + 3] for c in range((len(vals) - 1) // 3)]
            if math.hypot(d[2] - pts[-1][0], d[4] - pts[-1][2]) > 1.5:
                fails.append("command %d (WALK): ends at (%.1f, %.1f), not on its last point %s" % (k, d[2], d[4], pts[-1]))
            span = [s for f2 in frames if f2 <= fr for s in [F[f2].get(a)] if s]
            for c, q in enumerate(pts[:-1]):
                near = min(math.hypot(s[0] - q[0], s[2] - q[2]) for s in span) if span else 1e9
                if near > 12 * 6 + 4:
                    fails.append("command %d (WALK): passes point %d at %.0f units" % (k, c + 1, near))
            notes.append("command %d WALK: done at frame %d, (%.1f, %.1f) facing %d" % (k, fr, d[2], d[4], d[5]))
        else:
            notes.append("command %d TURN: done at frame %d, facing %d" % (k, fr, d[5]))
    # the camera, each frame the add-on wrote it
    worst_head, near_cam, jumps = -9.0, 1e9, 0
    prev = None
    for fr in sorted(C):
        if fr in cuts:
            prev = None
            continue
        e, dvec = C[fr][:3], C[fr][3:]
        look = tuple(e[c] + dvec[c] * 500 for c in range(3))
        if prev is not None and prev[0] == fr - 1 and math.dist(prev[1], e) > 40:
            jumps += 1
        prev = (fr, e)
        for a, s in F.get(fr, {}).items():
            if fr in animated[a]:          # (milestone 4: under an animation his place says nothing of where his head is)
                continue
            near_cam = min(near_cam, math.hypot(e[0] - s[0], e[2] - s[2]))
            face = project(e, look, (s[0], s[1] + 160, s[2]))
            head = project(e, look, (s[0], s[1] + 178, s[2]))
            was = F.get(fr - 1, {}).get(a)
            moved = was is not None and math.hypot(s[0] - was[0], s[2] - was[2]) > 0.5
            if moved and (not face or abs(face[0]) > 0.8 or abs(face[1]) > 1):
                fails.append("frame %d: wrestler %d walks out of the custom shot" % (fr, a))
                break
            if face and head and abs(face[0]) <= 1 and abs(face[1]) <= 1:
                worst_head = max(worst_head, head[1])
                if head[1] > HEAD_MAX:
                    fails.append("frame %d: wrestler %d's head at %.2f, in the speech bubble's part of the picture" % (fr, a, head[1]))
                    break
    if near_cam < CAM_NEAR:
        fails.append("a camera %.0f units from a wrestler (at least %.0f)" % (near_cam, CAM_NEAR))
    notes.append("highest head in a custom shot: %.2f of the picture's half height (at most %.2f); nearest camera to a "
                 "wrestler: %.0f units; camera frames written: %d" % (worst_head, HEAD_MAX, near_cam, len(C)))
    return fails[:12], notes


def music_checks(ws, trace, themes):
    """Milestone 3: the MUSIC blocks' calls (host_test MUS / SONG / RUN lines) against the rules, written apart from the C
    code. A list of failures, and notes."""
    runs = [(int(g.split()[1]), int(g.split()[2])) for g in trace if g.startswith("RUN ")]
    got = [tuple(g.split()[1:]) for g in trace if g.startswith("MUS ")]
    songs = [int(g.split()[2]) for g in trace if g.startswith("SONG ")]
    want, want_songs, song, own, fails = [], [], 0, False, []

    def to(v):
        nonlocal song
        if v != song:
            want_songs.append(v)
            song = v
    for j in range(1, len(ws)):
        b = block(ws, j)
        if not b or b[0] != 9 or ws[j - 1] >> 28 == 7:
            continue
        ran = [f for f, p in runs if p <= j - 1]
        if not ran:
            fails.append("command %d: MUSIC's step never ran" % j)
            continue
        fr = ran[-1] + 1                          # (the frame after the run that took its step)
        who, fade = b[1]
        if 0 <= who <= 3:
            sid, c = CAST[who] & 0xFFF, (CAST[who] >> 12) & 3
            if sid != 0x201:
                want.append((fr, "media", sid, 1, 2))
            if sid != 0x201 and sid in themes:
                to(0)
                want.append((fr + 1, "media", sid, 1, 1))
                to(-1)
                own = True
            else:
                want += [(fr, "media", 0, 0, 0), (fr, "song", sid, c)]
                to(0x20 + (sid & 0x1F))
                own = False
        elif who == -1:
            if fade > 0:
                want.append((fr, "play", 0, fade, 0))
                to(-1)
            else:
                to(0)
            want.append((fr, "media", fade, 0, 0))
            own = False
    if own:
        want.append((None, "media", 30, 0, 0))     # (the scene's fade out: a theme this add-on started)
    if len(got) != len(want):
        fails.append("%d MUSIC call(s), %d expected: %s" % (len(got), len(want), " | ".join(" ".join(g) for g in got)))
    for g, w in zip(got, want):
        if tuple(int(x) for x in g[2:]) != tuple(w[2:]) or g[1] != w[1] or (w[0] is not None and int(g[0]) != w[0]):
            fails.append("frame %s: %s, expected frame %s: %s" % (g[0], " ".join(g[1:]), w[0], " ".join(map(str, w[1:]))))
            break
    if songs != want_songs:
        fails.append("scene_song %s, expected %s" % (songs, want_songs))
    notes = ["MUSIC calls: " + "; ".join("frame %s %s" % (g[0], " ".join(g[1:])) for g in got)] if got else []
    return fails, notes


def sound_checks(ws, trace):
    """Milestone 3.1: the CROWD and MIX blocks' calls (host_test SND lines) against the rules, written apart from the C
    code: frame by frame, pending reactions first, then the levels on new handles, then the blocks seen this frame (their
    step ran the frame before). A list of failures, and notes."""
    runs = [(int(g.split()[1]), int(g.split()[2])) for g in trace if g.startswith("RUN ")]
    snd = [g.split()[1:] for g in trace if g.startswith("SND ")]
    got = [(int(x[0]), x[1], int(x[2]), int(x[3])) for x in snd if x[1] in ("cue", "vol")]
    musics = [(int(x[0]), int(x[2])) for x in snd if x[1] == "music"]
    loop = [int(x[2]) for x in snd if x[1] == "loop"]
    fails = []
    if len(loop) != 1 or not runs:
        return ["one scene expected (%d loops, %d runs)" % (len(loop), len(runs))], []
    seen = {}
    for j in range(1, len(ws)):
        b = block(ws, j)
        if not b or b[0] not in (9, 10, 11) or ws[j - 1] >> 28 == 7:
            continue
        ran = [f for f, p in runs if p <= j - 1]
        if ran:
            seen.setdefault(ran[-1] + 1, []).append(b)
    vol = {loop[0]: 128}
    for f, h in musics:
        vol.setdefault(h, 128)
    want, pend = [], [[0, 0, 0] for _ in range(4)]
    mus = {"want": -1, "h": 0, "orig": -1}
    amb = {"want": -1, "h": 0, "game": -1}

    def setv(f, h, v):
        want.append((f, "vol", h, v))
        vol[h] = v

    def cue(f, c, lv):
        want.append((f, "cue", c, None))
        if c == 0:                          # (M4.5 R3) the arena's loop: the game's own; a level is MIX's loop level
            if lv > 0:
                amb.update(want=lv, h=0)
            keep(f)
        elif lv > 0:
            want.append((f, "vol", "cue", lv))

    def music_now(f):
        h = 0
        for mf, mh in musics:
            if mf < f:
                h = mh
        return h

    def keep(f):
        h = music_now(f)
        if mus["want"] > 0 and h and h != mus["h"]:
            mus["h"], mus["orig"] = h, vol[h]
            setv(f, h, mus["want"])
        if amb["want"] > 0 and (loop[0] != amb["h"] or amb["game"] != 128):
            amb["h"], amb["game"] = loop[0], 128
            setv(f, loop[0], amb["want"])

    for f in range(runs[-1][0] + 1):
        for p in pend:
            if p[2] > 0:
                p[2] -= 1
                if p[2] == 0:
                    cue(f, p[0], p[1])
        keep(f)
        for kind, v in seen.get(f, []):
            if kind == 10 and (v[0] == 0 or 69 <= v[0] <= 88) and 0 <= v[1] <= 128 and 0 <= v[2] <= 600:
                if v[2] == 0:
                    cue(f, v[0], v[1])
                else:
                    free = [p for p in pend if p[2] <= 0]
                    if free:
                        free[0][:] = [v[0], v[1], v[2]]
            elif kind == 11:
                h = music_now(f)
                if v[0] == 0:
                    if mus["h"] and mus["h"] == h:
                        setv(f, h, mus["orig"])
                    mus.update(want=-1, h=0, orig=-1)
                elif 0 < v[0] <= 256:
                    mus["want"] = v[0]
                    if mus["h"] and mus["h"] == h:
                        setv(f, h, v[0])
                    else:
                        mus["h"] = 0
                if v[1] == 0:
                    if amb["h"] == loop[0]:
                        setv(f, loop[0], 128)
                    amb.update(want=-1, h=0, game=-1)
                elif 0 < v[1] <= 128:
                    amb.update(want=v[1], h=0)
                keep(f)
            elif kind == 9 and v[0] == -1:
                mus.update(want=-1, h=0, orig=-1)
    if amb["want"] > 0 and amb["h"] == loop[0]:
        want.append((None, "vol", loop[0], 128))     # (the scene's end: the loop's own level again)
    if len(got) != len(want):
        fails.append("%d sound call(s), %d expected: %s | expected %s" % (len(got), len(want), got, want))
    last_cue = None
    for g, w in zip(got, want):
        h = last_cue if w[2] == "cue" else w[2]
        ok = g[1] == w[1] and (w[0] is None or g[0] == w[0]) and \
            (g[2] == w[2] if w[1] == "cue" else (g[2] == h and g[3] == w[3]))
        if g[1] == "cue":
            last_cue = g[3]
        if not ok:
            fails.append("frame %d: %s %d %d, expected %s" % (g[0], g[1], g[2], g[3], w))
            break
    for f, bs in seen.items():                       # (on its own: a song fading out is never given a level)
        for kind, v in bs:
            fading = music_now(f) if kind == 9 and v[0] == -1 and v[1] > 0 else 0
            if fading and any(g[1] == "vol" and g[2] == fading and g[0] >= f for g in got):
                fails.append("frame %d: a level set on song handle %d while it fades out" % (f, fading))
    notes = ["CROWD / MIX calls: " + "; ".join("frame %d %s %d %d" % g for g in got)] if got else []
    return fails, notes


def anim_frames(trace):
    """The frames each wrestler is under an animation of the add-on, the frame it gives him back included (OV lines)"""
    out, since = [set() for _ in range(N_ACTORS)], [None] * N_ACTORS
    last = max([int(g.split()[1]) for g in trace if g.startswith(("F ", "B "))] or [0])
    for g in trace:
        if g.startswith("OV "):
            f, a, on = (int(x) for x in g.split()[1:4])
            if on and since[a] is None:
                since[a] = f
            elif not on and since[a] is not None:
                out[a].update(range(since[a], f + 1))
                since[a] = None
    for a in range(N_ACTORS):
        if since[a] is not None:
            out[a].update(range(since[a], last + 1))
    return out


def m4_checks(ws, trace, flags=None):
    """Milestone 4, against the rules written apart from the C code: each ANIM / MOVE / BELT acts once, the frame after
    its step ran (plus an ANIM's delay); no body jumps (B lines: the made-up bones' middle, more than 13 units in a frame,
    a place cut aside); a MOVE's two bodies start a lock-up (73.5) apart; a held receiver lies still, away from where he
    started, until he is given another animation; a BELT's bits and its model call."""
    runs = [(int(g.split()[1]), int(g.split()[2])) for g in trace if g.startswith("RUN ")]
    ov = [tuple(int(x) for x in g.split()[1:]) for g in trace if g.startswith("OV ")]
    belts = [tuple(int(x) for x in g.split()[1:]) for g in trace if g.startswith("BELT ")]
    costs = [tuple(int(x) for x in g.split()[1:]) for g in trace if g.startswith("COST ")]
    cuts = {int(g.split()[1]) for g in trace if g.startswith("CUT ")}
    placed = {(int(g.split()[1]), int(g.split()[2])) for g in trace if g.startswith("F ")}
    recut = camera_cut_places(ws, flags, trace) if flags is not None else [set() for _ in range(N_ACTORS)]
    body = {}
    for g in trace:
        if g.startswith("B "):
            f, a = int(g.split()[1]), int(g.split()[2])
            body[(f, a)] = (float(g.split()[3]), float(g.split()[4]))
    fails, notes, want_on, want_off, want_belt = [], [], [], [], []
    for j in range(1, len(ws)):
        b = block(ws, j)
        if not b or b[0] not in (12, 13, 14) or ws[j - 1] >> 28 == 7:
            continue
        ran = [f for f, p in runs if p <= j - 1]
        if not ran:
            continue
        v, f = b[1], ran[-1] + 1
        if b[0] == 12:
            if v[1] == 0:
                want_off.append((None if v[3] == -1 else f + v[3], v[0], j, f))   # (R3: delay -1, once his animation plays out)
            else:                                         # (a chained one, delay -1: at or after its step's frame)
                val = v[1] if v[1] == -9 or SCENE_ANIMS[0] <= v[1] <= SCENE_ANIMS[1] else 10000 + v[1]   # (M4.5R1: 0.5.0's again)
                want_on.append((None if v[3] == -1 else f + v[3], v[0], val, v[2], j, f))
        elif b[0] == 13:
            want_on += [(f, v[0], 10000 + v[2], v[4], j, f), (f, v[1], 10000 + v[3], v[4], j, f)]
            pa, pb = body.get((f, v[0])), body.get((f, v[1]))
            if not pa or not pb:
                fails.append("MOVE at %d: no bodies at frame %d" % (j, f))
            else:
                d = math.hypot(pa[0] - pb[0], pa[1] - pb[1])
                notes.append("MOVE at %d (frame %d): the two bodies %.1f apart" % (j, f, d))
                if abs(d - PAIR_FRONT) > 3:
                    fails.append("MOVE at %d: the two bodies start %.1f apart, not %.1f" % (j, d, PAIR_FRONT))
            if v[4] == 1:                                 # a held receiver: still, away from his start
                after = [o[0] for o in ov if o[1] == v[1] and o[0] > f]
                end = (after[0] if after else max(fr for fr, a in body if a == v[1]) + 1) - 1
                p0, p1, p2 = body.get((f, v[1])), body.get((end - 20, v[1])), body.get((end, v[1]))
                if not (p0 and p1 and p2):
                    fails.append("MOVE at %d: the receiver's body not followed to frame %d" % (j, end))
                else:
                    moved, still = math.hypot(p2[0] - p0[0], p2[1] - p0[1]), math.hypot(p2[0] - p1[0], p2[1] - p1[1])
                    notes.append("held receiver: %.1f from where he started, %.2f moved in the last 20 frames" % (moved, still))
                    if moved < 40 or still > 0.5:
                        fails.append("MOVE at %d: the receiver isn't held where his move left him (%.1f, %.2f)" % (j, moved, still))
        else:                                             # (the model call only for a wrestler on screen)
            want_belt.append((f, v[0], v[1] if v[1] >= 0 else 9, j, (f - 1, v[0]) in placed or (f, v[0]) in placed))
    # (M4 revision 2) each animation the steps start, once, at its frame (a chained one: after its step); each give-back
    # either an ANIM 0 (or already given back then) or the end of one of end -1 to -9
    got_on = [o for o in ov if o[2] == 1]
    used = set()
    for wf, a, val, end, j, anchor in want_on:
        hit = [k for k, o in enumerate(got_on) if k not in used and o[1] == a and o[3] == val and o[4] == end
               and (o[0] == wf if wf is not None else o[0] >= anchor)]
        if not hit:
            fails.append("step %d: no animation change (wrestler %d, %d, end %d) %s" % (j, a, val, end,
                         "at frame %d" % wf if wf is not None else "after frame %d" % anchor))
        else:
            used.add(hit[0])
            if wf is None:
                notes.append("step %d: wrestler %d's chained animation %d started at frame %d (its step: frame %d)"
                             % (j, a, val, got_on[hit[0]][0], anchor))
    extra = [got_on[k] for k in range(len(got_on)) if k not in used]
    if extra:
        fails.append("animation changes no step asked for: %s" % extra)
    for f, a, j, anchor in want_off:
        if f is None:                                 # (R3) a chained ANIM 0: given back at or after its step's frame
            if not any(o[1] == a and o[2] == 0 and o[0] >= anchor for o in ov):
                fails.append("step %d: the chained ANIM %d 0 never gave him back (after frame %d)" % (j, a, anchor))
            continue
        before = [o for o in ov if o[1] == a and o[0] <= f]
        if (f, a, 0, 0, 0) not in ov and before and before[-1][2] == 1:
            fails.append("step %d: ANIM %d 0 didn't give him back at frame %d" % (j, a, f))
    for o in ov:
        if o[2] == 0 and not any((f == o[0] if f is not None else o[0] >= anchor) and a == o[1]
                                 for f, a, j, anchor in want_off):
            last = [x for x in ov if x[1] == o[1] and x[0] < o[0] and x[2] == 1]
            if not last or last[-1][4] >= 0:
                fails.append("frame %d: wrestler %d given back with no ANIM 0 and no end -1 to -9" % (o[0], o[1]))
            else:
                notes.append("frame %d: wrestler %d given back by itself (%d played %d time(s)), %d frames after it started"
                             % (o[0], o[1], last[-1][3], -last[-1][4], o[0] - last[-1][0]))
    # no actor step runs for a wrestler while an animation of the add-on is on him (the frame he is given back aside:
    # that happens in the stage hook, before the commands)
    animated, offs = anim_frames(trace), {(o[0], o[1]) for o in ov if o[2] == 0}
    order_runs = sorted(runs)
    for k, (f, p) in enumerate(order_runs):
        nxt = order_runs[k + 1][1] if k + 1 < len(order_runs) and order_runs[k + 1][1] > p else len(ws)
        for i in range(p, nxt):
            w = ws[i]
            if w >> 28 == 0 or w >> 28 >= 0xB:
                break
            if w >> 28 == 2 and (w >> 24) & 0xF <= 3 and f in animated[(w >> 24) & 0xF] and (f, (w >> 24) & 0xF) not in offs:
                fails.append("command %d (frame %d): an actor step for wrestler %d while an animation of the add-on is on "
                             "him" % (i, f, (w >> 24) & 0xF))
    # the scene's fade-out: an animation still on keeps playing, a held one stays on its last frame
    zs = [tuple(int(x) for x in g.split()[1:]) for g in trace if g.startswith("Z ")]
    for a in range(4):
        last = [o for o in ov if o[1] == a]
        za = [z for z in zs if z[1] == a]
        if not za or not last or last[-1][2] != 1:
            continue
        val, end = last[-1][3], last[-1][4]
        bad = [z for z in za if z[2] != (val if val != -9 else z[2]) or (end > 0 and z[3] < z[4])]
        if bad:
            fails.append("fade-out: wrestler %d not held in his animation %d: %s" % (a, val, bad[:3]))
        else:
            notes.append("fade-out: wrestler %d stays in his animation %d%s for all %d frames"
                         % (a, val, " on its last frame" if end > 0 else "", len(za)))
    # the game's own entrance finds the wrestler's BELT in his cast belt byte; after the scene, the set-up's bytes
    for g in trace:
        if g.startswith("ENT "):
            f, a, byte = (int(x) for x in g.split()[1:])
            bs = [x for x in want_belt if x[1] == a and x[0] <= f]
            want = (bs[-1][2] + 1 if bs[-1][2] < 9 else 0) if bs else 0
            if byte != want:
                fails.append("frame %d: wrestler %d's entrance found cast belt byte %d, not %d" % (f, a, byte, want))
            elif bs:
                notes.append("frame %d: wrestler %d's own entrance carries belt %d (cast belt byte %d)" % (f, a, bs[-1][2], byte))
    ends = [int(g.split()[2]) for g in trace if g.startswith("CBEND ")]
    if any(ends):
        fails.append("cast belt bytes after the scene: %s, not the set-up's 0" % ends)
    if [w[:3] for w in want_belt if w[4]] != belts:
        fails.append("belt model calls %s, expected %s" % (belts, [w[:3] for w in want_belt if w[4]]))
    for f, a, bt, j, _ in want_belt:
        c = [x for x in costs if x[0] <= f and x[1] == a]    # (the word in force then: a BELT may repeat the bits)
        if (not c and bt != 9) or (c and (c[-1][2] >> 8) & 0x1F != (bt + 1 if bt < 9 else 0)):   # (M4.6: -1 on bits never set)
            fails.append("BELT at %d: scene_men_costumes[%d] at frame %d: %s" % (j, a, f, c))
    worst = (0.0, None)
    for a in range(N_ACTORS):
        frs = sorted(fr for fr, x in body if x == a)
        for f0, f1 in zip(frs, frs[1:]):
            if f1 != f0 + 1 or f1 in cuts or f0 in cuts or (f0, a) not in placed or f1 in recut[a] or f0 in recut[a]:
                # (drawn before his first placing: the host's; a new place at a camera cut, R39)
                continue
            d = math.hypot(body[(f1, a)][0] - body[(f0, a)][0], body[(f1, a)][1] - body[(f0, a)][1])
            if d > worst[0]:
                worst = (d, (f1, a))
            if d > 13:
                fails.append("frame %d: wrestler %d's body jumped %.0f units" % (f1, a, d))
    notes.append("largest body step in a frame: %.1f units%s" % (worst[0], " (frame %d, wrestler %d)" % worst[1] if worst[1] else ""))
    return fails[:8], notes


# (M4.5 revision 1) The checkpoints a test logs, in order (45ccs: cc, s), written apart from the C code
# (revision 2: step 1b, the slot's hand pictures, 36 / 37 and its pointers 38, between the stream and the slot; freed
#  with his model, 56 / 57, between 52 and 53)
CP_BUILD = [(20, 4), (21, 4), (36, 4), (37, 4), (38, 4), (22, 4), (23, 4), (24, 4), (25, 4), (26, 4), (27, 4), (28, 4),
            (29, 4), (30, 4), (31, 4)]
CP_FREED = [(52, 4), (56, 4), (57, 4), (53, 4)]
CP_WANT = {
    1: [(1, 0)],
    2: [(1, 0), (2, 0), (5, 1), (10, 4), (12, 4)],
    3: [(1, 0), (2, 0), (5, 2), (10, 4), (11, 4), (3, 0), (4, 4)] + CP_BUILD + [(32, 4)] + CP_FREED,
    4: [(1, 0), (2, 0), (10, 4), (11, 4), (3, 0), (4, 4)] + CP_BUILD + [(33, 4), (34, 4), (35, 4), (50, 4)] + CP_FREED,
}
CP_WANT[5] = CP_WANT[6] = CP_WANT[4]   # (6: one extra wrestler built once; EXTRA -1 and XWALK log nothing)
GAME_CALLS = ("XHANDS", "XBUILD", "XLOOKS", "XMOVES", "XSTEP")


def m45_checks(ws, trace, test):
    """Milestone 4.5 revision 1, test 1-5: the checkpoints in order, each once; the game's calls of a build one a frame
    (build_slot_model(slot, 0, 0), build_model_from_looks, load_actor_moveset, run_slot_load_step 0 and 1), none before
    the scene's own four are loaded (the host test's BAD lines), none at all in tests 1 and 2; test 3: never posed;
    tests 4 and 5: posed every frame from his first pose until hidden, two / five wrestlers on screen together; nothing
    of his left when the front end hands over; no BAD line."""
    fails, notes = [], []
    heaps = [tuple(int(x) for x in g.split()[1:]) for g in trace if g.startswith("XHEAP ")]
    got = [(c, s) for _, c, s in heaps]
    if got != CP_WANT[test]:
        fails.append("checkpoints %s, expected %s" % (got, CP_WANT[test]))
    calls = [(g.split()[0], int(g.split()[1])) for g in trace if g.startswith(GAME_CALLS)]
    want_calls = [] if test in (1, 2) else ["XHANDS", "XBUILD", "XLOOKS", "XMOVES", "XSTEP", "XSTEP"]
    if [c for c, _ in calls] != want_calls:
        fails.append("the game's build calls %s, expected %s" % ([c for c, _ in calls], want_calls))
    frames = [f for _, f in calls]
    if len(set(frames)) != len(frames) or frames != sorted(frames):
        fails.append("two build calls in one frame: %s" % calls)
    for g in trace:
        if g.startswith(("BAD", "XLEFT")):
            fails.append(g)
    ends = [tuple(int(x) for x in g.split()[1:]) for g in trace if g.startswith("XEND ")]
    if any(e != (0, 0) for e in ends):
        fails.append("after the scene: heap blocks out / slots 4-7 still loaded: %s" % ends)
    xf = sorted(int(g.split()[1]) for g in trace if g.startswith("XF "))
    at = {c: f for f, c, s in heaps}
    if test in (1, 2, 3) and xf:
        fails.append("wrestler 4 posed (%d frames), expected never" % len(xf))
    if test in (4, 5, 6) and 33 in at and 50 in at:
        gaps = [k for k in range(at[33], at[50]) if k not in xf]
        if gaps:
            fails.append("wrestler 4 not posed at frame(s) %s" % gaps[:5])
        notes.append("wrestler 4: EXTRA at frame %d, the four loaded at %d, first build call %d, shown at %d (%d frames "
                     "after the EXTRA), hidden at %d, freed at %d" % (at.get(10, -1), at.get(3, -1), frames[0] if frames
                     else -1, at[33], at[33] - at.get(10, 0), at[50], at.get(52, -1)))
    if test == 3 and 32 in at:
        notes.append("wrestler 4 (DIAG 2): EXTRA at frame %d, built at %d (never shown), freed at %d"
                     % (at.get(10, -1), at[32], at.get(52, -1)))
    per = {}
    for g in trace:
        if g.startswith("F "):
            per.setdefault(int(g.split()[1]), set()).add(int(g.split()[2]))
    most = max([len(x) for x in per.values()] or [0])
    if test in (4, 5, 6):
        need = 2 if test == 4 else 5
        if most < need:
            fails.append("at most %d wrestlers on screen together, not %d" % (most, need))
        notes.append("wrestlers on screen together: at most %d (%d frames with %d)" % (most, sum(1 for x in per.values() if len(x) >= need), need))
    return fails[:10], notes


def title_checks(ws, starts, trace):
    """Milestone 4.6, against the rules written apart from the C code: each entrance (ENTI: its command) of wrestler a
    shows, on every frame its caption is up (timer 8 or more, screen_fade under 0xDF), the title text of the last BELT
    with a title for a before it in its scene (-1: none), else the game's own caption (NICK) on every frame; nothing else
    ever (no empty line, no other text); no title on the line after the scene."""
    fails, notes = [], []
    ents, a = [], None                       # [(frame, command, wrestler, its CAP lines)] in order (a trace may hold
    for g in trace:                          #  several plays: each entrance's lines end at the next ENTI or TEND)
        if g.startswith("ENT "):
            a = int(g.split()[2])
        elif g.startswith("ENTI "):
            ents.append((int(g.split()[1]), int(g.split()[2]), a, []))
        elif g.startswith("TEND "):
            a = None
            ents.append(None)
        elif g.startswith("CAP ") and ents and ents[-1] is not None:
            ents[-1][3].append(tuple(int(x) for x in g.split()[1:]))
    for e in ents:
        if e is None:
            continue
        f, i, a, mine = e
        s0 = max([s for s in starts if s <= i] or [0])
        want = NICK
        for j in range(s0 + 1, i):
            b = block(ws, j)
            if b and b[0] == 14 and len(b[1]) == 3 and ws[j - 1] >> 28 != 7 and b[1][0] == a and -1 <= b[1][2] < N_TITLES:
                want = NICK if b[1][2] == -1 else TITLE_TEXTS[b[1][2]]
        shown = [c for c in mine if c[3] >= 8 and c[4] < 0xDF]
        bad = [c for c in mine if c[2] not in (want, NICK)] + [c for c in shown if c[2] != want]
        if not shown:
            fails.append("entrance at frame %d (wrestler %d): no caption frames" % (f, a))
        elif bad:
            fails.append("entrance at frame %d (wrestler %d): caption line(s) %s, expected %s" % (f, a, bad[:3], want))
        else:
            notes.append("entrance at frame %d, wrestler %d: %s on all %d caption frames (%d near the white-out end: the "
                         "game's own)" % (f, a, "title text 0x%X" % want if want != NICK else "the game's own caption, no "
                         "title line", len(shown), len([c for c in mine if c[4] >= 0xDF])))
    tend = [g for g in trace if g.startswith("TEND ")]
    if any(g.split()[1] != "-1" for g in tend):
        fails.append("title on the line after the scene: %s" % tend)
    return fails[:6], notes


def title_unit_checks(exe, roster, host, out, res, lines):
    """(M4.6) One scene on the host test's model: Steve Austin (Superstar 2: the game carries his belt 0 as 7) with belt 0
    and title 0; the same wrestler again with title -1 (none again); another with a belt and no title (the game's own
    caption); an out-of-range title 7 (ignored); then the scene played twice (nothing kept from the first time)"""
    def raw(n):
        return {"raw": ("7D%06d" if n < 0 else "7C%06d") % abs(n)}
    def blk(vals):
        return [{"raw": "5B000000"}, {"raw": "7E000E00"}] + [raw(x) for x in vals] + [{"raw": "5B020000"}]
    steps = [{"place": "stage"}, *blk([0, 0, 0]), {"who": "stv", "do": "entrance", "wait": True},
             {"place": "stage"}, *blk([1, 2]), {"who": "hhh", "do": "entrance", "wait": True},
             {"place": "stage"}, *blk([0, 0, -1]), {"who": "stv", "do": "entrance", "wait": True},
             {"place": "stage"}, *blk([1, 2, 7]), {"who": "hhh", "do": "entrance", "wait": True},
             {"place": "ring"}, {"raw": "5B1E0000"}]
    st = {"title": "titles", "menu": "TITLES", "championship": "world",
          "cast": {"stv": ["steve_austin", "the_rock"], "hhh": ["triple_h", "x_pac"]}, "start": "n",
          "nodes": {"n": {"scene": steps, "match": {"type": "single", "slots": ["player", ["stv", "big_show"]]},
                          "requirement": "-"}}}
    pk = storylib.py_pack(st, "titles.json")
    ws, starts = words_of(pk), starts_of(pk)
    tr = run_host(host, ws, starts + starts, flags_for(ws), os.path.join(out, "titles.cmds"), 0, 30, (), "N 0 2\n")
    fails, notes = title_checks(ws, starts, tr)
    bads = [g for g in tr if g.startswith("BAD")]
    lines_got = [n.split(": ", 1)[1].split(" on all")[0] for n in notes]
    want = ["title text 0xF11B"] + ["the game's own caption, no title line"] * 3
    ok = not fails and not bads and lines_got == want * 2
    res(ok, "M4.6 unit scene (played twice): Steve Austin (his belt 0 carried as 7) with title 0 shows the World "
        "Heavyweight text 0xF11B; a belt without a title, title -1 and title 7 show the game's own caption; nothing lent at "
        "any frame's start or entrance set-up, nothing kept between the plays%s"
        % ("" if ok else ": " + "; ".join(fails + bads + [str(lines_got)])[:500]))
    lines.extend("      " + n for n in notes[:4])


def ending_errors(st):
    """(M4.6 R1) The camera ending standard (reference 4.2), on the JSON: the start node's scene ends on a camera step
    with a fixed CAM right after it, nothing after it changes the camera (no place, say, entrance, tron, commentary,
    narrate, camera step or camera block), and at least 60 frames of silent pause follow it before the scene ends."""
    node = st["nodes"][st.get("start", next(iter(st["nodes"])))]
    sc = node.get("scene", [])
    if isinstance(sc, dict):
        sc = ([{k: sc[k] for k in ("place", "cast", "camera") if k in sc}] if "place" in sc else []) + list(sc.get("steps", []))
    def raw(x): return x.get("raw", "") if isinstance(x, dict) else ""
    def cams(x):
        if not isinstance(x, dict) or "raw" in x:
            return raw(x).startswith("7E00") and int(raw(x)[4:6], 16) in (0x02, 0x06, 0x07, 0x08)
        if any(k in x for k in ("place", "narrate", "tron", "commentary", "if")):
            return True
        if "say" in x and x.get("camera", True) is not False:
            return True
        if "camera" in x and x["camera"] is not False:
            return True
        return x.get("do") in ("entrance", "tag entrance", "walk", "run") and "who" in x and "raw" not in x
    last = max([i for i, x in enumerate(sc) if cams(x) and "raw" not in x] or [-1])
    errs = []
    if last < 0 or "camera" not in sc[last] or "say" in sc[last] or "place" in sc[last]:
        return ["the scene's last camera change is %r, not a camera step" % (sc[last] if last >= 0 else None,)]
    if last + 7 > len(sc) or raw(sc[last + 1]) != "7E000200":
        return ["the last camera step has no fixed CAM right after it"]
    rest = sc[last + 7:]
    moves = [raw(x) for x in rest if cams(x)]
    if moves:
        errs.append("a camera move or a camera change after the closing CAM: %s" % moves)
    hold = sum(int(raw(x)[2:4], 16) for x in rest if raw(x).startswith("5B") and raw(x)[4:] == "0000")
    if hold < 60:
        errs.append("only %d frames of silent pause after the closing CAM (60 at least)" % hold)
    return errs


def demo_checks(path, test, exe, roster, host, out, res, lines):
    """One demo: both compilers, the blocks' rules, the host test both orders against the rules' model and the frame,
    music, sound, milestone 4 (and for a five-wrestler demo, milestone 4.5) checks"""
    tag = os.path.splitext(os.path.basename(path))[0]
    st = json.load(open(path, encoding="utf-8"))
    py, perr = storylib.py_compile(st, os.path.basename(path))
    cpp, cerr = storylib.cpp_compile(exe, roster, path, os.path.join(out, tag + ".pack"))
    res(py is not None, tag + ": storyc.py accepts it" + ("" if py is not None else ": " + str(perr)))
    res(cpp is not None, tag + ": the game's compiler (arcade_stories.cpp) accepts it" + ("" if cpp is not None else ": " + str(cerr)))
    res(py is not None and py == cpp, tag + ": both compilers make the same bytes (%s)" % (len(py) if py else "-"))
    if py is None:
        return
    pk = storylib.py_pack(st, os.path.basename(path))
    ws, starts = words_of(pk), starts_of(pk)
    nblocks, errs = structure(ws)
    res(not errs and nblocks > 0, tag + ": %d directing blocks, each well formed and right after its fallback step%s"
        % (nblocks, "" if not errs else ": " + "; ".join(errs)))
    sw = [i for i, w in enumerate(ws) if w >> 24 == 0x53]
    res(not sw, tag + ": no scene wait (effect 3 plays crowd cue 79 on every frame it waits): silent pauses and wrestler "
        "waits only%s" % ("" if not sw else ": at command(s) %s" % sw))
    aerrs = anim_rules(ws, starts)
    res(not aerrs, tag + ": no actor or place step names a wrestler while an ANIM / MOVE plays on him%s"
        % ("" if not aerrs else ": " + "; ".join(aerrs)))

    fl = flags_for(ws)
    want = model(ws, starts, fl)
    got = None
    for order in (0, 1):
        themes = (CAST[1] & 0xFFF,) if order == 0 else ()    # (a theme file for wrestler 1, then none)
        pair = "P %d\nH %d\nK 1\n" % (order, order)        # (the two-man files: one origin, then each his own)
        tr = run_host(host, ws, starts, fl, os.path.join(out, "%s%d.cmds" % (tag, order)), order, 400, themes, pair)   # (A after every move)
        when = "wrestlers updated %s the scene commands" % ("after", "before")[order]
        diff = same_trace(tr, want)
        res(diff is None, tag + " (%s): the add-on's code and the rules' model agree on every placement and shot%s"
            % (when, "" if diff is None else ": " + diff))
        leaks = [g for g in tr if g.startswith(("LEAK", "BAD"))]
        res(not leaks, tag + " (%s): every scene mark is the game's own again at each frame's start and after the scene%s"
            % (when, "" if not leaks else ": " + "; ".join(leaks[:3])))
        fails, notes = frame_checks(ws, fl, tr)
        res(not fails, tag + " (%s): walks and turns end where and as directed, no jump, no backward step, wrestlers at "
            "least %d units apart, camera moves without a jump, heads below the speech bubble%s"
            % (when, MIN_APART, "" if not fails else ": " + "; ".join(fails)))
        lines.extend("      " + n for n in notes)
        mfails, mnotes = music_checks(ws, tr, themes)
        res(not mfails, tag + " (%s, %s): every MUSIC acts once, in order, the frame after its step, with the rules' calls%s"
            % (when, "a theme file for wrestler 1" if themes else "no theme files", "" if not mfails else ": " + "; ".join(mfails)))
        lines.extend("      " + n for n in mnotes)
        sfails, snotes = sound_checks(ws, tr)
        res(not sfails, tag + " (%s): every CROWD plays its cue once, its delay after its step, at its level; every MIX "
            "sets its levels once on each new handle, never on a song fading out; the loop's own level again at the end%s"
            % (when, "" if not sfails else ": " + "; ".join(sfails)))
        lines.extend("      " + n for n in snotes)
        tfails, tnotes = title_checks(ws, starts, tr)
        res(not tfails, tag + " (%s): every entrance's caption: the BELT title's text over his name while it is up, else "
            "the game's own caption; nothing lent at a frame's start; no title on the line after%s"
            % (when, "" if not tfails else ": " + "; ".join(tfails)))
        if order == 0:
            lines.extend("      " + n for n in tnotes)
        afails, anotes = m4_checks(ws, tr, fl)
        res(not afails, tag + " (%s; %s, a facing turning a pose's sides %s): every ANIM / MOVE / BELT acts once, the frame "
            "after its step; no body jumps; the MOVE's bodies start %.1f apart; the held receiver lies still where his move "
            "left him; the belt's bits and model%s" % (when, ("two-man files sharing one origin", "each two-man file at its own man")[order],
                                                       ("one way", "the other way")[order], PAIR_FRONT,
                                                       "" if not afails else ": " + "; ".join(afails)))
        lines.extend("      " + n for n in anotes)
        if test:
            xfails, xnotes = m45_checks(ws, tr, test)
            res(not xfails, tag + " (%s): test %d's checkpoints in order, each once; %s; nothing of the extra wrestler "
                "left when the front end hands over%s" % (when, test, {
                    1: "no extra wrestler, no build call", 2: "the EXTRA checked only, no build call",
                    3: "his build a game call a frame, only once the scene's four are loaded, never shown or posed",
                    4: "his build a game call a frame once the four are loaded, then posed every frame; two on screen",
                    5: "his build a game call a frame once the four are loaded, then posed every frame; five on screen",
                    6: "the dynamic demo: his build a game call a frame once the four are loaded, then posed every frame "
                       "while he walks, climbs and moves; five on screen"}[test],
                    "" if not xfails else ": " + "; ".join(xfails)))
            lines.extend("      " + n for n in xnotes)
        got = got or tr
    custom_p = sum(1 for g in got if g.startswith("PLACE") and not g.endswith(" -> %s" % fake_tail(g)))
    custom_s = sum(1 for g in got if " custom " in g)
    lines.append("      " + tag + " trace: %d placements directed, %d custom shots" % (custom_p, custom_s))
    lines += ["      | " + g for g in got if g.startswith(EVENTS + ("DONE", "LIVE"))]



def invalid_checks(exe, roster, host, out, res, lines):
    """(M4.5, revision 1) Blocks naming wrestlers that aren't there, out of range, or an extra one when there's no room:
    nothing happens (no build, no BAD line, nothing left); one scene played twice: built and given back each time"""
    def scene(steps):
        return {"title": "invalid", "menu": "INVALID", "championship": "world", "cast": {"stv": ["steve_austin", "triple_h"]},
                "start": "n", "nodes": {"n": {"scene": steps, "match": {"type": "single", "slots": ["player", ["stv", "big_show"]]},
                                              "requirement": "-"}}}
    def raw(n):
        return {"raw": ("7D%06d" if n < 0 else "7C%06d") % abs(n)}
    def blk(kind, vals, cnt=0):
        return [{"raw": "5B000000"}, {"raw": "7E00%02X%02X" % (kind, cnt)}] + [raw(x) for x in vals]
    pause = {"raw": "5B5A0000"}       # (R1: 3 s, past his build: the four loaded, then a game call a frame)
    bad_steps = [{"place": "ring"}, {"who": "stv", "do": "stand", "at": 3},
                 *blk(15, [8, 259, 0, 0, 90, 0, 0]), *blk(15, [3, 259, 0, 0, 90, 0, 0]), *blk(15, [4, 5000, 0, 0, 90, 0, 0]),
                 *blk(15, [4, 259, 4, 0, 90, 0, 0]), *blk(15, [4, -1, 0, 0, 90, 0, 0]), *blk(14, [4, 0]),
                 *blk(12, [9, 18, -1, 0]), *blk(12, [5, 18, -1, 0]), *blk(13, [4, 0, 4318, 4319, 1]), *blk(16, [4, 0, 50, 90, 50, 0], 1),
                 *blk(9, [6, 0]), pause, {"who": "stv", "do": "stand", "wait": 30}]
    good_steps = [{"place": "ring"}, {"who": "stv", "do": "stand", "at": 3},
                  *blk(15, [4, 259, 0, 120, 90, 0, 1000]), *blk(15, [4, 260, 0, 0, 90, 0, 0]), pause,
                  *blk(15, [4, 0, 0, 0, 90, 0, 0]), pause, *blk(15, [4, 259, 1, -120, 90, 0, 90]), pause,
                  {"who": "stv", "do": "stand", "wait": 30}]
    for name, steps, extra, want_builds in (("invalid", bad_steps, "", 0), ("respawn", good_steps, "", 2),
                                            ("no room", good_steps, "L 100\n", 0)):
        pk = storylib.py_pack(scene(steps), name + ".json")
        ws, starts = words_of(pk), starts_of(pk)
        tr = run_host(host, ws, starts + starts, flags_for(ws), os.path.join(out, name + ".cmds"), 0, 30, (), extra)
        builds = [g for g in tr if g.startswith("XBUILD")]
        frees = [g for g in tr if g.startswith("XFREE")]
        bads = [g for g in tr if g.startswith(("BAD", "XLEFT", "LEAK"))]
        ends = [g for g in tr if g.startswith("XEND")]
        refused = [g for g in tr if g.startswith("XHEAP") and g.split()[2] == "14"]
        ok = (len(builds) == 2 * want_builds and len(frees) == len(builds) and not bads and ends == ["XEND 0 0"] * 2
              and (bool(refused) == (name == "no room")))
        res(ok, "extra wrestlers, %s (the scene played twice): %d build(s), %d free(s)%s, nothing left after each%s"
            % ({"invalid": "blocks naming wrestlers 8, 3, 5, an unknown Superstar 5000, costume 4, -1 with none there, BELT 4, "
                           "ANIM 9 / 5, MOVE 4 with none there, XWALK 4, MUSIC 6", "respawn": "one comes, another Superstar "
                           "for the same wrestler 4 while he's there (ignored), he goes, he comes again in another costume",
                "no room": "the heap too small (1.6 KB free): refused"}[name], len(builds), len(frees),
               ", refused %d time(s)" % len(refused) if refused else "", "" if ok else ": " + "; ".join(bads + ends)[:400]))


# ---- (M5.1) the five backstage test stories: static region checks on their own numbers --------------------------------
M51_STORIES = sorted(glob.glob(os.path.join(DIR, "stories", "nmu_m51_t*.json")))
GEO_FILE = os.path.join(DIR, "data", "backstage_geometry.json")


def seg_dist(px, pz, ax, az, bx, bz):
    vx, vz = bx - ax, bz - az
    L2 = vx * vx + vz * vz
    t = 0.0 if L2 == 0 else max(0.0, min(1.0, ((px - ax) * vx + (pz - az) * vz) / L2))
    return math.hypot(px - (ax + t * vx), pz - (az + t * vz))


def decode_blocks(sc):
    """(kind code, [values]) for every directing block among a scene's steps, with the step index"""
    out, i = [], 0
    def val(x):
        r = x.get("raw", "") if isinstance(x, dict) else ""
        return (int(r[4:], 10) * (1 if r[:2] == "7C" else -1)) if r[:2] in ("7C", "7D") else None
    while i < len(sc):
        r = sc[i].get("raw", "") if isinstance(sc[i], dict) else ""
        if r.startswith("7E00") and r != "7E001100":
            code = int(r[4:6], 16)
            n = {1: 4, 2: 6, 3: 1, 5: 1, 6: 7, 7: 8, 8: 6, 9: 2, 10: 3, 11: 2, 12: 4, 13: 5}.get(code)
            if code == 4:
                n = 3 * int(r[6:8], 16) + 1
            if n:
                out.append((i, code, [val(x) for x in sc[i + 1:i + 1 + n]]))
                i += n
        i += 1
    return out


def backstage_checks(path, geo, res, lines):
    """The camera eyes, directed walks and placements of a backstage story against the sets' own marks and camera eyes
    (data/backstage_geometry.json). Hard: every fixed camera eye is a native eye, near one, or on a line from a native eye to
    a native mark (the game's own sight lines) and at a native eye height. Soft (listed, never failed): a walk point or a
    placement with no native mark line within reach is data the game has not shown: it goes in the report as UNVERIFIED."""
    tag = os.path.splitext(os.path.basename(path))[0]
    st = json.load(open(path, encoding="utf-8"))
    sc = st["nodes"][st["start"]]["scene"]
    first = next(x for x in sc if isinstance(x, dict) and "place" in x)["place"]
    pl = next((p for p in geo["places"].values() if first in p["aliases"]), None)
    if pl is None:
        res(False, tag + ": the first place %r is not one of the five backstage sets" % first)
        return
    marks = {m: geo["marks"][str(m)] for m in pl["marks"]}
    eyes = []
    for s_ in pl["shots"].values():
        eyes.append((tuple(s_["start"]), tuple(s_["end"]) if s_["motion"] == "glide" else None))
    ys = [e[0][1] for e in eyes] + [e[1][1] for e in eyes if e[1]]
    ylo, yhi = min(ys) - 30, max(ys) + 30
    bad, notes = [], []
    cams = []
    for k, code, v in decode_blocks(sc):
        if code == 2:
            cams.append(("CAM", v[0:3]))
        elif code == 6:
            cams.append(("GLIDE end", v[0:3]))
    for what, (ex, ey, ez) in cams:
        kind = None
        for a, b in eyes:
            if math.hypot(ex - a[0], ez - a[2]) <= 2 or (b and math.hypot(ex - b[0], ez - b[2]) <= 2):
                kind = "native eye"
            elif kind is None and (math.hypot(ex - a[0], ez - a[2]) <= 45 or (b and (math.hypot(ex - b[0], ez - b[2]) <= 45
                                   or seg_dist(ex, ez, a[0], a[2], b[0], b[2]) <= 30))):
                kind = "near a native eye"
        if kind is None:
            for a, b in eyes:
                for e in (a, b):
                    if e and any(seg_dist(ex, ez, e[0], e[2], m[0], m[2]) <= 30 for m in marks.values()):
                        kind = "on a sight line, native eye to a native mark"
                        break
                if kind:
                    break
        if kind is None or not ylo <= ey <= yhi:
            bad.append("%s eye (%d, %d, %d): %s" % (what, ex, ey, ez, "no native eye or sight line within reach" if kind is None
                                                    else "height %d outside the set's native eye heights %d-%d" % (ey, ylo, yhi)))
        else:
            notes.append("%s eye (%d, %d, %d): %s" % (what, ex, ey, ez, kind))
    lines_ = [(a, b) for a in marks.values() for b in marks.values() if a is not b]
    doors = [(marks[a], marks[b]) for a, b in ((55, 56), (57, 58), (70, 71), (72, 73), (74, 75)) if a in marks and b in marks]
    for k, code, v in decode_blocks(sc):
        pts = []
        if code == 4:
            pts = [(v[3 * c], v[3 * c + 2]) for c in range((len(v) - 1) // 3)]
            what = "WALK point"
        elif code == 1:
            pts, what = [(v[0], v[2])], "placement"
        for (x, z) in pts:
            near_mark = min(math.hypot(x - m[0], z - m[2]) for m in marks.values())
            if near_mark <= 40:
                continue                              # at a native mark (or a short step from one): the game's own floor
            if any(seg_dist(x, z, a[0], a[2], b[0], b[2]) <= 25 for a, b in doors):
                notes.append("%s (%d, %d): on the game's own door line (native marks), %d from the nearest mark" % (what, x, z, near_mark))
            elif any(seg_dist(x, z, a[0], a[2], b[0], b[2]) <= 25 for a, b in lines_):
                notes.append("INFERRED %s (%d, %d): %d from the nearest native mark, on a straight line between two native marks"
                             % (what, x, z, near_mark))
            else:
                notes.append("UNVERIFIED %s (%d, %d): %d from the nearest native mark and not on any line between them: the game's "
                             "data does not show this floor" % (what, x, z, near_mark))
    res(not bad, tag + ": every fixed camera eye is a native camera eye of the set, near one, or on a sight line from one to a "
        "native mark, at a native eye height (STATIC)%s" % ("" if not bad else ": " + "; ".join(bad)))
    lines.extend("      " + n for n in sorted(set(notes)))


def run_host(exe, ws, starts, flags, path, order=0, delay=90, themes=(), extra=""):
    with open(path, "w") as f:
        for w, fl in zip(ws, flags):
            f.write("C %08X %d\n" % (w, fl))
        f.write("O %d\nD %d\n" % (order, delay))
        for a, w in enumerate(CAST):
            f.write("N %d %X\n" % (a, w))
        for t in themes:
            f.write("T %X\n" % t)
        f.write(extra)
        for m, (mx, my, mz, mf) in sorted(REAL_MARKS.items()):    # (M5.1) a backstage demo: the sets' real marks
            f.write("M %d %d %d %d %d\n" % (m, mx, my, mz, mf))
        for s in starts:
            f.write("S %d\n" % s)
    r = subprocess.run([exe, path], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("host_test failed: " + r.stderr)
    out = []
    for g in r.stdout.splitlines():
        out.append(g)
        if g.startswith("XF "):                           # (M4.5) an extra wrestler as posed: a frame line like the others'
            p = g.split()
            out.append("F %s %s %s %s %s %s %s 1" % tuple(p[1:8]))
    return out


def flags_for(ws):
    fl = []
    for w in ws:
        an = w & 0xFF
        fl.append((1 if an in ENTRANCE else 2 if an in WALK else 0) if w >> 28 == 2 else 0)
    return fl


def compiled_places():
    """The hook places 0.87.0's converted functions call (lifted_changed.inc lift_hook_places; the mod copies' left out)"""
    import re
    text = open(LIFT_PLACES, encoding="utf-8", errors="replace").read()
    return {(int(s, 16), int(v, 16), int(at)) for s, v, at, fn in
            re.findall(r"\{0x([0-9A-F]{8})u, 0x([0-9A-F]{8})u, ([01]), (\w+), \(size_t\)-1\}", text)
            if not fn.startswith("modrep_")}


def check_nrm(path):
    data = zipfile.ZipFile(path).read("mod_syms.bin")
    if data[:8] != b"N64RSYMS" or struct.unpack_from("<I", data, 8)[0] != 1:
        return ["not a version 1 mod symbol file"]
    (sections, deps, imports, dep_events, repl, exports, callbacks, events, hooks,
     strings) = struct.unpack_from("<10I", data, 12)
    at = 12 + 40 + strings
    for _ in range(sections):
        nf, nr = struct.unpack_from("<2I", data, at + 20)
        at += 28 + 8 * nf + 16 * nr
    at += 12 * deps + 12 * imports + 12 * dep_events + 16 * repl + 12 * exports + 8 * callbacks + 8 * events
    got = {struct.unpack_from("<4I", data, at + 16 * i)[1:4] for i in range(hooks)}
    at += 16 * hooks
    errs = []
    if at != len(data):
        errs.append("mod_syms.bin did not read as expected")
    if repl or exports or callbacks or events:
        errs.append("replacements %d, exports %d, callbacks %d, events %d: all must be 0" % (repl, exports, callbacks, events))
    names = {n for n in IMPORTS if n.encode() in data}
    if imports != len(IMPORTS) or names != IMPORTS:
        errs.append("imports %d (%s), expected exactly %s" % (imports, ", ".join(sorted(names)) or "-", ", ".join(sorted(IMPORTS))))
    if got != HOOKS:
        errs.append("hooks %s, expected %s" % (sorted(got), sorted(HOOKS)))
    places = compiled_places()
    for h in sorted(got):
        if h not in places:
            errs.append("hook %08X %s is not a place compiled into the converted game code: it would never run"
                        % (h[1], "return" if h[2] else "entry"))
    man = json.loads(zipfile.ZipFile(path).read("mod.json"))
    if man.get("id") != "nmu_directing" or man.get("game_id") != "wwfnomercy":
        errs.append("manifest id / game_id")
    return errs


def main(argv):
    out, report, nrm = os.path.join(DIR, "build", "check"), None, None
    i = 0
    while i < len(argv):
        k = argv[i]
        if k in ("--out", "--report", "--nrm"):
            v = argv[i + 1]
            out, report, nrm = (v, report, nrm) if k == "--out" else (out, v, nrm) if k == "--report" else (out, report, v)
            i += 2
        else:
            raise SystemExit("check.py: unknown argument %r" % k)
    os.makedirs(out, exist_ok=True)
    lines, bad = ["NMU Directing M4.6: static checks (no game run)", ""], 0

    def res(ok, text):
        nonlocal bad
        bad += 0 if ok else 1
        lines.append(("OK    " if ok else "FAIL  ") + text)

    exe, roster = storylib.prepare(os.path.join(out, "compilers"))
    host = os.path.join(out, "host_test")
    cc = os.environ.get("CC", "gcc")
    r = subprocess.run([cc, "-std=c99", "-O1", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
                        os.path.join(DIR, "test", "host_test.c"), "-o", host, "-lm"], capture_output=True, text=True)
    res(r.returncode == 0, "the add-on's C code builds for the host test" + ("" if r.returncode == 0 else ": " + r.stderr[-2000:]))
    if r.returncode:
        return finish(lines, bad, report)
    for path, test in [(DEMO, 0)] + STAGED + [(M46_DEMO, 0)]:
        demo_checks(path, test, exe, roster, host, out, res, lines)
    for path in (DEMO, STAGED[-1][0], M46_DEMO):            # (M4.6 R1) the camera ending standard (M4R2, DX: approved)
        e = ending_errors(json.load(open(path, encoding="utf-8")))
        res(not e, os.path.splitext(os.path.basename(path))[0] + ": the camera ending standard (one fixed CAM, nothing "
            "after it changes the camera, held 60 frames or more into the fade-out)" + ("" if not e else ": " + "; ".join(e)))
    geo = json.load(open(GEO_FILE, encoding="utf-8"))          # (M5.1) the five backstage test stories, the sets' real marks
    for path in M51_STORIES:
        REAL_MARKS.clear()
        REAL_MARKS.update({int(m): tuple(v) for m, v in geo["marks"].items()})
        demo_checks(path, 0, exe, roster, host, out, res, lines)
        e = ending_errors(json.load(open(path, encoding="utf-8")))
        res(not e, os.path.splitext(os.path.basename(path))[0] + ": the camera ending standard (one fixed CAM, nothing after "
            "it changes the camera, held 60 frames or more into the fade-out)" + ("" if not e else ": " + "; ".join(e)))
        backstage_checks(path, geo, res, lines)
        REAL_MARKS.clear()
    invalid_checks(exe, roster, host, out, res, lines)
    title_unit_checks(exe, roster, host, out, res, lines)

    cst = json.load(open(CROWD_TEST, encoding="utf-8"))
    cpy, cperr = storylib.py_compile(cst, os.path.basename(CROWD_TEST))
    ccpp, ccerr = storylib.cpp_compile(exe, roster, CROWD_TEST, os.path.join(out, "crowd.pack"))
    res(cpy is not None and cpy == ccpp, "crowd test: both compilers accept it and make the same bytes (%s)%s"
        % (len(cpy) if cpy else "-", "" if cpy is not None and cpy == ccpp else ": %s / %s" % (cperr, ccerr)))
    if cpy is not None:
        cpk = storylib.py_pack(cst, os.path.basename(CROWD_TEST))
        cws, cstarts = words_of(cpk), starts_of(cpk)
        cn, cerrs = structure(cws)
        ctr = run_host(host, cws, cstarts, flags_for(cws), os.path.join(out, "crowd.cmds"), 0, 60)
        csf, csn = sound_checks(cws, ctr)
        cues = [int(g.split()[3]) for g in ctr if g.startswith("SND ") and g.split()[2] == "cue"]
        ok = not cerrs and not csf and cues == list(range(69, 89))
        res(ok, "crowd test: %d blocks well formed; cues %s played once each, in order, 20 frames after each bubble%s"
            % (cn, "69-88" if cues == list(range(69, 89)) else cues, "" if ok else ": " + "; ".join(cerrs + csf)))

    others, changed, skipped = 0, [], 0
    paths = sorted(glob.glob(os.path.join(REPO, "nmu-lab", "phase2", "labs", "*", "*.json"))
                   + glob.glob(os.path.join(REPO, "mod", "stories", "*.json")))
    for p in paths:
        name = os.path.basename(p)
        if name.startswith("_") or name in ("manifest.json", "story.schema.json"):
            continue
        try:
            s = json.load(open(p, encoding="utf-8"))
            opk = storylib.py_pack(s, name)
        except (SystemExit, Exception):     # noqa: BLE001  (a story these headless compilers can't take: not counted)
            skipped += 1
            continue
        ows = words_of(opk)
        og = run_host(host, ows, starts_of(opk), flags_for(ows), os.path.join(out, "other.cmds"), 0, 1)
        others += 1
        if any(" custom " in g or g.startswith(("LEAK", "BAD", "C ", "MUS ", "SONG ", "OV ", "BELT ", "XBUILD", "XF ")) or
               (g.startswith("XHEAP ") and g.split()[2:] != ["1", "0"]) or      # (R1: "add-on active" once a session)
               (g.startswith("SND ") and g.split()[2] in ("cue", "vol", "music")) or
               (g.startswith("CAP ") and g.split()[3] != str(NICK)) for g in og) or \
                any(g.startswith("PLACE") and not g.endswith(" -> %s" % fake_tail(g)) for g in og):
            changed.append(name)
    res(not changed, "existing stories: the add-on changes nothing in %d of them (%d not compiled here)%s"
        % (others, skipped, "" if not changed else ": changed " + ", ".join(changed)))

    if nrm:
        errs = check_nrm(nrm)
        res(not errs, "%s: two hooks (ovl_b func_80106AB0 entry, func_8010DD38 entry), each a place compiled into "
            "0.87.0's converted code, nothing replaced, two imports (recomp_arcade_entrance_media, recomp_arcade_heap_note)%s"
            % (os.path.basename(nrm), "" if not errs else ": " + "; ".join(errs)))
    return finish(lines, bad, report)


def fake_tail(line):
    m = int(line.split(" mark ")[1].split()[0])
    return "%d %d %d %d" % mark_tuple(m)


def finish(lines, bad, report):
    lines += ["", "check.py: %s" % ("all checks passed" if not bad else "%d check(s) failed" % bad),
              "Static only: nothing here shows how a position, a facing or a shot looks in the game."]
    text = "\n".join(lines) + "\n"
    sys.stdout.write(text)
    if report:
        os.makedirs(os.path.dirname(os.path.abspath(report)), exist_ok=True)
        with open(report, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
