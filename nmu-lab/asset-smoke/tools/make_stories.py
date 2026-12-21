#!/usr/bin/env python3
"""NMU Asset Smoke Test (M5.2.3A): writes the three test stories (stories/nmu_m523a_s1_fixed_views.json, s2_sweeps, s3_scale).

They use ONLY what the Directing add-on 0.7.0 already does and what M5.1 approved in the game: the story's own `place`, the
stand-on-a-mark step, POS (a wrestler at an x, z and facing), the story's own `camera` step followed by a fixed CAM, GLIDE, and
pauses. No new Story Mode command, no sound, no animation. The helpers are tools/gen_m51.py's (imported, unchanged).

    python3 nmu-lab/asset-smoke/tools/make_stories.py [--report]

The coordinates are mark space (the frame of the marks and the camera eyes of data/backstage_geometry.json). The desk's origin is
at (150, 0, 60) (SMOKE_X/Y/Z in src/nmu_asset_smoke.c): its footprint x 18..282, z -12..132, top at y 96.
Nothing here is checked in the game.
"""
import os, sys, math

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(HERE)), "directing", "tools"))
import gen_m51 as g   # noqa: E402

g.OUT = os.path.join(ROOT, "stories")
os.makedirs(g.OUT, exist_ok=True)

DESK = (150, 60)                       # the desk origin, x z
NOTE = ("NMU Directing M5.2.3A asset smoke test (add-on 0.7.0 unchanged), non-canon, %s. Made by "
        "nmu-lab/asset-smoke/tools/make_stories.py: fixed cameras and glides around the Executive Desk Pilot placed at %d, 0, %d in the "
        "Locker Room. STATIC checks only: nothing here has been seen in the game.")
REQ = "Desk test finished. The match is a normal\nmatch; you can quit the game here."


def demo(name, menu, title, what):
    d = g.Demo(name, menu, title, {"hhh": "triple_h", "xpc": "x_pac"}, ["hhh", "xpc"], NOTE % (what, DESK[0], DESK[1]), REQ)
    d.add({"place": "locker room"})
    return d


def stand(d, role, mark, x, z, f):
    d.place(role, mark, x, z, f)


DESK_CORE = [(150, 96, 60), (150, 40, 60)]              # the middle of the desktop, and low in the middle (sweeps: the edges may leave the picture)
DESK_CORNERS = [(x, y, z) for x in (18, 282) for y in (0, 96) for z in (-12, 132)]


def inside(eye, look, pts, lim=0.93):
    """worst |u|, |v| of the points in the picture of a camera at eye looking at look (None: one is behind it)"""
    wu = wv = 0.0
    for p in pts:
        r = g.project(eye, look, p)
        if r is None:
            return None
        wu, wv = max(wu, abs(r[0])), max(wv, abs(r[1]))
    return wu, wv


def fit_look_y(eye, at_xz, pts, lim=0.93):
    """the look height that centres the points best vertically; every point inside the picture, or an error"""
    best = None
    for y in range(-40, 320, 2):
        r = inside(eye, (at_xz[0], y, at_xz[1]), pts)
        if r is None or r[0] > lim or r[1] > lim:
            continue
        if best is None or r[1] < best[1]:
            best = (y, r[1])
    if best is None:
        raise SystemExit("no look height frames %d points from eye %s at %s" % (len(pts), eye, at_xz))
    return best[0]


def hhh_pts(d, role="hhh"):
    x, z, f = d.actors[role]
    return [(x, 178, z), (x, 100, z)]                     # his head and his waist


def view(d, label, eye, at_xz, hold, pts, kind="wide", lim=0.93):
    """a fixed shot: the story's own camera step, then CAM looking at (at_xz, the height that frames `pts`); held `hold` frames"""
    ly = fit_look_y(eye, at_xz, pts, lim)
    look = (at_xz[0], ly, at_xz[1])
    d.add({"camera": kind, "on": ["hhh"]}, g.CAM(eye, look))
    d.log(label, eye, look, d.actors)
    REPORT_FIT.append("%s / %s: eye %s look %s, %d points inside the picture (worst |u|, |v| = %.2f, %.2f)" % (
        d.name, label, eye, look, len(pts), *inside(eye, look, pts)))
    d.add(g.pause(hold))


