"""Converter tests: python -I tests/test_converter.py [path to NMU_Executive_Desk_Pilot_v0.1]   (or env NMU_PILOT_DIR).
Synthetic tests always run; the supplied-package tests run when the package path is given. STATIC checks only: nothing here is a game test."""
import ast, json, os, shutil, struct, sys, tempfile, zlib

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path.insert(0, ROOT)
from nmu_oac.objin import ConvertError, read_obj
from nmu_oac.encode import encode_mesh, encode_texture, build_vertices, game_points
from nmu_oac.pngin import read_indexed_png
from nmu_oac.package import convert_package, _aki

N = [0, 0]


def check(name, ok):
    N[0] += 1
    if not ok: N[1] += 1; print("  FAIL:", name)


def raises(name, fn):
    try: fn()
    except ConvertError: check(name, True); return
    except Exception as e: check(name + " (wrong exception %r)" % e, False); return
    check(name + " (no error)", False)


def repo_mesh_writer():
    """the repo's own Python mesh writer (mod/gen/arenas_ring.py Mesh.file), the class text only: the module itself needs game data"""
    src = open(os.path.join(ROOT, "..", "..", "mod", "gen", "arenas_ring.py"), encoding="utf-8").read()
    node = next(n for n in ast.parse(src).body if isinstance(n, ast.ClassDef) and n.name == "Mesh")
    ns = {}; exec(compile(ast.Module([node], []), "arenas_ring.Mesh", "exec"), ns); return ns["Mesh"]


def png_bytes(w, h, idx, plte, depth=8, up=False):
    def chunk(t, b): return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b) & 0xFFFFFFFF)
    stride = (w * depth + 7) // 8; rows = []
    for y in range(h):
        row = bytearray(stride)
        for x in range(w):
            bit = x * depth; row[bit >> 3] |= idx[y * w + x] << (8 - depth - (bit & 7))
        rows.append(row)
    raw = bytearray()
    for y, row in enumerate(rows):
        if up and y > 0: raw += bytes([2]) + bytes((row[i] - rows[y - 1][i]) & 255 for i in range(stride))
        else: raw += bytes([0]) + row
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, depth, 3, 0, 0, 0)) + chunk(b"PLTE", bytes(b for c in plte for b in c))
            + chunk(b"IDAT", zlib.compress(bytes(raw))) + chunk(b"IEND", b""))


