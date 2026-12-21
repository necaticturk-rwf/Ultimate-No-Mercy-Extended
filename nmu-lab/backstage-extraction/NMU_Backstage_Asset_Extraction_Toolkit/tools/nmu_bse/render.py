"""A small software renderer for the preview images (standard library only). Previews are made from the extracted
meshes and textures as they are: point-sampled texture only (vertex colour bytes are NOT applied: how the game
lights them is not verified), double-sided, with a depth buffer (the game itself has none between pieces and draws
in list order -- previews are for looking, not for reproducing the game's draw order)."""
import math
from . import pngio

FONT = {
    "0": "111101101101111", "1": "010110010010111", "2": "111001111100111", "3": "111001111001111", "4": "101101111001001",
    "5": "111100111001111", "6": "111100111101111", "7": "111001001001001", "8": "111101111101111", "9": "111101111001111",
    "A": "111101111101101", "B": "110101110101110", "C": "111100100100111", "D": "110101101101110", "E": "111100110100111",
    "F": "111100110100100", "x": "000101010101000", "X": "101101010101101", "_": "000000000000111", "-": "000000111000000",
    ":": "000010000010000", ".": "000000000000010", " ": "000000000000000", "#": "101111101111101", "G": "111100101101111",
    "M": "101111111101101", "P": "111101111100100", "N": "110101101101101", "I": "111010010010111", "O": "111101101101111",
    "R": "110101110101101", "S": "111100111001111", "T": "111010010010010", "U": "101101101101111", "L": "100100100100111",
    "H": "101101111101101", "V": "101101101101010", "W": "101101101111101", "Y": "101101010010010", "Z": "111001010100111",
    "K": "101101110101101", "J": "001001001101111", "Q": "111101101111001", "/": "001001010100100", "+": "000010111010000", "(": "010100100100010", ")": "010001001001010",
}


def text(buf, W, H, x, y, s, color=(255, 255, 255), scale=2):
    for ch in s:
        pat = FONT.get(ch, FONT.get(ch.upper(), FONT[" "]))
        for r in range(5):
            for c in range(3):
                if pat[r * 3 + c] == "1":
                    for dy in range(scale):
                        for dx in range(scale):
                            px, py = x + c * scale + dx, y + r * scale + dy
                            if 0 <= px < W and 0 <= py < H: buf[(py * W + px) * 4:(py * W + px) * 4 + 4] = bytes((*color, 255))
        x += 4 * scale


def _sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def _cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def _dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def _norm(a):
    l = math.sqrt(_dot(a, a)) or 1.0
    return (a[0] / l, a[1] / l, a[2] / l)


class Cam:
    """kind 'persp' (eye, target) or 'ortho' (eye, target, half-height); y is up unless `up` is given"""
    def __init__(self, kind, eye, target, W, H, up=(0, 1, 0), half=None, fov=50.0):
        self.kind, self.W, self.H = kind, W, H
        self.f = _norm(_sub(target, eye)); self.r = _norm(_cross(self.f, up)); self.u = _cross(self.r, self.f); self.eye = eye
        self.half = half; self.tan = math.tan(math.radians(fov) / 2)

    def project(self, p):
        d = _sub(p, self.eye); x, y, z = _dot(d, self.r), _dot(d, self.u), _dot(d, self.f)
        if self.kind == "ortho":
            s = self.H / 2 / self.half
            return (self.W / 2 + x * s, self.H / 2 - y * s, z, 1.0)
        if z < 1.0: return None
        s = self.H / 2 / self.tan
        return (self.W / 2 + x / z * s, self.H / 2 - y / z * s, z, 1.0 / z)


