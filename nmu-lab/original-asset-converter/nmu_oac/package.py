"""Converts an NMU original-asset package (asset_manifest.json + models/*.obj + textures/indexed/*.png) part by part and checks every
result by decoding it again with the repo's existing readers (nmu_bse.aki -- the extraction toolkit's decoder) and with a transcription of the
game's own convert_mesh_points (encode.game_points)."""
import hashlib, json, os, struct, sys

from .objin import ConvertError, read_obj, read_mtl_map
from .pngin import read_indexed_png
from .encode import encode_mesh, encode_texture, build_vertices, game_points

HERE = os.path.dirname(os.path.abspath(__file__))
_BSE = os.path.normpath(os.path.join(HERE, "..", "..", "backstage-extraction", "NMU_Backstage_Asset_Extraction_Toolkit", "tools"))


def _aki():
    if _BSE not in sys.path: sys.path.insert(0, _BSE)
    from nmu_bse import aki
    return aki


def sha(b): return hashlib.sha256(b).hexdigest()


def convert_part(pkg, part, texinfo, scale, look, rgb, outdir, written, offset="zero"):
    """-> report dict for one part; writes meshes/<part>.mesh.bin (textures are written once per texture by the caller)"""
    obj = read_obj(os.path.join(pkg, part["model_path"]))
    mat = obj["material"]
    if mat != part["material"]: raise ConvertError("%s: material %s != manifest %s" % (part["part_id"], mat, part["material"]))
    if obj["object"] != part["part_id"]: raise ConvertError("%s: object name %s" % (part["part_id"], obj["object"]))
    mtl = read_mtl_map(os.path.join(pkg, part["material_path"]))
    if os.path.basename(mtl.get(mat, "")) != os.path.basename(part["texture_path"]): raise ConvertError("%s: MTL map_Kd %s does not match the manifest texture" % (part["part_id"], mtl.get(mat)))
    w, h = texinfo["size"]
    pos, texels, uverr, tris = build_vertices(obj, (w, h))
    if len(pos) != part["vertices"] or len(tris) != part["triangles"]: raise ConvertError("%s: %d v / %d t, manifest says %d / %d" % (part["part_id"], len(pos), len(tris), part["vertices"], part["triangles"]))
    lo = [min(p[k] for p in pos) for k in range(3)]; hi = [max(p[k] for p in pos) for k in range(3)]
    if lo != part["bbox_min"] or hi != part["bbox_max"]: raise ConvertError("%s: bbox %s %s != manifest" % (part["part_id"], lo, hi))
    data, info = encode_mesh(pos, texels, tris, scale=scale, rgb=rgb, look=look, offset=offset)
    path = os.path.join(outdir, "meshes", part["part_id"] + ".mesh.bin")
    os.makedirs(os.path.dirname(path), exist_ok=True); open(path, "wb").write(data); written.append(path)
    rt = roundtrip_mesh(data, pos, texels, tris, texinfo, rgb, look)
    return {"part_id": part["part_id"], "source_obj": part["model_path"], "material": mat, "texture": part["material"], "file": "meshes/%s.mesh.bin" % part["part_id"],
            "bytes": len(data), "sha256": sha(data), "vertices": len(pos), "triangles": len(tris), "bbox_min": lo, "bbox_max": hi, "encoding": info,
            "matches_manifest_candidate": _cand(part, info),
            "uv_max_texel_deviation": uverr, "header_hex": data[:8].hex(), "roundtrip": rt}


def _cand(part, info):
    c = part["encoding_candidate"]
    return (info["scale"], info["offset_units_of_16"], info["page_u"], info["page_v"]) == (c["scale"], c["offset_units_of_16"], c["texture_page_u"], c["texture_page_v"])


def roundtrip_mesh(data, pos, texels, tris, texinfo, rgb, look):
    """decode with nmu_bse.aki + the game transcription; every comparison is exact; returns {check: bool-or-value}"""
    aki = _aki(); m = aki.decode_mesh(data); g = game_points(data)
    w, h = texinfo["size"]
    c = {}
    c["counts"] = (m["nv"], m["nt"]) == (len(pos), len(tris))
    c["positions_exact"] = [tuple(v["pos"]) for v in m["verts"]] == [tuple(int(x) for x in p) for p in pos]
    c["game_positions_exact"] = [tuple(p[:3]) for p in g] == [tuple(int(x) for x in p) for p in pos]
    c["triangles_index_and_winding"] = m["tris"] == [tuple(t) for t in tris] and [tuple(t) for t in m["tri_raw"]] == [tuple(t) for t in tris]
    c["no_high_index_bits"] = m["tri_high_bits"] == [0]
    c["texels_exact"] = [tuple(v["uv_texels"]) for v in m["verts"]] == [tuple(t) for t in texels]
    c["game_st_is_texel_x32_plus_8"] = [(p[3], p[4]) for p in g] == [(t[0] * 32 + 8, t[1] * 32 + 8) for t in texels]
    c["texels_inside_picture"] = all(0 <= t[0] <= w and 0 <= t[1] <= h for t in texels)
    c["vertex_bytes"] = all(v["rgb"] == tuple(rgb) for v in m["verts"]) and all(tuple(p[5:8]) == tuple(rgb) and p[8] == 255 for p in g)
    c["flags"] = m["flag_d1_bit7"] == int(look) and m["byte3"] == 0 and not m["alt"]
    c["bad_triangles"] = m["bad_triangles"] == 0
    c["no_trailing_bytes"] = m["trailing_bytes"] == 0 and len(data) % 2 == 0
    c["plausible"] = aki.mesh_is_plausible(data)
    c["bbox"] = (m["bbox_min"], m["bbox_max"]) == ([min(p[k] for p in pos) for k in range(3)], [max(p[k] for p in pos) for k in range(3)])
    c["scale_offset_s8_ranges"] = all(-128 <= v["raw_xyz"][k] <= 127 for v in m["verts"] for k in range(3))
    return c


