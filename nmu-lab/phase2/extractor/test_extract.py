#!/usr/bin/env python3
"""test_extract.py: tests nmu_extract on a SYNTHETIC snapshot (no game data: every value is made up here).

    python test_extract.py <nmu_extract executable> [workdir]
    python test_extract.py --make-dump <file>          (only writes the synthetic snapshot; used by the Windows test)

The synthetic file has the layout the game writes (crash_report.cpp dump_memory): 8 MB of N64 RAM kept as 32-bit
words in the PC's byte order (byte at N64 address A at offset (A - 0x80000000) ^ 3, as qa/pages_dump.py reads it),
then 48 MB of the mods' memory (zeros here). Known values are planted at the real table addresses and the
extractor's CSV files must give every one of them back.
"""
import csv, os, struct, subprocess, sys

RAM = 0x800000
MOD = 0x3000000


class Ram:
    def __init__(self):
        self.b = bytearray(RAM)

    def u8(self, a, v):
        self.b[(a - 0x80000000) ^ 3] = v & 0xFF

    def u16(self, a, v):
        self.u8(a, v >> 8); self.u8(a + 1, v)

    def u32(self, a, v):
        self.u16(a, v >> 16); self.u16(a + 2, v)

    def f32(self, a, v):
        self.u32(a, struct.unpack(">I", struct.pack(">f", v))[0])


EXPECT = {}


def make(path):
    r = Ram()
    r.u32(0x800A872C, 0x2A)                              # front_end_sequence: a story scene
    # animations: value / flags per ID (made up, but in the ranges the engine uses)
    anim = {}
    for i in range(61):
        v = 100 + i if i % 3 else 0x2DD9 + i
        fl = 0
        if i == 0: fl = 0x0100
        if i == 26: fl = 0x0400
        if i in (10, 22): fl = 0x0800
        if i == 3: fl = 0x0002
        if i == 40: fl = 0x0100        # an unnamed ID with an entrance flag: the report must say so
        anim[i] = (v, fl)
    for i, v in zip((18, 19, 20, 21, 24), (227, 228, 229, 230, 235)):
        anim[i] = (v, 0)
    for i in (0, 25, 26):              # (the game's own table holds 0xFFFB, s16 -5, the stance, here)
        anim[i] = (0xFFFB, anim[i][1])
    for i, (v, fl) in anim.items():
        r.u16(0x8012588C + 4 * i, v); r.u16(0x8012588C + 4 * i + 2, fl)
    EXPECT["anim"] = anim
    for k, v in enumerate((0, 10, 20, 30)):
        r.u16(0x80125980 + 2 * k, v)
    # camera moves: the scene overlay's table at 0x80124148
    r.u32(0x80104470, 0x80124148)
    pool = 0x80300000
    entries = [(0x37, 67, 2), (0x37, 59, 6), (65, 0x37, 1), (0x37, 200, 5), (1, 2, 3)]   # (from, to, points)
    e = 0x80124148
    paths_expect = []
    for n, (fr, to, pts) in enumerate(entries):
        ptrs = pool; pool += 0x20
        r.u32(e, ptrs); r.u16(e + 4, fr); r.u16(e + 6, to)
        ends = []
        for k in range(6):
            pa = pool; pool += 4 * (pts + 1)
            r.u32(ptrs + 4 * k, pa)
            for q in range(pts):
                r.u16(pa + 4 * q, (n * 1000 + k * 100 + q) & 0xFFFF); r.u16(pa + 4 * q + 2, q * 10)
            r.u16(pa + 4 * pts, 0); r.u16(pa + 4 * pts + 2, 0x7FFF)
            ends.append(n * 1000 + k * 100 + pts - 1)
        paths_expect.append((fr, to, pts, ends))
        e += 8
    r.u32(e, 0)
    EXPECT["moves"] = paths_expect
    r.f32(0x80104540, 12.5)
    # marks
    marks = {}
    for m in range(99):
        x, y, z, f = (m * 10 - 500) & 0xFFFF, m, (-m * 3) & 0xFFFF, (m * 37) & 0xFFFF
        r.u16(0x801259AC + 8 * m, x); r.u16(0x801259AC + 8 * m + 2, y); r.u16(0x801259AC + 8 * m + 4, z); r.u16(0x801259AC + 8 * m + 6, f)
        marks[m] = (m * 10 - 500, m, -m * 3, (m * 37) & 0xFFFF)
    EXPECT["marks"] = marks
    for i in range(28):
        r.u8(0x80125870 + i, 20 + i if i < 6 else (0xFF if i > 25 else i - 6))
    EXPECT["stage"] = {i: (20 + i if i < 6 else (0xFF if i > 25 else i - 6)) for i in range(28)}
    vic = [(0x0002, 0x2040, 7), (0x0901, 0x2041, 8), (0x0701, 0x2042, 9), (0x0001, 0x204A, 10), (0x0101, 0x2043, 11), (0, 0, 0)]
    for i, (a, b, c) in enumerate(vic):
        r.u16(0x80125988 + 6 * i, a); r.u16(0x80125988 + 6 * i + 2, b); r.u16(0x80125988 + 6 * i + 4, c)
    EXPECT["victory"] = vic
    # scene actors: 4 records, own tables
    rec0 = 0x80310000
    r.u32(0x80106128, rec0)
    who = [0x0002, 0x0901, 0x0701, 0x0001]
    own = {}
    for a in range(4):
        rr = rec0 + 0x318 * a
        r.u16(rr + 0x264, who[a]); r.u16(rr + 0x266, who[a]); r.u16(rr + 0x26C, a)
        r.f32(rr + 0x254, 1.5 * a)
        for i in range(1, 0x124):
            r.u16(rr + 4 + 2 * i, (0x1000 * (a + 1) + i) & 0xFFFF)
            own[(a, i)] = (0x1000 * (a + 1) + i) & 0xFFFF
    EXPECT["own"] = own
    EXPECT["who"] = who
    with open(path, "wb") as f:
        f.write(r.b)
        f.write(bytes(MOD))


