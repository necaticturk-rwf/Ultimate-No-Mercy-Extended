"""Self-test with a SYNTHETIC ROM made here (no game data): checks the file table, LZSS, mesh/texture decoding, the table
reader (ROM image and snapshot image), OBJ/MTL/PNG/manifest output and the previews. It proves the code paths work as
documented; it does NOT prove the real No Mercy ROM has the layout assumed -- that is checked on the player's computer
(the run's own sanity lines). Run:  python -I tests/test_synthetic.py"""
import json, os, struct, sys, tempfile, zlib
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
from nmu_bse import romfs, aki, scene_tables as st, extract

FT = (0x300000, 40, 0x310000)       # fake file table: (offset, entries, base)


def s8b(v): return v & 0xFF

def make_mesh(pts, uvs, rgb, tris, scale=1, off=(0, 0, 0), page=0x00, alt=False, d1flag=0, d3=0):
    nv, nt = len(pts), len(tris)
    d = bytearray([(0x80 if alt else 0) | (scale - 1), d1flag | nv, nt, d3, s8b(off[0]), s8b(off[1]), s8b(off[2]), page])
    for p, uv, c in zip(pts, uvs, rgb):
        d += bytes(s8b(x) for x in p)
        d += (struct.pack(">HH", uv[0], uv[1]) if alt else bytes(uv)) + (b"\0" if alt else bytes(c))
    for t in tris: d += bytes(t)
    if len(d) & 1: d += b"\0"
    return bytes(d)

def make_tex(w, h, idx, bits4=True, wrap=(0, 0)):
    d = bytearray([w - 1, h - 1, 0 if bits4 else 1, 0, wrap[0], wrap[1], 0, 0])
    if bits4:
        for i in range(0, w * h, 2): d.append(idx[i] << 4 | idx[i + 1])
    else: d += bytes(idx)
    return bytes(d)

def make_pal(cols): return b"".join(struct.pack(">H", c) for c in cols)

def lz_pack(data):
    """AKI LZSS: literals plus one back-reference when a 3+ byte run repeats (tests both item kinds)"""
    out = bytearray(struct.pack(">I", len(data))); ring = bytearray(0x1000); r = 0xFEE; i = 0
    items = []
    while i < len(data):
        if i >= 3 and data[i:i + 3] == data[i - 3:i]:      # repeat of the previous 3 bytes: copy from the ring at the matching place
            pos = (r - 3) & 0xFFF; items.append(("ref", pos, 3))
            for k in range(3): ring[r] = data[i + k]; r = (r + 1) & 0xFFF
            i += 3
        else:
            items.append(("lit", data[i])); ring[r] = data[i]; r = (r + 1) & 0xFFF; i += 1
    for j in range(0, len(items), 8):
        grp = items[j:j + 8]; flag = 0; body = bytearray()
        for k, it in enumerate(grp):
            if it[0] == "lit": flag |= 1 << k; body.append(it[1])
            else: body += bytes([it[1] & 0xFF, ((it[1] >> 4) & 0xF0) | (it[2] - 3)])
        out.append(flag); out += body
    return bytes(out)