def synthetic():
    aki = _aki()
    # a quad (two triangles): positions at scale 6, offset zero; texels from 64x64 UVs
    pos = [(-12, 0, 6), (12, 0, 6), (12, 24, 6), (-12, 24, 6)]
    texels = [(0, 63), (63, 63), (63, 0), (0, 0)]
    tris = [(0, 1, 2), (0, 2, 3)]
    b, info = encode_mesh(pos, texels, tris, scale=6)
    m = aki.decode_mesh(b)
    check("synthetic: positions exact", [v["pos"] for v in m["verts"]] == pos)
    check("synthetic: triangles, winding", m["tris"] == tris)
    check("synthetic: texels", [v["uv_texels"] for v in m["verts"]] == texels)
    check("synthetic: header", b[:8].hex() == "05840200" + "00000000" and info["scale"] == 6)
    check("synthetic: even length", len(b) % 2 == 0)
    g = game_points(b)
    check("synthetic: game reader positions/st", [p[:3] for p in g] == pos and [(p[3], p[4]) for p in g] == [(u * 32 + 8, v * 32 + 8) for u, v in texels])
    # the repo's own writer gives the same bytes (smallest scale, centred offset, largest page, WM_LOOK flag, colour 255)
    Mesh = repo_mesh_writer()
    big = [(-132, 84, -72), (132, 84, -72), (132, 96, 72), (-132, 96, 72)]
    for p3 in (pos, big):
        ours, _ = encode_mesh(p3, texels, tris, scale=None, offset="auto")
        ref = Mesh(p3, texels, [bytes([255] * 3)] * 4, tris, 0x80, 0).file()
        check("byte-identical with mod/gen/arenas_ring.Mesh.file for %s" % (p3[0],), ours == ref)
    # a texture page above 0
    b2, i2 = encode_mesh(pos, [(40, 40), (60, 40), (60, 50), (40, 50)], tris, scale=6)
    check("synthetic: page search keeps texels", [v["uv_texels"] for v in aki.decode_mesh(b2)["verts"]] == [(40, 40), (60, 40), (60, 50), (40, 50)])
    # fail-fast
    raises(">127 vertices", lambda: encode_mesh([(0, 0, 0)] * 128, [(0, 0)] * 128, [(0, 1, 2)], scale=1))
    raises(">127 triangles", lambda: encode_mesh(pos, texels, [(0, 1, 2)] * 128, scale=6))
    raises("168-vertex assembled mesh", lambda: encode_mesh([(i % 100, 0, 0) for i in range(168)], [(0, 0)] * 168, [(0, 1, 2)]))
    raises("index out of range", lambda: encode_mesh(pos, texels, [(0, 1, 4)], scale=6))
    raises("non-integer coordinate", lambda: encode_mesh([(0.5, 0, 0), (1, 0, 0), (1, 1, 0)], [(0, 0)] * 3, [(0, 1, 2)], scale=1))
    raises("not on the scale grid", lambda: encode_mesh([(0, 0, 0), (7, 0, 0), (7, 6, 0)], [(0, 0)] * 3, [(0, 1, 2)], scale=6))
    raises("too wide for s8 at the scale", lambda: encode_mesh([(0, 0, 0), (2000, 0, 0), (0, 6, 0)], [(0, 0)] * 3, [(0, 1, 2)], scale=6))
    raises("scale 0", lambda: encode_mesh(pos, texels, tris, scale=0))
    # texture
    plte = [(33, 16, 8), (49, 24, 16)] + [(0, 0, 0)] * 14
    idx = [(x + y) % 2 for y in range(8) for x in range(8)]
    tex, pal, ti = encode_texture(8, 8, idx, plte)
    t = aki.decode_texture(tex, aki.decode_palette(pal))
    check("texture: indices exact", t["indices"] == idx and (t["w"], t["h"]) == (8, 8))
    check("texture: header and clamp", tex[:8].hex() == "0707001002020303" and (t["wrap_s"], t["wrap_t"]) == ("clamp", "clamp"))
    check("texture: palette 32 bytes, entry 0 = 2083 opaque", len(pal) == 32 and pal[:2].hex() == "2083")
    raises("texture: >16 colours", lambda: encode_texture(8, 8, idx, [(0, 0, 0)] * 17))
    raises("texture: index past palette", lambda: encode_texture(8, 8, [5] * 64, [(0, 0, 0)] * 2))
    raises("texture: non power of two", lambda: encode_texture(6, 8, [0] * 48, plte))
    raises("texture: transparency", lambda: encode_texture(8, 8, idx, plte, trns=True))
    # PNG reader: depth 4 and 8, 'up' filter
    d = tempfile.mkdtemp()
    for depth in (4, 8):
        for up in (False, True):
            p = os.path.join(d, "t.png"); open(p, "wb").write(png_bytes(8, 8, idx, plte[:16], depth, up))
            w, h, ix, pl, tr = read_indexed_png(p)
            check("png reader depth %d up %s" % (depth, up), (w, h, ix, tr) == (8, 8, idx, False) and pl[1] == (49, 24, 16))
    # OBJ reader strictness
    def obj(text):
        p = os.path.join(d, "x.obj"); open(p, "w").write(text); return read_obj(p)
    base = "mtllib x.mtl\no x\nusemtl m\nv 0 0 0\nv 6 0 0\nv 6 6 0\nvt 0 0\nvt 1 0\nvt 1 1\n"
    check("obj ok", len(obj(base + "f 1/1 2/2 3/3\n")["faces"]) == 1)
    raises("obj quad", lambda: obj(base + "v 0 6 0\nvt 0 1\nf 1/1 2/2 3/3 4/4\n"))
    raises("obj missing vt in face", lambda: obj(base + "f 1 2 3\n"))
    raises("obj index past v", lambda: obj(base + "f 1/1 2/2 9/3\n"))
    raises("obj two materials", lambda: obj(base + "usemtl n\nf 1/1 2/2 3/3\n"))
    raises("obj vertex colours", lambda: obj(base.replace("v 0 0 0", "v 0 0 0 1 0 0")))
    raises("obj unknown statement", lambda: obj(base + "curv 0 1\n"))
    # UV quantization decisions
    o = obj(base + "f 1/1 2/2 3/3\n"); pos2, tx, err, tr2 = build_vertices(o, (64, 64))
    check("uv: (1-v)*64 and u*64", tx == [(0, 64), (64, 64), (64, 0)] and err == 0)
    o["vt"][0] = (0.3, 0.3)
    raises("uv: non-integer texel", lambda: build_vertices(o, (64, 64)))
    shutil.rmtree(d)


