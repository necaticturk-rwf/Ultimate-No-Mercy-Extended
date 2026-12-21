"""A strict reader for one original part: one OBJ object, one material, triangles only, one VT per vertex.
It never triangulates, merges or repairs: anything else raises ConvertError."""
import os


class ConvertError(Exception): pass


def read_obj(path):
    v, vt, faces, mtllib, mats, objs = [], [], [], None, [], []
    for n, line in enumerate(open(path, encoding="utf-8"), 1):
        t = line.split("#")[0].split()
        if not t: continue
        k = t[0]
        try:
            if k == "v":
                if len(t) != 4: raise ConvertError("%s:%d: vertex colours / w are not supported" % (path, n))
                v.append(tuple(float(x) for x in t[1:4]))
            elif k == "vt": vt.append((float(t[1]), float(t[2])))
            elif k == "f":
                if len(t) != 4: raise ConvertError("%s:%d: face with %d corners (triangles only; no triangulation guess)" % (path, n, len(t) - 1))
                c = []
                for tok in t[1:]:
                    s = tok.split("/")
                    if len(s) < 2 or not s[0] or not s[1]: raise ConvertError("%s:%d: face corner '%s' needs v/vt" % (path, n, tok))
                    a, b = int(s[0]), int(s[1])
                    if a < 1 or b < 1: raise ConvertError("%s:%d: relative or zero index" % (path, n))
                    c.append((a - 1, b - 1))
                faces.append(tuple(c))
            elif k == "mtllib": mtllib = t[1]
            elif k == "usemtl": mats.append(t[1])
            elif k == "o": objs.append(t[1])
            elif k in ("g", "s", "vn", "l", "p", "vp"): pass
            else: raise ConvertError("%s:%d: unsupported statement '%s'" % (path, n, k))
        except (ValueError, IndexError):
            raise ConvertError("%s:%d: cannot parse '%s'" % (path, n, line.strip()))
    if len(set(mats)) != 1 or len(mats) != 1: raise ConvertError("%s: exactly one usemtl is required (found %s)" % (path, mats))
    if len(objs) != 1: raise ConvertError("%s: exactly one object is required (found %s)" % (path, objs))
    for f in faces:
        for a, b in f:
            if a >= len(v): raise ConvertError("%s: face index %d past %d vertices" % (path, a + 1, len(v)))
            if b >= len(vt): raise ConvertError("%s: face texture index %d past %d vt" % (path, b + 1, len(vt)))
    return {"path": path, "object": objs[0], "material": mats[0], "mtllib": mtllib, "v": v, "vt": vt, "faces": faces}


def read_mtl_map(path):
    """-> {material: map_Kd path as written}"""
    out, cur = {}, None
    for line in open(path, encoding="utf-8"):
        t = line.split("#")[0].split()
        if not t: continue
        if t[0] == "newmtl": cur = t[1]
        elif t[0] == "map_Kd" and cur: out[cur] = t[1]
    return out
