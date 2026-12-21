"""A small PNG writer (standard library only): RGBA8 and indexed (PLTE + tRNS) images."""
import struct, zlib


def _chunk(t, d):
    c = struct.pack(">I", len(d)) + t + d
    return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)


def _png(w, h, ctype, depth, rows, plte=None, trns=None):
    raw = b"".join(b"\0" + bytes(r) for r in rows)
    out = b"\x89PNG\r\n\x1a\n" + _chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, depth, ctype, 0, 0, 0))
    if plte is not None: out += _chunk(b"PLTE", bytes(plte))
    if trns is not None: out += _chunk(b"tRNS", bytes(trns))
    return out + _chunk(b"IDAT", zlib.compress(raw, 9)) + _chunk(b"IEND", b"")


def write_rgba(path, w, h, pixels):
    """pixels: flat list/bytes of w*h*4 (R, G, B, A)"""
    rows = [pixels[y * w * 4:(y + 1) * w * 4] for y in range(h)]
    open(path, "wb").write(_png(w, h, 6, 8, rows))


def write_indexed(path, w, h, idx, palette_rgba):
    """idx: w*h palette indices (each < 256); palette_rgba: list of (r, g, b, a). 8 bits an index: the original index is kept."""
    rows = [bytes(idx[y * w:(y + 1) * w]) for y in range(h)]
    pl = []; tr = []
    for r, g, b, a in palette_rgba: pl += [r, g, b]; tr.append(a)
    open(path, "wb").write(_png(w, h, 3, 8, rows, pl, tr))
