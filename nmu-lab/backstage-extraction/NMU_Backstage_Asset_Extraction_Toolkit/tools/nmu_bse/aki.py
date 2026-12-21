"""AKI mesh and texture decoding as the game's own reader does it (convert_mesh_points, func_8000C1A8; documented in
tools/romrender/rr_model.py mesh() and exe/.../romimport/ri_wmmesh.cpp Mesh::from_file).

MESH FILE (big-endian bytes)
  d[0]  bit 7 = "alt" (two 16-bit texture coordinates per vertex, no colour bytes); bits 0-6 = scale - 1
  d[1]  bit 7 = flag (meaning unknown, kept); bits 0-6 = vertex count nv (max 127)
  d[2]  triangle count nt
  d[3]  flag byte (meaning unknown, kept; ri_wmmesh.cpp: b3, pieces joined only when equal)
  d[4:7] offset x, y, z: s8, in units of 16
  d[7]  texture page: high nibble = u base (x16 texels), low nibble = v base (x16 texels)
  then nv vertices of 8 bytes: x y z (s8), u v (u8, texels; alt: u16 u, u16 v), r g b (bytes; alt: none)
  then nt triangles of 3 bytes (vertex indices; the game masks them with 0x7F)
  position = (s8 + offset * 16) * scale   (game units; ring mat +-280 at y 90)
  texture coordinate: the game stores ((byte + page * 16) << 5) + 8 = 10.5 fixed point (32 a texel) -- the tool
  exports the texel value without the +8 (a quarter-texel sampling bias the game adds).
TEXTURE FILE: w-1, h-1, kind (1 = 8 bits a pixel, else 4 bits), byte 3 (unknown), wrap s (+4), wrap t (+5)
  (bit 1 clamp, bit 0 mirror, else repeat), bytes 6-7 (unknown), pixels from +8. PALETTE FILE: RGBA5551 big-endian
  (16 colours = 32 bytes for 4-bit pictures). The picture's file number is the palette's + 1."""
import struct


def s8(b): return b - 256 if b > 127 else b


def decode_mesh(d):
    """-> dict, or raises ValueError. Everything raw is kept next to the derived values."""
    if len(d) < 8: raise ValueError("mesh file of %d bytes" % len(d))
    alt = bool(d[0] & 0x80); sc = (d[0] & 0x7F) + 1; nv = d[1] & 0x7F; nt = d[2]
    need = 8 + 8 * nv + 3 * nt
    if len(d) < need: raise ValueError("short mesh file (%d < %d)" % (len(d), need))
    off = [s8(d[4]) * 16, s8(d[5]) * 16, s8(d[6]) * 16]
    hu, hv = d[7] & 0xF0, (d[7] << 4) & 0xF0
    verts = []
    for i in range(nv):
        o = 8 + 8 * i
        raw = tuple(s8(d[o + k]) for k in range(3))
        pos = tuple((raw[k] + off[k]) * sc for k in range(3))
        if alt:
            u = ((d[o + 3] << 8) | d[o + 4]); v = ((d[o + 5] << 8) | d[o + 6]); rgb = None; extra = d[o + 7]
        else:
            u = d[o + 3] + hu; v = d[o + 4] + hv; rgb = (d[o + 5], d[o + 6], d[o + 7]); extra = None
        verts.append({"raw_xyz": raw, "pos": pos, "uv_texels": (u, v), "rgb": rgb, "alt_extra_byte": extra})
    o = 8 + 8 * nv
    tri_raw = [tuple(d[o + 3 * i + k] for k in range(3)) for i in range(nt)]
    tris = [tuple(x & 0x7F for x in t) for t in tri_raw]
    bad = [t for t in tris if any(x >= nv for x in t)]
    xs = [v["pos"] for v in verts]
    bbox = ([min(p[k] for p in xs) for k in range(3)], [max(p[k] for p in xs) for k in range(3)]) if xs else ([0] * 3, [0] * 3)
    return {"size": len(d), "alt": alt, "scale": sc, "nv": nv, "nt": nt, "flag_d0_bit7": int(alt), "flag_d1_bit7": (d[1] >> 7) & 1,
            "byte3": d[3], "offset16": [x // 16 for x in off], "page_u": hu, "page_v": hv, "verts": verts, "tris": tris, "tri_raw": tri_raw,
            "tri_high_bits": sorted({x >> 7 for t in tri_raw for x in t}), "bad_triangles": len(bad), "bbox_min": bbox[0], "bbox_max": bbox[1],
            "trailing_bytes": len(d) - need, "header_hex": d[:8].hex()}


def c5551_to_rgba(c):
    r, g, b, a = (c >> 11) & 31, (c >> 6) & 31, (c >> 1) & 31, c & 1
    return ((r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2), 255 if a else 0)


def decode_palette(p):
    n = len(p) // 2
    cols = list(struct.unpack_from(">%dH" % n, p, 0))
    return {"entries": n, "rgba5551": cols, "rgba8": [c5551_to_rgba(c) for c in cols], "odd_trailing_byte": len(p) & 1}


def decode_texture(t, pal):
    """-> dict with w, h, indices, used, wrap, rgba (w*h*4 bytes). Raises ValueError for a kind the tool does not read."""
    if len(t) < 8: raise ValueError("texture file of %d bytes" % len(t))
    w, h, kind = t[0] + 1, t[1] + 1, t[2]
    bpp = 8 if kind == 1 else 4
    need = 8 + (w * h if bpp == 8 else (w * h + 1) // 2)
    if len(t) < need: raise ValueError("short texture (%d < %d for %dx%d, %d bits)" % (len(t), need, w, h, bpp))
    idx = [t[8 + i] for i in range(w * h)] if bpp == 8 else [((t[8 + (i >> 1)] >> 4) if (i & 1) == 0 else (t[8 + (i >> 1)] & 15)) for i in range(w * h)]
    n = pal["entries"]; rgba8 = pal["rgba8"]
    out = bytearray(w * h * 4); missing = 0
    for i, k in enumerate(idx):
        c = rgba8[k] if k < n else (0, 0, 0, 0)
        if k >= n: missing += 1
        out[4 * i:4 * i + 4] = bytes(c)
    wrap = lambda f: "clamp" if f & 2 else ("mirror" if f & 1 else "repeat")
    used = sorted(set(idx))
    return {"w": w, "h": h, "kind": kind, "bits": bpp, "header_hex": t[:8].hex(), "wrap_s": wrap(t[4]), "wrap_t": wrap(t[5]),
            "indices": idx, "used_indices": used, "colors_used": len(used), "palette_entries": n,
            "distinct_rgba5551_used": len({pal["rgba5551"][k] for k in used if k < n}),
            "index_out_of_palette": missing, "transparent_indices": [k for k in used if k < n and not (pal["rgba5551"][k] & 1)],
            "rgba": bytes(out), "trailing_bytes": len(t) - need}


def mesh_is_plausible(d):
    try: m = decode_mesh(d)
    except ValueError: return False
    return m["nv"] > 0 and m["nt"] > 0 and m["bad_triangles"] == 0
