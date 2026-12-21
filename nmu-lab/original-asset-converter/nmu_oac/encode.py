"""Encoders for No Mercy's native files, following the repo's own writers and nothing else:
  mesh     exe/WWFNoMercyRecomp/src/romimport/ri_wmmesh.cpp Mesh::file_opt  (scale / offset / page search, 8-byte points)
           mod/gen/arenas_wm.py WM_LOOK (byte 1 bit 7), EMPTY mesh (byte 3 = 0)
  texture  mod/gen/arenas_stages.py (bytes([w-1, h-1, 0, 16, 2, 2, log2 w, log2 h]) + 4-bit pixels, high nibble first)
  palette  16 x u16 big-endian RGBA5551 (alpha bit 0 = opaque)
Every choice that is NOT proven by game code is returned in the 'unverified' list of the result."""
import math, struct
from .objin import ConvertError

LOOK = 0x80          # mesh byte 1 bit 7 (arenas_wm.py WM_LOOK: No Mercy's combiner FC15FE2B, "the picture as it is")
UV_TOL = 0.01        # texel: the allowed distance of a source UV from an integer texel (the pilot's UVs are exact: deviation 0)


def _round_half_even(x): return round(x)          # Python's round() is half-even, as py_round_half_even


def build_vertices(obj, uv_size):
    """-> (positions, texels, texel_error_max, vertex_map). One native vertex per OBJ (v, vt) pair; OBJ vertex order is kept when every
    v is used with exactly one vt (the source's layout), else first-use order."""
    pairs = {}
    for f in obj["faces"]:
        for a, b in f: pairs.setdefault(a, set()).add(b)
    if len(pairs) != len(obj["v"]): raise ConvertError("%s: %d of %d vertices are unused" % (obj["path"], len(obj["v"]) - len(pairs), len(obj["v"])))
    if all(len(s) == 1 for s in pairs.values()): keys = [(a, next(iter(pairs[a]))) for a in range(len(obj["v"]))]
    else:
        keys = []
        for f in obj["faces"]:
            for k in f:
                if k not in keys: keys.append(k)
    w, h = uv_size; vmap = {k: i for i, k in enumerate(keys)}
    pos, texels, err = [], [], 0.0
    for a, b in keys:
        x, y, z = obj["v"][a]
        u, v = obj["vt"][b]
        tu, tv = u * w, (1.0 - v) * h                 # OBJ bottom-up V -> native top-down texels
        ru, rv = _round_half_even(tu), _round_half_even(tv)
        err = max(err, abs(tu - ru), abs(tv - rv))
        if abs(tu - ru) > UV_TOL or abs(tv - rv) > UV_TOL:
            raise ConvertError("%s: uv (%.8f, %.8f) -> texel (%.5f, %.5f) is not an integer texel" % (obj["path"], u, v, tu, tv))
        if not (0 <= ru <= w and 0 <= rv <= h): raise ConvertError("%s: texel (%d, %d) outside the %dx%d picture" % (obj["path"], ru, rv, w, h))
        pos.append((x, y, z)); texels.append((ru, rv))
    tris = [tuple(vmap[k] for k in f) for f in obj["faces"]]
    return pos, texels, err, tris


def encode_mesh(pos, texels, tris, scale=None, rgb=(255, 255, 255), look=True, b3=0, offset="zero"):
    """-> (bytes, info). scale None = the writer's smallest scale 1..128 that fits (file_opt); an int forces that scale. No rounding of
    positions: a position that is not exactly (s8 + offset*16) * scale is an error. offset 'zero' (the pilot package's candidate: all three
    offset bytes 0) or 'auto' (ri_wmmesh file_opt's centring: round-half-even of the middle / scale / 16); both decode to the same positions."""
    if offset not in ("zero", "auto"): raise ConvertError("offset must be 'zero' or 'auto'")
    nv, nt = len(pos), len(tris)
    if nv == 0 or nt == 0: raise ConvertError("an empty mesh")
    if nv > 127: raise ConvertError("%d vertices; the mesh file holds at most 127" % nv)
    if nt > 127: raise ConvertError("%d triangles; the repo's writer (file_opt) refuses more than 127 (header byte allows 255, unproven)" % nt)
    for t in tris:
        if any(i < 0 or i >= nv for i in t): raise ConvertError("triangle index out of range: %s" % (t,))
    for p in pos:
        for c in p:
            if c != int(c): raise ConvertError("coordinate %s is not an integer game unit" % c)
    cands = range(1, 129) if scale is None else [scale]
    chosen = None
    for sc in cands:
        if not 1 <= sc <= 128: raise ConvertError("scale %d outside 1..128" % sc)
        off, ok = [0, 0, 0], True
        for k in range(3):
            lo, hi = min(p[k] for p in pos), max(p[k] for p in pos)
            off[k] = _round_half_even((lo + hi) / 2 / sc / 16) if offset == "auto" else 0
            if not -128 <= off[k] <= 127: ok = False
        q = []
        for p in pos:
            qp = []
            for k in range(3):
                c = p[k] / sc - off[k] * 16
                if not (-128 <= c <= 127 and c == int(c)): ok = False; break
                qp.append(int(c))
            if not ok: break
            q.append(qp)
        if ok: chosen = (sc, off, q); break
    if not chosen:
        raise ConvertError("no scale %s fits the coordinates exactly in signed 8 bits" % ("1..128" if scale is None else scale))
    sc, off, q = chosen
    pu = pv = -1
    for pg in range(16):
        if all(0 <= t[0] - 16 * pg <= 255 for t in texels): pu = pg
        if all(0 <= t[1] - 16 * pg <= 255 for t in texels): pv = pg
    if pu < 0 or pv < 0: raise ConvertError("texels do not fit one 256-texel page")
    out = bytearray([sc - 1, (LOOK if look else 0) | nv, nt, b3, off[0] & 255, off[1] & 255, off[2] & 255, pu << 4 | pv])
    for i in range(nv):
        out += bytes(c & 255 for c in q[i]) + bytes([texels[i][0] - 16 * pu, texels[i][1] - 16 * pv]) + bytes(rgb)
    for t in tris: out += bytes(t)
    if len(out) & 1: out.append(0)
    info = {"scale": sc, "offset_units_of_16": off, "page_u": pu, "page_v": pv, "offset_mode": offset, "look_bit": bool(look), "byte3": b3, "vertex_rgb": list(rgb),
            "unverified": ["mesh byte 1 bit 7 (look) = %d: the repo's WM2000 import uses it for 'the picture as it is'; not tested with this asset" % bool(look),
                           "mesh byte 3 = %d: the repo's generated meshes (EMPTY) use 0; its meaning is unknown" % b3,
                           "vertex bytes 5-7 = %s: read as 3 colour bytes by convert_mesh_points; whether the combiner uses them is unproven for this asset" % (tuple(rgb),)]}
    return bytes(out), info