def build_world():
    """-> (rom bytes, snapshot bytes, expected) with three rooms of different shapes"""
    rom = bytearray(0x400000)
    files = {}                     # id -> raw (unpacked) bytes
    pal16 = make_pal([0x0000] + [(i * 2 << 11) | (i << 6) | ((15 - i) << 1) | 1 for i in range(1, 16)])
    pal256 = make_pal([((i >> 3) << 11) | ((i & 7) << 7) | 1 for i in range(256)])
    tex_idx = [(x + y) % 16 for y in range(64) for x in range(64)]
    files[2], files[3] = pal16, make_tex(64, 64, tex_idx)                             # palette 2 / texture 3
    files[4], files[5] = pal256, make_tex(32, 32, [(x * 8 + y) % 256 for y in range(32) for x in range(32)], False, (2, 1))   # CI8 clamp/mirror
    floor = make_mesh([(-100, 0, -100), (100, 0, -100), (100, 0, 100), (-100, 0, 100)], [(0, 0), (63, 0), (63, 63), (0, 63)], [(73, 73, 73)] * 4, [(0, 1, 2), (0, 2, 3)], scale=2, off=(0, 0, 0))
    wall = make_mesh([(-10, 0, 0), (10, 0, 0), (10, 20, 0), (-10, 20, 0)], [(0, 63), (63, 63), (63, 0), (0, 0)], [(200, 190, 180)] * 4, [(0, 1, 2), (0, 2, 3)], scale=5, off=(0, 3, 40), page=0x11, d3=2)
    altm = make_mesh([(0, 0, 0), (10, 0, 0), (0, 10, 0)], [(0, 0), (31 * 1, 0), (0, 31)], [(0, 0, 0)] * 3, [(0, 1, 2)], alt=True)
    files.update({10: floor, 11: wall, 12: altm})
    for k in range(13, 20): files[k] = make_mesh([(0, 0, 0), (k, 0, 0), (0, k, 0)], [(0, 0), (k, 0), (0, k)], [(k, k, k)] * 3, [(0, 1, 2)])
    # file table: file i from t[i-1] to t[i], packed files have bit 0 set
    t = [0] * FT[1]; pos = 0; blobs = {}
    for i in range(1, FT[1]):
        d = files.get(i, b"")
        packed = i % 2 == 0 and len(d) > 8 and i in files
        blob = lz_pack(d) if packed else d
        if len(blob) & 1: blob += b"\0"
        t[i - 1] = pos | (1 if packed else 0); blobs[i] = blob; pos += len(blob)
    t[FT[1] - 1] = pos
    for i, blob in blobs.items(): rom[FT[2] + (t[i - 1] & ~1):FT[2] + (t[i - 1] & ~1) + len(blob)] = blob
    struct.pack_into(">%dI" % FT[1], rom, FT[0], *t)
    # data tables in the main segment (vram 0x80050000 + off), lists at 0x80058000.. -> as a RAM image dict first
    ram = {}
    def w16(a, v): ram[a] = struct.pack(">H", v & 0xFFFF)
    def w32(a, v): ram[a] = struct.pack(">I", v & 0xFFFFFFFF)
    def wf(a, v): ram[a] = struct.pack(">f", v)
    cur = [0x80058000]
    def alloc(vals):
        a = cur[0]
        for k, v in enumerate(vals): w16(a + 2 * k, v)
        cur[0] += (2 * len(vals) + 15) & ~15; return a
    TB = 0x80050000
    rooms = {14: ([(10, 2), (11, 2), (12, 4)], [(10, 2)]), 11: ([(10, 4), (11, 4)], []), 10: ([(13, 2), (14, 2), (15, 2)], [])}
    for i in range(15):
        main, extra = rooms.get(i, ([(10, 2)], []))
        pa = alloc([m for m, p in main]); pp = alloc([p for m, p in main])
        w32(TB + 0x2280 + 4 * i, pa); w32(TB + 0x22BC + 4 * i, pa); w32(TB + 0x22F8 + 4 * i, pp); w16(TB + 0x2334 + 2 * i, len(main))
        if extra:
            ea, ep = alloc([m for m, p in extra]), alloc([p for m, p in extra]); w32(TB + 0x2354 + 4 * i, ea); w32(TB + 0x2390 + 4 * i, ep); w16(TB + 0x23CC + 2 * i, len(extra))
        for k in range(4): wf(TB + 0x690 + 16 * i + 4 * k, [0.0, 0.0, 310.0, 0.0][k])
    # one animated list for index 14 with reading H1
    ma = alloc([16, 17]); pa0, pa1 = alloc([2]), alloc([2])
    qa = cur[0]; w32(qa, pa0); w32(qa + 4, pa1); cur[0] += 16
    w32(TB + 0x26C0 + 4 * 14, ma); w32(TB + 0x26FC + 4 * 14, qa); w16(TB + 0x2738 + 2 * 14, 2)
    rom_img = bytearray(rom)
    for a, b in ram.items():
        o = a - romfs.MAIN_VRAM + romfs.MAIN_ROM; rom_img[o:o + len(b)] = b
    snap = bytearray(0x800000)
    for a, b in ram.items():
        for k, c in enumerate(b): snap[((a + k) - 0x80000000) ^ 3] = c
    return bytes(rom_img), bytes(snap), files