def fail(msg):
    print("test_extract: FAIL: " + msg)
    sys.exit(1)


def rows(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def main():
    if sys.argv[1] == "--make-dump":
        make(sys.argv[2])
        return 0
    exe = sys.argv[1]
    work = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.abspath(exe)), "extract_test")
    os.makedirs(work, exist_ok=True)
    dump = os.path.join(work, "synthetic.rdram.bin")
    make(dump)
    r = subprocess.run([exe, dump], capture_output=True, text=True)
    print(r.stdout)
    if r.returncode:
        fail("exit %d: %s" % (r.returncode, r.stderr))
    out = os.path.join(work, "synthetic_report")
    rep = open(os.path.join(out, "report.txt"), encoding="utf-8").read()
    for needle in ("a story scene sequence", "the scene overlay's table 0x80124148: GOOD", "61 of 61", "ACTIVE",
                   "IDs with ENTRANCE flags (0x700: they start an entrance wherever they are played): 0 26 40", "[40: A14-",
                   "Found: 3 of 44", "entry   3: 0x37 -> shot 200", "Warnings: 0"):
        if needle not in rep:
            fail("report.txt lacks %r" % needle)
    an = rows(os.path.join(out, "animations.csv"))
    for row in an:
        i = int(row["id"])
        v, fl = EXPECT["anim"][i]
        if int(row["value"]) != v or int(row["flags_hex"], 16) != fl:
            fail("animation %d: %s %s, expected %d 0x%04X" % (i, row["value"], row["flags_hex"], v, fl))
    if len(an) != 61:
        fail("animations.csv rows %d" % len(an))
    if "stance (animation -5" not in an[25]["kind"]:
        fail("animation 25 (0xFFFB) kind %r, expected a stance" % an[25]["kind"])
    mv = rows(os.path.join(out, "camera_moves.csv"))
    if len(mv) != len(EXPECT["moves"]):
        fail("camera moves %d, expected %d" % (len(mv), len(EXPECT["moves"])))
    for row, (fr, to, pts, ends) in zip(mv, EXPECT["moves"]):
        if (int(row["from_page"]), int(row["to_page"]), int(row["points_x"])) != (fr, to, pts):
            fail("camera move %s: %s" % (row["entry"], row))
        got = [int(row[k]) for k in ("end_x", "end_y", "end_z", "end_ax", "end_ay", "end_az")]
        if got != [struct.unpack(">h", struct.pack(">H", x & 0xFFFF))[0] for x in ends]:
            fail("camera move %s ends %s, expected %s" % (row["entry"], got, ends))
    want_motion = {2: "GLIDE (straight line)", 6: "GLIDE (spline)", 1: "CUT (select_menu_camera_move)",
                   5: "GLIDE (spline)", 3: "CUT (select_menu_camera_move)"}
    for row, (fr, to, pts, ends) in zip(mv, EXPECT["moves"]):
        if row["motion"] != want_motion[pts]:
            fail("motion of %d points: %s" % (pts, row["motion"]))
    pth = rows(os.path.join(out, "camera_paths.csv"))
    if len(pth) != sum(6 * p for _, _, p, _ in EXPECT["moves"]):
        fail("camera path points %d" % len(pth))
    mk = rows(os.path.join(out, "marks.csv"))
    for row in mk:
        m = int(row["mark"])
        if (int(row["x"]), int(row["y"]), int(row["z"]), int(row["facing"])) != EXPECT["marks"][m]:
            fail("mark %d: %s" % (m, row))
    if len(mk) != 99:
        fail("marks rows %d" % len(mk))
    for row in rows(os.path.join(out, "stage_lookup.csv")):
        if int(row["stage"]) != EXPECT["stage"][int(row["scene_index"])]:
            fail("stage lookup %s" % row)
    for row, (a, b, c) in zip(rows(os.path.join(out, "victory_scenes.csv")), EXPECT["victory"]):
        if (int(row["superstar_hex"], 16), int(row["scene_hex"], 16), int(row["song"])) != (a, b, c):
            fail("victory %s" % row)
    vic = rows(os.path.join(out, "victory_scenes.csv"))
    if vic[1]["superstar_name"] != "VINCE McMAHON":
        fail("victory names: %r" % vic[1]["superstar_name"])
    sa = rows(os.path.join(out, "scene_actors.csv"))
    for a, row in enumerate(sa):
        if int(row["loaded_hex"], 16) != EXPECT["who"][a]:
            fail("actor %d: %s" % (a, row))
    if sa[1]["loaded_name"] != "VINCE McMAHON" or sa[2]["loaded_name"] != "CHYNA" or sa[0]["loaded_name"] != "STEVE AUSTIN":
        fail("actor names %s" % [x["loaded_name"] for x in sa])
    ot = rows(os.path.join(out, "own_tables.csv"))
    if len(ot) != 4 * 0x123:
        fail("own table rows %d" % len(ot))
    for row in ot:
        if int(row["value"]) != EXPECT["own"][(int(row["actor"]), int(row["index"]))]:
            fail("own table %s" % row)
    aa = rows(os.path.join(out, "actor_animations.csv"))
    r14 = [x for x in aa if x["actor"] == "1" and x["scene_id"] == "14"][0]
    v14 = EXPECT["anim"][14][0]
    if v14 <= 0x123 and int(r14["own_table_value"], 16) != EXPECT["own"][(1, v14)]:
        fail("actor 1 laugh: %s" % r14)
    print("test_extract: OK (every planted value read back: 61 animations, %d camera moves, %d path points, 99 marks, "
          "28 stage bytes, 6 victory entries, 4 actors x 291 own-table entries)" % (len(mv), len(pth)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