def c5551(r8, g8, b8, a=1): return (r8 >> 3) << 11 | (g8 >> 3) << 6 | (b8 >> 3) << 1 | (a & 1)


def encode_texture(w, h, idx, plte, trns=False, clamp=True):
    """-> (texture bytes, palette bytes, info). 4 bits a pixel, <= 16 colours, opaque. Palette entries are the PNG's PLTE colours
    reduced to RGB555 (r8 >> 3: exact for the 5-bit values the source was built from) with alpha bit 1."""
    if w * h != len(idx): raise ConvertError("pixel count %d != %dx%d" % (len(idx), w, h))
    if w & (w - 1) or h & (h - 1) or w > 256 or h > 256 or w < 1: raise ConvertError("%dx%d: sizes must be powers of two up to 256 (header stores w-1 and log2 w)" % (w, h))
    if trns: raise ConvertError("tRNS transparency is not supported by this converter version (the pilot is opaque)")
    if len(plte) > 16: raise ConvertError("%d palette entries; 4-bit textures hold 16" % len(plte))
    if idx and max(idx) >= len(plte): raise ConvertError("pixel index %d past the %d-entry palette" % (max(idx), len(plte)))
    if len(idx) & 1: raise ConvertError("odd pixel count")
    pal = [c5551(*c) for c in plte] + [0] * (16 - len(plte))
    wrap = 2 if clamp else 0
    hdr = bytes([w - 1, h - 1, 0, 16, wrap, wrap, int(math.log2(w)), int(math.log2(h))])
    tex = hdr + bytes(idx[i] << 4 | idx[i + 1] for i in range(0, len(idx), 2))
    quant = [(c, c5551(*c)) for c in plte]
    lossy = sum(1 for (r, g, b), v in quant if ((v >> 11 & 31) << 3 | (v >> 11 & 31) >> 2, (v >> 6 & 31) << 3 | (v >> 6 & 31) >> 2, (v >> 1 & 31) << 3 | (v >> 1 & 31) >> 2) != (r, g, b))
    info = {"size": [w, h], "colors": len(plte), "used_indices": sorted(set(idx)), "padding_entries": 16 - len(plte), "wrap": "clamp/clamp" if clamp else "repeat/repeat",
            "palette_entries_not_exact_5bit": lossy,
            "unverified": ["texture header bytes 2-3 = 0,16 (u16 colour count) and 6-7 = log2 w,h follow mod/gen/arenas_stages.py; not tested with this asset"]}
    return tex, struct.pack(">16H", *pal), info


def game_points(mesh):
    """The game's own reader (convert_mesh_points, exe/.../lifted.cpp:27396) applied to a mesh file: per point
    (x, y, z, s, t, r, g, b, a) with s, t the stored 10.5 fixed-point texture coordinates ((texel << 5) + 8)."""
    b = mesh; nv = b[1] & 0x7F; sc = (b[0] & 0x7F) + 1; alt = bool(b[0] & 0x80)
    s8 = lambda x: x - 256 if x > 127 else x
    sx = lambda x: s8(x) * 16                                   # (byte << 0x18) >> 0x14 : the offset byte x 16 (signed)
    o4, o5, o6, o7 = sx(b[4]), sx(b[5]), sx(b[6]), b[7]
    pts = []
    for i in range(nv):
        r = 8 + 8 * i
        x = (s8(b[r]) + o4) * sc; y = (s8(b[r + 1]) + o5) * sc; z = (s8(b[r + 2]) + o6) * sc
        if not alt:
            s = ((b[r + 3] + (o7 & 0xF0)) << 5) + 8; t = ((b[r + 4] + ((o7 * 16) & 0xF0)) << 5) + 8
            pts.append((x, y, z, s, t, b[r + 5], b[r + 6], b[r + 7], 255))
        else:
            s = (((b[r + 3] << 8) | b[r + 4]) << 5) + 8; t = (((b[r + 5] << 8) | b[r + 6]) << 5) + 8
            pts.append((x, y, z, s, t, 200, 200, 200, 255))
    return pts