def roundtrip_texture(tex, pal, w, h, idx, plte_hex_expected):
    aki = _aki(); p = aki.decode_palette(pal); t = aki.decode_texture(tex, p)
    c = {}
    c["size"] = (t["w"], t["h"]) == (w, h)
    c["indices_exact"] = t["indices"] == list(idx)
    c["palette_entries_exact"] = ["%04X" % x for x in p["rgba5551"]] == plte_hex_expected
    c["opaque"] = not t["transparent_indices"] and all(x & 1 for x in p["rgba5551"][:max(idx) + 1])
    c["clamp_clamp"] = (t["wrap_s"], t["wrap_t"]) == ("clamp", "clamp")
    c["no_index_outside_palette"] = t["index_out_of_palette"] == 0
    c["no_trailing_bytes"] = t["trailing_bytes"] == 0
    c["colors_used"] = t["colors_used"]
    c["header_hex"] = t["header_hex"]
    return c


def convert_package(pkg, outdir, only=None, scale=6, look=True, rgb=(255, 255, 255), offset="zero"):
    man = json.load(open(os.path.join(pkg, "asset_manifest.json")))
    scale_arg = None if scale in (None, "auto") else int(scale)
    written, texrep, parts = [], {}, []
    wanted = [p for p in man["parts"] if only is None or p["part_id"] in only]
    if only and len(wanted) != len(only): raise ConvertError("unknown part in %s" % only)
    for part in wanted:
        tname = part["material"]
        if tname not in texrep:
            tm = man["textures"][tname]
            tpath = os.path.join(pkg, tm["indexed_texture_path"])
            if not os.path.isfile(tpath): raise ConvertError("%s: missing indexed texture %s" % (tname, tm["indexed_texture_path"]))
            w, h, idx, plte, trns = read_indexed_png(tpath)
            if [w, h] != tm["size"]: raise ConvertError("%s: PNG %dx%d != manifest %s" % (tname, w, h, tm["size"]))
            tex, pal, tinfo = encode_texture(w, h, idx, plte, trns, clamp=tm["wrap_intent"] == "clamp/clamp")
            hexes = ["%04X" % int.from_bytes(pal[2 * i:2 * i + 2], "big") for i in range(16)]
            if hexes != tm["palette_rgba5551_hex"]: raise ConvertError("%s: palette %s != manifest %s" % (tname, hexes, tm["palette_rgba5551_hex"]))
            rt = roundtrip_texture(tex, pal, w, h, idx, tm["palette_rgba5551_hex"])
            for sub, b, ext in (("textures", tex, ".tex.bin"), ("palettes", pal, ".pal.bin")):
                path = os.path.join(outdir, sub, tname + ext); os.makedirs(os.path.dirname(path), exist_ok=True); open(path, "wb").write(b); written.append(path)
            texrep[tname] = {"texture_file": "textures/%s.tex.bin" % tname, "palette_file": "palettes/%s.pal.bin" % tname, "texture_bytes": len(tex), "palette_bytes": len(pal),
                             "texture_sha256": sha(tex), "palette_sha256": sha(pal), "encoding": tinfo, "palette_rgba5551_hex": hexes, "roundtrip": rt, "_w": w, "_h": h}
        parts.append(convert_part(pkg, part, {"size": [texrep[tname]["_w"], texrep[tname]["_h"]]}, scale_arg, look, rgb, outdir, written, offset))
    for t in texrep.values(): t.pop("_w"); t.pop("_h")
    failed = [(p["part_id"], k) for p in parts for k, v in p["roundtrip"].items() if v is False]
    failed += [(n, k) for n, t in texrep.items() for k, v in t["roundtrip"].items() if v is False]
    rep = {"converter": "nmu_oac 0.1.0", "asset_id": man["asset_id"], "asset_version": man["version"], "scale_requested": "auto" if scale_arg is None else scale_arg, "offset_mode": offset,
           "parts": parts, "textures": texrep, "draw_order_from_scene_layout": json.load(open(os.path.join(pkg, "scene_layout.json")))["part_order"],
           "roundtrip_failures": failed, "static_roundtrip_pass": not failed,
           "status": "STATIC CONVERSION + DECODE ROUND TRIP ONLY - NOT VERIFIED IN GAME"}
    json.dump(rep, open(os.path.join(outdir, "conversion_report.json"), "w"), indent=1)
    return rep
