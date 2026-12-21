"""A stdlib reader for indexed (colour type 3) PNG files: -> (w, h, indices, palette [(r, g, b)], has_trns). No Pillow needed."""
import struct, zlib


def read_indexed_png(path):
    d = open(path, "rb").read()
    if d[:8] != b"\x89PNG\r\n\x1a\n": raise ValueError("%s: not a PNG" % path)
    p, idat, plte, trns, ihdr = 8, b"", None, False, None
    while p < len(d):
        n, typ = struct.unpack_from(">I4s", d, p); body = d[p + 8:p + 8 + n]; p += 12 + n
        if typ == b"IHDR": ihdr = struct.unpack(">IIBBBBB", body)
        elif typ == b"PLTE": plte = [tuple(body[i:i + 3]) for i in range(0, len(body), 3)]
        elif typ == b"tRNS": trns = True
        elif typ == b"IDAT": idat += body
        elif typ == b"IEND": break
    if not ihdr: raise ValueError("%s: no IHDR" % path)
    w, h, depth, ctype, _, _, interlace = ihdr
    if ctype != 3: raise ValueError("%s: PNG colour type %d, an indexed (3) PNG is required" % (path, ctype))
    if interlace: raise ValueError("%s: interlaced PNG is not supported" % path)
    if depth not in (1, 2, 4, 8): raise ValueError("%s: bit depth %d" % (path, depth))
    if plte is None: raise ValueError("%s: no PLTE" % path)
    raw = zlib.decompress(idat); stride = (w * depth + 7) // 8; bpp = 1
    rows, prev = [], bytearray(stride)
    for y in range(h):
        o = y * (stride + 1); f = raw[o]; line = bytearray(raw[o + 1:o + 1 + stride])
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + b) & 255
            elif f == 3: line[i] = (line[i] + ((a + b) >> 1)) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else (b if pb <= pc else c))) & 255
            elif f != 0: raise ValueError("%s: PNG filter %d" % (path, f))
        rows.append(line); prev = line
    idx = []
    for line in rows:
        for x in range(w):
            if depth == 8: idx.append(line[x])
            else:
                bit = x * depth; idx.append((line[bit >> 3] >> (8 - depth - (bit & 7))) & ((1 << depth) - 1))
    return w, h, idx, plte, trns