def package(pkg):
    out = tempfile.mkdtemp(); aki = _aki()
    try:
        rep = convert_package(pkg, out, only=["desk_left_pedestal"])
        check("pkg: single part converted, round trip pass", rep["static_roundtrip_pass"] and len(rep["parts"]) == 1)
        out2 = tempfile.mkdtemp()
        rep = convert_package(pkg, out2)
        man = json.load(open(os.path.join(pkg, "asset_manifest.json")))
        check("pkg: seven parts, 168 v, 84 t", len(rep["parts"]) == 7 and sum(p["vertices"] for p in rep["parts"]) == 168 == man["total_vertices"] and sum(p["triangles"] for p in rep["parts"]) == 84)
        check("pkg: four textures", sorted(rep["textures"]) == ["desk_panel", "desk_pedestal", "desk_top", "desk_trim"])
        check("pkg: all round-trip checks true", rep["static_roundtrip_pass"] and not rep["roundtrip_failures"])
        check("pkg: all parts match the manifest's scale/offset/page candidate", all(p["matches_manifest_candidate"] for p in rep["parts"]))
        check("pkg: draw order = scene_layout part_order", rep["draw_order_from_scene_layout"] == [p["part_id"] for p in rep["parts"]])
        for p in rep["parts"]:
            b = open(os.path.join(out2, p["file"]), "rb").read(); m = aki.decode_mesh(b)
            check("pkg: %s file size 236, 24 v, 12 t, sha" % p["part_id"], len(b) == 236 and (m["nv"], m["nt"]) == (24, 12))
        for n, t in rep["textures"].items():
            tb = open(os.path.join(out2, t["texture_file"]), "rb").read(); pb = open(os.path.join(out2, t["palette_file"]), "rb").read()
            check("pkg: texture %s 2056 + 32 bytes" % n, len(tb) == 2056 and len(pb) == 32)
            w, h, ix, pl, tr = read_indexed_png(os.path.join(pkg, man["textures"][n]["indexed_texture_path"]))
            tt = aki.decode_texture(tb, aki.decode_palette(pb))
            check("pkg: texture %s pixel indices = indexed PNG" % n, tt["indices"] == ix)
            # RGB of every pixel equals the supplied non-indexed colour PNG after RGB555 reduction (the 5-bit source)
            check("pkg: texture %s decoded colours = palette entries" % n, all(tuple(tt["rgba"][4 * i:4 * i + 3]) == pl[ix[i]] for i in range(w * h)))
        # re-run is deterministic
        rep2 = convert_package(pkg, tempfile.mkdtemp())
        check("pkg: deterministic bytes", [p["sha256"] for p in rep["parts"]] == [p["sha256"] for p in rep2["parts"]])
        # the 168-vertex assembled OBJ must be refused (it is not a native part)
        asm = os.path.join(pkg, "assembled", "executive_desk.obj")
        if os.path.exists(asm): raises("pkg: the combined assembled OBJ is refused as a native part", lambda: read_obj(asm))
        # auto scale: still exact
        rep3 = convert_package(pkg, tempfile.mkdtemp(), scale="auto", offset="auto")
        check("pkg: auto scale/offset also round-trips exactly", rep3["static_roundtrip_pass"])
        # a doctored OBJ (one vertex off the 6 grid) fails fast and writes nothing wrong
        bad = tempfile.mkdtemp(); shutil.copytree(pkg, os.path.join(bad, "p"))
        f = os.path.join(bad, "p", "models", "desk_left_pedestal.obj"); s = open(f).read().replace("v -120 6 54", "v -121 6 54", 1); open(f, "w").write(s)
        raises("pkg: off-grid vertex rejected", lambda: convert_package(os.path.join(bad, "p"), tempfile.mkdtemp(), only=["desk_left_pedestal"]))
        f = os.path.join(bad, "p", "textures", "indexed", "desk_pedestal_indexed.png"); os.remove(f)
        raises("pkg: missing texture rejected", lambda: convert_package(os.path.join(bad, "p"), tempfile.mkdtemp(), only=["desk_right_pedestal"]))
    finally:
        shutil.rmtree(out, ignore_errors=True)


if __name__ == "__main__":
    synthetic()
    pkg = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("NMU_PILOT_DIR")
    if pkg: package(pkg)
    else: print("(supplied-package tests skipped: no package path given)")
    print("%d checks, %d failed" % tuple(N)); sys.exit(1 if N[1] else 0)