def check(c, msg):
    if not c: raise AssertionError(msg)
    print("  ok:", msg)


def regression_two_runs(rom):
    """v0.1 bug: step 2 ran with rooms 'Pool_Hall,Hallway' and a second run must keep the first run's results"""
    with tempfile.TemporaryDirectory() as d:
        rp = os.path.join(d, "fake.z64"); open(rp, "wb").write(rom); out = os.path.join(d, "out")
        base = ["--rom", rp, "--force", "--out", out, "--file-table", ",".join(hex(x) for x in FT)]
        check(extract.main(base + ["--rooms", "Locker_Room"]) == 0, "[two runs] run 1: Locker_Room")
        mp = os.path.join(out, "Locker_Room", "asset_manifest.json"); before = open(mp, "rb").read()
        check(extract.main(base + ["--rooms", "Pool_Hall,Hallway"]) == 0, "[two runs] run 2: the room list 'Pool_Hall,Hallway' is two rooms")
        check(open(mp, "rb").read() == before and os.path.isdir(os.path.join(out, "Locker_Room", "models")), "[two runs] Locker_Room files untouched by run 2")
        ms = open(os.path.join(out, "documentation", "MEASURED_SUMMARY.md"), encoding="utf-8").read()
        check(all("## " + r in ms for r in ("Locker_Room (from an earlier run)", "Pool_Hall", "Hallway")), "[two runs] MEASURED_SUMMARY keeps all three rooms")
        lg = open(os.path.join(out, "run_log.txt"), encoding="utf-8").read()
        check("rooms: Locker_Room" in lg and "rooms: Pool_Hall,Hallway" in lg, "[two runs] run_log.txt keeps both runs")