def sweep(d, label, eye0, at0, eye1, at1, frames, pts, hold_end=60):
    l0 = (at0[0], fit_look_y(eye0, at0, pts), at0[1])
    l1 = (at1[0], fit_look_y(eye1, at1, pts), at1[1])
    for k in range(1, 20):                                   # the frames between (the add-on's glide eases both ends)
        t = k / 20.0
        t = t * t * (3 - 2 * t)
        eye = [eye0[c] + (eye1[c] - eye0[c]) * t for c in range(3)]
        look = [l0[c] + (l1[c] - l0[c]) * t for c in range(3)]
        r = inside(eye, look, pts, 1.0)
        if r is None or r[0] > 1.0 or r[1] > 1.0:
            raise SystemExit("%s: the desk leaves the picture between the ends (frame %d/20)" % (label, k))
    d.add({"camera": "wide", "on": ["hhh"]}, g.CAM(eye0, l0), g.GLIDE(eye1, l1, frames))
    d.log(label + ", start", eye0, l0, d.actors)
    d.log(label + ", end", eye1, l1, d.actors)
    REPORT_FIT.append("%s / %s: eye %s -> %s, look %s -> %s over %d frames, the desk inside the picture at 21 samples" % (
        d.name, label, eye0, eye1, l0, l1, frames))
    d.add(g.pause(frames + hold_end))


REPORT_FIT = []
DK = (150, 60)                                                # the look point's x, z: the desk's middle


def s1():
    d = demo("nmu_m523a_s1_fixed_views", "NMU M523A S1 FIXED", "NMU Directing M5.2.3A S1: the desk from six fixed views",
             "S1 six fixed views")
    stand(d, "hhh", 7, 150, -45, 0)            # on the owner's side, facing the desk (+z): a scale reference 57 from its middle
    stand(d, "xpc", 6, 340, -90, 225)          # native mark 46's row, far from the desk
    H = hhh_pts(d)
    # The picture is 0.79 x the distance wide, the desk 264 wide: a full-width view needs 340+ from its near edge, so the pure
    # front/side views of the room (z at most 445, x -119..409: the native eyes' range) do not hold it whole: three-quarter views.
    view(d, "1 front-left three-quarter", (-119, 140, 445), DK, 300, DESK_CORNERS)
    view(d, "2 front-right three-quarter", (409, 140, 445), DK, 300, DESK_CORNERS)
    view(d, "3 front, high", (150, 268, 445), DK, 300, DESK_CORNERS, lim=0.97)
    view(d, "4 owner side, Triple H in front", (150, 150, -379), DK, 300, DESK_CORNERS + H)
    view(d, "5 rear-left three-quarter", (-119, 140, -379), DK, 300, DESK_CORNERS)
    view(d, "6 rear-right three-quarter", (409, 140, -379), DK, 300, DESK_CORNERS)
    return d


def s2():
    d = demo("nmu_m523a_s2_sweeps", "NMU M523A S2 SWEEPS", "NMU Directing M5.2.3A S2: the desk from three camera sweeps",
             "S2 three sweeps")
    stand(d, "hhh", 7, 150, -45, 0)
    stand(d, "xpc", 6, 340, -90, 225)
    sweep(d, "1 front, left three-quarter to right three-quarter", (-119, 140, 445), DK, (409, 140, 445), DK, 480, DESK_CORE)
    sweep(d, "2 front-right, rising", (409, 76, 445), DK, (409, 268, 445), DK, 360, DESK_CORE)
    sweep(d, "3 owner side, left to right", (-119, 140, -379), DK, (409, 140, -379), DK, 480, DESK_CORE)
    return d


def s3():
    d = demo("nmu_m523a_s3_scale", "NMU M523A S3 SCALE", "NMU Directing M5.2.3A S3: the desk with a wrestler on each side",
             "S3 scale")
    stand(d, "hhh", 7, 150, 190, 180)          # on the visitor side, 58 from the desk's edge, facing it (-z)
    stand(d, "xpc", 6, 150, -60, 0)            # on the owner side, 48 from the edge, facing it (+z)
    both = hhh_pts(d, "hhh") + hhh_pts(d, "xpc")
    view(d, "1 front-right three-quarter", (409, 140, 445), DK, 300, DESK_CORNERS + both, lim=0.97)
    view(d, "2 front-left three-quarter", (-119, 140, 445), DK, 300, DESK_CORNERS + both, lim=0.97)
    view(d, "3 from high above, front", (150, 268, 445), DK, 300, DESK_CORNERS + both, lim=0.97)
    view(d, "4 owner side", (150, 150, -379), DK, 300, DESK_CORNERS + both, lim=0.97)
    return d


def main(argv):
    for fn in (s1, s2, s3):
        d = fn()
        real = g.scan_order(d.steps)
        if real != d.order:
            raise SystemExit("%s: the compiler numbers the wrestlers %s, the script assumed %s" % (d.name, real, d.order))
        print("wrote", os.path.relpath(d.write()))
    if "--report" in argv:
        print("\n".join(REPORT_FIT))
        print("\n".join(g.REPORT))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