def fit_cam(kind, bmin, bmax, W, H, direction, up=(0, 1, 0), fov=50.0):
    c = tuple((bmin[k] + bmax[k]) / 2 for k in range(3))
    ext = [bmax[k] - bmin[k] for k in range(3)]
    rad = max(0.5 * math.sqrt(sum(e * e for e in ext)), 1.0)
    dn = _norm(direction)
    if kind == "ortho":
        eye = (c[0] - dn[0] * rad * 3, c[1] - dn[1] * rad * 3, c[2] - dn[2] * rad * 3)
        cam = Cam("ortho", eye, c, W, H, up, half=1.0)
        # half-height so that the projected box fits both ways
        hw = hh = 0.0
        for xs in (bmin[0], bmax[0]):
            for ys in (bmin[1], bmax[1]):
                for zs in (bmin[2], bmax[2]):
                    d = _sub((xs, ys, zs), c); hw = max(hw, abs(_dot(d, cam.r))); hh = max(hh, abs(_dot(d, cam.u)))
        cam.half = max(hh, hw * H / W) * 1.06 or 1.0
        return cam
    dist = rad / math.sin(math.radians(fov) / 2) * 0.95
    return Cam("persp", (c[0] - dn[0] * dist, c[1] - dn[1] * dist, c[2] - dn[2] * dist), c, W, H, up, fov=fov)


class Canvas:
    def __init__(self, W, H, bg=(36, 38, 46)):
        self.W, self.H = W, H
        self.px = bytearray(bytes((*bg, 255)) * (W * H))
        self.z = [1e30] * (W * H)

    def tri(self, a, b, c, tex, flat):
        W, H = self.W, self.H
        x0, y0, x1, y1, x2, y2 = a[0], a[1], b[0], b[1], c[0], c[1]
        area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
        if abs(area) < 1e-9: return
        minx = max(int(math.floor(min(x0, x1, x2))), 0); maxx = min(int(math.ceil(max(x0, x1, x2))), W - 1)
        miny = max(int(math.floor(min(y0, y1, y2))), 0); maxy = min(int(math.ceil(max(y0, y1, y2))), H - 1)
        if minx > maxx or miny > maxy: return
        inv = 1.0 / area; px, zb = self.px, self.z
        iw0, iw1, iw2 = a[3], b[3], c[3]
        if tex is not None:
            tw, th, idx, rgba, ws, wt = tex["w"], tex["h"], tex["indices"], tex["rgba"], tex["wrap_s"], tex["wrap_t"]
        for y in range(miny, maxy + 1):
            yy = y + 0.5
            for x in range(minx, maxx + 1):
                xx = x + 0.5
                w0 = ((x1 - xx) * (y2 - yy) - (x2 - xx) * (y1 - yy)) * inv
                w1 = ((x2 - xx) * (y0 - yy) - (x0 - xx) * (y2 - yy)) * inv
                w2 = 1.0 - w0 - w1
                if w0 < -1e-6 or w1 < -1e-6 or w2 < -1e-6: continue
                z = w0 * a[2] + w1 * b[2] + w2 * c[2]
                o = y * W + x
                if z >= zb[o]: continue
                if tex is not None:
                    iw = w0 * iw0 + w1 * iw1 + w2 * iw2
                    u = (w0 * a[4] + w1 * b[4] + w2 * c[4]) / iw; v = (w0 * a[5] + w1 * b[5] + w2 * c[5]) / iw
                    tx = int(math.floor(u)); ty = int(math.floor(v))
                    if ws == "clamp": tx = 0 if tx < 0 else (tw - 1 if tx >= tw else tx)
                    else:
                        q = tx % (2 * tw) if ws == "mirror" else tx % tw
                        tx = (2 * tw - 1 - q) if (ws == "mirror" and q >= tw) else q
                    if wt == "clamp": ty = 0 if ty < 0 else (th - 1 if ty >= th else ty)
                    else:
                        q = ty % (2 * th) if wt == "mirror" else ty % th
                        ty = (2 * th - 1 - q) if (wt == "mirror" and q >= th) else q
                    t = (ty * tw + tx) * 4
                    if rgba[t + 3] == 0: continue
                    px[o * 4:o * 4 + 4] = rgba[t:t + 4]
                else:
                    px[o * 4:o * 4 + 4] = bytes((*flat, 255))
                zb[o] = z

    def line(self, p, q, color):
        x0, y0, x1, y1 = int(round(p[0])), int(round(p[1])), int(round(q[0])), int(round(q[1]))
        if max(abs(x0), abs(x1), abs(y0), abs(y1)) > 20000: return
        dx, dy = abs(x1 - x0), -abs(y1 - y0); sx = 1 if x0 < x1 else -1; sy = 1 if y0 < y1 else -1; err = dx + dy
        col = bytes((*color, 255))
        while True:
            if 0 <= x0 < self.W and 0 <= y0 < self.H: self.px[(y0 * self.W + x0) * 4:(y0 * self.W + x0) * 4 + 4] = col
            if x0 == x1 and y0 == y1: break
            e2 = 2 * err
            if e2 >= dy: err += dy; x0 += sx
            if e2 <= dx: err += dx; y0 += sy


