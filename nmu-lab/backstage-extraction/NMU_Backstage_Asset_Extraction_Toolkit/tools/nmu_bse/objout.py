"""OBJ / MTL writers. Coordinates are the game's, unchanged (y up). One vertex per mesh vertex, so v / vt / f indices match.
Vertex colour bytes are written as the common `v x y z r g b` extension (0..1) and in vertex_colors/*.csv unchanged."""
import os


def _fmt(x): return ("%d" % x) if float(x) == int(x) else ("%.6g" % x)


def write_obj(path, name, mesh, mtl_name=None, mtl_file=None, with_header=True, index_base=0, handle=None, tex_dims=None):
    """one piece. Returns the number of vertices written."""
    own = handle is None
    f = open(path, "w", newline="\n") if own else handle
    if with_header:
        f.write("# NMU Backstage reference asset -- game units, y up, raw: no scaling or recentring\n")
        f.write("# vertex colour bytes are written as r g b (0..1); uv = texel / texture size, v flipped (1 - v)\n")
    if mtl_file: f.write("mtllib %s\n" % mtl_file)
    f.write("o %s\n" % name)
    tw, th = tex_dims or (64, 64)
    for v in mesh["verts"]:
        x, y, z = v["pos"]
        if v["rgb"] is not None: f.write("v %s %s %s %.4f %.4f %.4f\n" % (_fmt(x), _fmt(y), _fmt(z), v["rgb"][0] / 255, v["rgb"][1] / 255, v["rgb"][2] / 255))
        else: f.write("v %s %s %s\n" % (_fmt(x), _fmt(y), _fmt(z)))
    for v in mesh["verts"]:
        u, t = v["uv_texels"]
        f.write("vt %.6f %.6f\n" % (u / tw, 1.0 - t / th))
    if mtl_name: f.write("usemtl %s\n" % mtl_name)
    for a, b, c in mesh["tris"]:
        a, b, c = a + 1 + index_base, b + 1 + index_base, c + 1 + index_base
        f.write("f %d/%d %d/%d %d/%d\n" % (a, a, b, b, c, c))
    if own: f.close()
    return mesh["nv"]


def mtl_text(name, tex_rel, comment=""):
    s = "newmtl %s\n" % name
    s += "Ka 1 1 1\nKd 1 1 1\nKs 0 0 0\nd 1\nillum 1\n"
    if comment: s += "# %s\n" % comment
    if tex_rel: s += "map_Kd %s\n" % tex_rel
    return s