def main():
    rom, snap, files = build_world()
    # LZSS round trip with back-references
    data = b"abcabcabcabcXYZXYZXYZ0123456789" * 3
    check(romfs.aki_lzss(lz_pack(data), len(data)) == data, "LZSS decode = encoder input (literals + back-references)")
    rf = romfs.RomFiles(rom, *FT)
    check(all(rf.get(i) == files[i] for i in files), "all %d files read back identical through the file table (packed and unpacked)" % len(files))
    # mesh
    m = aki.decode_mesh(files[11])
    check(m["nv"] == 4 and m["nt"] == 2 and m["scale"] == 5, "mesh header: 4 vertices, 2 triangles, scale 5")
    check(m["verts"][0]["pos"] == ((-10 + 0) * 5, (0 + 3 * 16) * 5, (0 + 40 * 16) * 5), "position = (s8 + offset*16) * scale  -> %s" % (m["verts"][0]["pos"],))
    check(m["verts"][0]["uv_texels"] == (0 + 16, 63 + 16), "uv = byte + page*16 (page 0x11)")
    check(aki.decode_mesh(files[12])["alt"] and aki.decode_mesh(files[12])["verts"][1]["uv_texels"] == (31, 0), "alt mesh: 16-bit uv")
    tx = aki.decode_texture(files[3], aki.decode_palette(files[2]))
    check(tx["w"] == tx["h"] == 64 and tx["colors_used"] == 16 and tx["indices"][1] == 1, "CI4 64x64, 16 colours")
    check(tx["rgba"][3] == 0, "colour 0 (RGBA5551 alpha bit 0) is transparent")
    t8 = aki.decode_texture(files[5], aki.decode_palette(files[4]))
    check(t8["bits"] == 8 and t8["wrap_s"] == "clamp" and t8["wrap_t"] == "mirror", "CI8 with wrap flags clamp/mirror")
    for label, snapshot in (("ROM image", None), ("snapshot image", snap)):
        with tempfile.TemporaryDirectory() as d:
            rp = os.path.join(d, "fake.z64"); open(rp, "wb").write(rom)
            if snapshot is not None:
                # a ROM whose main segment is zeroed: the tables must come from the snapshot
                z = bytearray(rom); z[0x1000:0x60000] = bytes(0x5F000); open(rp, "wb").write(z)
                sp = os.path.join(d, "s.rdram.bin"); open(sp, "wb").write(snapshot)
            out = os.path.join(d, "out")
            args = ["--rom", rp, "--force", "--out", out, "--rooms", "Locker_Room,Pool_Hall,Hallway", "--file-table", ",".join(hex(x) for x in FT)] + (["--snapshot", sp] if snapshot is not None else [])
            rc = extract.main(args)
            check(rc == 0, "[%s] extractor exit code 0" % label)
            man = json.load(open(os.path.join(out, "Locker_Room", "asset_manifest.json")))
            check(man["piece_count"] == 6 and man["total_vertices"] == 11 + 4 + 6 and man["unique_mesh_files"] == 5, "[%s] Locker_Room manifest: main 3 + extra 1 + animated 2 pieces (21 vertices)" % label)
            groups = [a["group"] for a in man["assets"]]
            check(groups == ["main"] * 3 + ["extra"] + ["animated_a"] * 2, "[%s] groups and order: %s" % (label, groups))
            obj = open(os.path.join(out, "Locker_Room", "models", "main_01_mesh_0x000B.obj")).read().splitlines()
            vs = [l for l in obj if l.startswith("v ")]
            check(vs[0].split()[:4] == ["v", "-50", "240", "3200"], "[%s] OBJ vertex is the raw game coordinate: %s" % (label, vs[0]))
            check(any(l.startswith("vt 0.250000 0.015625") or l.startswith("vt 0.250000 ") for l in obj), "[%s] OBJ vt = texel / 64, v flipped" % label)
            for sub in ("original_meshes/mesh_0x000B.bin", "textures/tex_0x0003_pal_0x0002.png", "textures/indexed/tex_0x0003_pal_0x0002_indexed.png", "textures/raw/tex_0x0003.bin", "palettes/pal_0x0002.bin", "palettes/pal_0x0002.json",
                        "vertex_colors/main_01_mesh_0x000B.csv", "assembled/Locker_Room_assembled.obj", "assembled/Locker_Room_assembled.mtl", "scene_layout.json", "asset_manifest.json",
                        "previews/perspective.png", "previews/top.png", "previews/front.png", "previews/wireframe.png", "previews/asset_sheet.png", "previews/texture_sheet.png"):
                check(os.path.getsize(os.path.join(out, "Locker_Room", sub)) > 0, "[%s] wrote Locker_Room/%s" % (label, sub))
            check(open(os.path.join(out, "Locker_Room", "original_meshes", "mesh_0x000B.bin"), "rb").read() == files[11], "[%s] original mesh binary is byte-identical" % label)
            png = open(os.path.join(out, "Locker_Room", "previews", "perspective.png"), "rb").read()
            check(png[:8] == b"\x89PNG\r\n\x1a\n", "[%s] preview is a PNG" % label)
            lay = json.load(open(os.path.join(out, "Locker_Room", "scene_layout.json")))
            check(any(g["name"] == "animated_a" and g["reading"] and g["reading"].startswith("H1") for g in lay["scene"]["groups"]), "[%s] animated list resolved by reading H1" % label)
            for room, n in (("Pool_Hall", 2), ("Hallway", 3)): check(json.load(open(os.path.join(out, room, "asset_manifest.json")))["piece_count"] == n, "[%s] %s has %d pieces" % (label, room, n))
            check(os.path.exists(os.path.join(out, "documentation", "MEASURED_SUMMARY.md")) and os.path.exists(os.path.join(out, "tools", "nmu_bse", "extract.py")), "[%s] documentation + tools copied into the output" % label)
    regression_two_runs(rom)
    print("ALL OK")


if __name__ == "__main__":
    main()