def draw_pieces(cv, cam, pieces, wire=False, textured=True):
    palette = [(200, 90, 90), (90, 170, 220), (120, 200, 120), (220, 190, 90), (190, 120, 210), (90, 200, 190)]
    for n, pc in enumerate(pieces):
        m, tex = pc["mesh"], pc.get("tex")
        pr = [cam.project(v["pos"]) for v in m["verts"]]
        tw, th = (tex["w"], tex["h"]) if tex else (1, 1)
        for a, b, c in m["tris"]:
            if pr[a] is None or pr[b] is None or pr[c] is None: continue
            if wire:
                col = palette[n % len(palette)]
                for p, q in ((a, b), (b, c), (c, a)): cv.line(pr[p], pr[q], col)
            else:
                vs = []
                for i in (a, b, c):
                    P = pr[i]; u, v = m["verts"][i]["uv_texels"]
                    vs.append((P[0], P[1], P[2], P[3], u * P[3], v * P[3]))
                cv.tri(vs[0], vs[1], vs[2], tex if textured else None, palette[n % len(palette)])


def bounds(pieces):
    pts = [v["pos"] for p in pieces for v in p["mesh"]["verts"]]
    return [min(p[k] for p in pts) for k in range(3)], [max(p[k] for p in pts) for k in range(3)]


def view_image(path, pieces, kind, direction, up, W=960, H=640, wire=False, label=None, fov=50.0, textured=True):
    bmin, bmax = bounds(pieces)
    cam = fit_cam(kind, bmin, bmax, W, H, direction, up, fov)
    cv = Canvas(W, H)
    draw_pieces(cv, cam, pieces, wire=wire, textured=textured)
    if label: text(cv.px, W, H, 8, 8, label, scale=2)
    pngio.write_rgba(path, W, H, bytes(cv.px))


def sheet(path, cells, cols, cw, ch, title=None):
    """cells: [(label, renderer(Canvas-sized args) -> bytes RGBA of cw x ch)]"""
    rows = (len(cells) + cols - 1) // cols
    W, H = cols * cw, rows * ch + (14 if title else 0)
    buf = bytearray(bytes((24, 26, 32, 255)) * (W * H))
    oy = 14 if title else 0
    if title: text(buf, W, H, 4, 3, title, scale=1)
    for n, (label, img) in enumerate(cells):
        cx, cy = (n % cols) * cw, (n // cols) * ch + oy
        for y in range(ch):
            buf[((cy + y) * W + cx) * 4:((cy + y) * W + cx + cw) * 4] = img[y * cw * 4:(y + 1) * cw * 4]
        text(buf, W, H, cx + 3, cy + 3, label, scale=1)
    pngio.write_rgba(path, W, H, bytes(buf))


def piece_thumb(piece, cw, ch):
    bmin, bmax = bounds([piece])
    cam = fit_cam("persp", bmin, bmax, cw, ch, (0.55, -0.45, 1.0), (0, 1, 0), 45.0)
    cv = Canvas(cw, ch, (44, 46, 56))
    draw_pieces(cv, cam, [piece])
    return bytes(cv.px)


def texture_thumb(tex, cw, ch):
    cv = Canvas(cw, ch, (44, 46, 56))
    if tex is None: return bytes(cv.px)
    s = max(1, min((cw - 4) // tex["w"], (ch - 14) // tex["h"]))
    ox, oy = (cw - tex["w"] * s) // 2, 12 + (ch - 12 - tex["h"] * s) // 2
    for y in range(tex["h"]):
        for x in range(tex["w"]):
            t = (y * tex["w"] + x) * 4
            c = tex["rgba"][t:t + 4]
            if c[3] == 0:
                c = bytes((90, 90, 90, 255)) if ((x // 4 + y // 4) & 1) else bytes((60, 60, 60, 255))   # transparent texel: checker
            for dy in range(s):
                for dx in range(s):
                    o = ((oy + y * s + dy) * cw + ox + x * s + dx) * 4
                    cv.px[o:o + 4] = c
    return bytes(cv.px)
