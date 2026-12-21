"""Extraction driver. See ../../README and documentation/. Usage (the .bat files call this):

  python -I -m nmu_bse.extract [--rom FILE] [--roms-dir DIR ...] [--snapshot FILE.rdram.bin] [--out DIR]
                               [--rooms Locker_Room,Pool_Hall,Hallway] [--names FILE.json] [--no-previews] [--force]

Reads only; writes only into --out. Nothing from the game is ever written next to the tool."""
import argparse, csv, json, os, shutil, struct, sys, time, traceback
from . import TOOLKIT_VERSION, romfs, scene_tables as st, aki, objout, pngio, render

GROUP_ORDER = ("main", "extra", "single", "break", "animated_a", "animated_b")
DEFAULT_ROOMS = ("Locker_Room",)
ALL_ROOMS = ("Locker_Room", "Pool_Hall", "Hallway")


def hx(v, w=4): return "0x%0*X" % (w, v)


def mkdirs(root, *names):
    for n in names: os.makedirs(os.path.join(root, n), exist_ok=True)


def write_json(path, obj):
    with open(path, "w", encoding="utf-8", newline="\n") as f: json.dump(obj, f, indent=1, ensure_ascii=False); f.write("\n")


def hints(m):
    lo, hi = m["bbox_min"], m["bbox_max"]; ext = [hi[k] - lo[k] for k in range(3)]
    h = []
    if m["nv"] and ext[1] == 0: h.append("all vertices at one height (flat horizontal surface)")
    elif m["nv"] and (ext[0] == 0 or ext[2] == 0) and ext[1] > 0: h.append("flat vertical surface")
    return {"extent": ext, "observations_only_not_names": h}


def extract_room(out_root, room, files, mem, names, previews, log):
    stage, idx = st.ROOMS[room]
    log("== %s (stage %d, close-scene index %d)" % (room, stage, idx))
    cache_ok = {}
    def plausible(i):
        if i not in cache_ok:
            d = files.get(i); cache_ok[i] = bool(d) and aki.mesh_is_plausible(d)
        return cache_ok[i]
    sc = st.read_scene(mem, idx, plausible_mesh=plausible, nfiles=files.count)
    root = os.path.join(out_root, room)
    mkdirs(root, "original_meshes", "models", "textures", os.path.join("textures", "raw"), os.path.join("textures", "indexed"), "palettes", "vertex_colors", "assembled", "previews")
    pieces = []
    for g in sorted(sc["groups"], key=lambda g: GROUP_ORDER.index(g["name"])):
        for p in g["pieces"]:
            pieces.append({"group": g["name"], "order": p["order"], "mesh_id": p["mesh"], "pal_id": p["pal"], "tex_id": p["pal"] + 1, "group_tag": g["tag"]})
    if not pieces:
        log("   no pieces were readable: " + "; ".join(sc["notes"])); write_json(os.path.join(root, "scene_layout.json"), sc); return {"room": room, "pieces": 0, "notes": sc["notes"]}
    # ---- raw files and decoded data (each file once) ----
    meshes, texs, pals = {}, {}, {}
    manifest_assets, warnings = [], list(sc["notes"])
    for pc in pieces:
        mid, pid, tid = pc["mesh_id"], pc["pal_id"], pc["tex_id"]
        if mid not in meshes:
            d = files.get(mid)
            if d is None: meshes[mid] = {"raw": None, "err": "file %s has no bytes" % hx(mid)}; warnings.append(meshes[mid]["err"]); continue
            open(os.path.join(root, "original_meshes", "mesh_%s.bin" % hx(mid)), "wb").write(d)
            try: meshes[mid] = {"raw": d, "mesh": aki.decode_mesh(d), "info": files.info(mid)}
            except ValueError as e: meshes[mid] = {"raw": d, "err": str(e)}; warnings.append("mesh %s: %s" % (hx(mid), e))
        if pid not in pals:
            d = files.get(pid)
            if d is None: pals[pid] = {"raw": None, "err": "palette file %s has no bytes" % hx(pid)}; warnings.append(pals[pid]["err"])
            else:
                open(os.path.join(root, "palettes", "pal_%s.bin" % hx(pid)), "wb").write(d)
                pl = aki.decode_palette(d); pals[pid] = {"raw": d, "pal": pl, "info": files.info(pid)}
                write_json(os.path.join(root, "palettes", "pal_%s.json" % hx(pid)), {"file": hx(pid), "entries": pl["entries"], "rgba5551_hex": ["0x%04X" % c for c in pl["rgba5551"]],
                           "rgba8": pl["rgba8"], "alpha_bit_0_means": "transparent (RGBA5551 bit 0)", "expansion": "5 -> 8 bits by bit replication (c << 3 | c >> 2); the 5-bit values are in rgba5551_hex"})
        if tid not in texs:
            d = files.get(tid)
            if d is None: texs[tid] = {"raw": None, "err": "texture file %s has no bytes" % hx(tid)}; warnings.append(texs[tid]["err"])
            else:
                open(os.path.join(root, "textures", "raw", "tex_%s.bin" % hx(tid)), "wb").write(d); texs[tid] = {"raw": d, "info": files.info(tid), "decoded": {}}
    def texture_for(pc):
        t, p = texs.get(pc["tex_id"]), pals.get(pc["pal_id"])
        if not t or not t.get("raw") or not p or not p.get("raw"): return None, None
        key = pc["pal_id"]
        if key not in t["decoded"]:
            try:
                tx = aki.decode_texture(t["raw"], p["pal"]); name = "tex_%s_pal_%s" % (hx(pc["tex_id"]), hx(pc["pal_id"]))
                pngio.write_rgba(os.path.join(root, "textures", name + ".png"), tx["w"], tx["h"], tx["rgba"])
                if tx["bits"] <= 8: pngio.write_indexed(os.path.join(root, "textures", "indexed", name + "_indexed.png"), tx["w"], tx["h"], tx["indices"], p["pal"]["rgba8"][:256] + [(0, 0, 0, 0)] * max(0, 1 - p["pal"]["entries"]))
                tx["png"] = "textures/%s.png" % name; tx["indexed_png"] = "textures/indexed/%s_indexed.png" % name; tx["name"] = name
                t["decoded"][key] = tx
            except ValueError as e:
                t["decoded"][key] = {"err": str(e)}; warnings.append("texture %s with palette %s: %s" % (hx(pc["tex_id"]), hx(pc["pal_id"]), e))
        tx = t["decoded"][key]
        return (tx if "err" not in tx else None), tx
    # ---- per-piece OBJ / MTL / vertex colours ----
    rend = []; assembled = []; used_names = set(); sem_copies = []
    for n, pc in enumerate(pieces):
        base = "%s_%02d_mesh_%s" % (pc["group"], pc["order"], hx(pc["mesh_id"]))
        m = meshes[pc["mesh_id"]]; tx, txr = texture_for(pc)
        asset = {"piece_id": base, "group": pc["group"], "order_in_group": pc["order"], "global_draw_index": n, "group_tag": pc["group_tag"],
                 "original_ids": {"mesh_file": pc["mesh_id"], "palette_file": pc["pal_id"], "texture_file": pc["tex_id"]},
                 "original_ids_hex": {"mesh_file": hx(pc["mesh_id"]), "palette_file": hx(pc["pal_id"]), "texture_file": hx(pc["tex_id"])},
                 "files": {"original_mesh": "original_meshes/mesh_%s.bin" % hx(pc["mesh_id"]), "original_palette": "palettes/pal_%s.bin" % hx(pc["pal_id"]),
                           "original_texture": "textures/raw/tex_%s.bin" % hx(pc["tex_id"])}, "semantic_name": None, "conversion": {}}
        if "mesh" not in m:
            asset["conversion"] = {"status": "raw only", "reason": m.get("err")}; manifest_assets.append(asset); continue
        me = m["mesh"]
        mat = "mat_%s" % (tx["name"] if tx else "none_%s" % hx(pc["pal_id"]))
        wrap_note = ("wrap s=%s t=%s" % (tx["wrap_s"], tx["wrap_t"])) if tx else "no texture decoded"
        objp = os.path.join(root, "models", base + ".obj"); mtlp = os.path.join(root, "models", base + ".mtl")
        dims = (tx["w"], tx["h"]) if tx else (64, 64)
        objout.write_obj(objp, base, me, mat, base + ".mtl", tex_dims=dims)
        open(mtlp, "w", newline="\n").write(objout.mtl_text(mat, ("../" + tx["png"]) if tx else None, wrap_note))
        with open(os.path.join(root, "vertex_colors", base + ".csv"), "w", newline="") as f:
            w = csv.writer(f); w.writerow(["vertex", "r_byte", "g_byte", "b_byte", "r_signed", "g_signed", "b_signed", "note"])
            for i, v in enumerate(me["verts"]):
                if v["rgb"] is None: w.writerow([i, "", "", "", "", "", "", "alt mesh: no colour bytes (bytes 5-7 hold the 16-bit v / extra byte %s)" % v["alt_extra_byte"]])
                else: w.writerow([i, *v["rgb"], *[aki.s8(c) for c in v["rgb"]], ""])
        asset["files"].update({"obj": "models/%s.obj" % base, "mtl": "models/%s.mtl" % base, "vertex_colors_csv": "vertex_colors/%s.csv" % base})
        if tx: asset["files"].update({"texture_png": tx["png"], "texture_indexed_png": tx["indexed_png"]})
        asset.update({"vertex_count": me["nv"], "triangle_count": me["nt"], "bbox_min": me["bbox_min"], "bbox_max": me["bbox_max"], "original_scale": me["scale"],
                      "offset_units_of_16": me["offset16"], "mesh_flags": {"d0_bit7_alt": me["flag_d0_bit7"], "d1_bit7": me["flag_d1_bit7"], "d3": me["byte3"], "texture_page_u": me["page_u"], "texture_page_v": me["page_v"]},
                      "triangle_index_high_bits_seen": me["tri_high_bits"], "bad_triangles": me["bad_triangles"], "trailing_bytes": me["trailing_bytes"], "mesh_header_hex": me["header_hex"],
                      "vertex_colors": "raw bytes kept (CSV); alt meshes have none", "hints": hints(me), "material": mat,
                      "texture": ({"size": [tx["w"], tx["h"]], "bits_per_pixel": tx["bits"], "palette_entries": tx["palette_entries"], "indices_used": tx["colors_used"],
                                   "distinct_rgba5551_used": tx["distinct_rgba5551_used"], "wrap_s": tx["wrap_s"], "wrap_t": tx["wrap_t"], "header_hex": tx["header_hex"],
                                   "transparent_indices_used": tx["transparent_indices"], "trailing_bytes": tx["trailing_bytes"]} if tx else None)})
        asset["conversion"] = {"status": "converted" if tx or not txr else "mesh converted; texture failed", "geometry": "complete", "uv": "complete (texel / size, v flipped)",
                               "vertex_colors": "complete (raw bytes)", "texture": "complete" if tx else (txr or {}).get("err", "none")}
        manifest_assets.append(asset)
        rend.append({"mesh": me, "tex": tx, "label": "%s%02d %s" % (pc["group"][:1].upper(), pc["order"], hx(pc["mesh_id"])[2:]), "piece": base}); assembled.append((base, me, mat, tx))
        key = hx(pc["mesh_id"]).lower()
        if names.get(key):
            nm = names[key]; k = 1; fn = nm
            while fn in used_names: k += 1; fn = "%s_%02d" % (nm, k)
            used_names.add(fn); os.makedirs(os.path.join(root, "models", "semantic"), exist_ok=True)
            shutil.copyfile(objp, os.path.join(root, "models", "semantic", fn + ".obj")); shutil.copyfile(mtlp, os.path.join(root, "models", "semantic", fn + ".mtl"))
            asset["semantic_name"] = fn; sem_copies.append(fn)
    # ---- assembled OBJ (all pieces in the game's draw order; the scene place / turn is NOT applied) ----
    mtl_lines = []
    with open(os.path.join(root, "assembled", room + "_assembled.obj"), "w", newline="\n") as f:
        f.write("# %s: every piece in the game's draw order (main, extra, single, break, animated). Raw model space; the scene place/turn (scene_layout.json) is NOT applied.\n" % room)
        f.write("mtllib %s_assembled.mtl\n" % room)
        vbase = 0; seen_mtl = set()
        for base, me, mat, tx in assembled:
            f.write("g %s\n" % base)
            for v in me["verts"]:
                x, y, z = v["pos"]
                f.write(("v %s %s %s %.4f %.4f %.4f\n" % (objout._fmt(x), objout._fmt(y), objout._fmt(z), *[c / 255 for c in v["rgb"]])) if v["rgb"] else ("v %s %s %s\n" % (objout._fmt(x), objout._fmt(y), objout._fmt(z))))
            tw, th = (tx["w"], tx["h"]) if tx else (64, 64)
            for v in me["verts"]: f.write("vt %.6f %.6f\n" % (v["uv_texels"][0] / tw, 1.0 - v["uv_texels"][1] / th))
            f.write("usemtl %s\n" % mat)
            for a, b, c in me["tris"]: f.write("f %d/%d %d/%d %d/%d\n" % (a + 1 + vbase, a + 1 + vbase, b + 1 + vbase, b + 1 + vbase, c + 1 + vbase, c + 1 + vbase))
            vbase += me["nv"]
            if mat not in seen_mtl:
                seen_mtl.add(mat); mtl_lines.append(objout.mtl_text(mat, ("../" + tx["png"]) if tx else None))
    open(os.path.join(root, "assembled", room + "_assembled.mtl"), "w", newline="\n").write("\n".join(mtl_lines))
    # ---- previews ----
    pv = []
    if previews and rend:
        t0 = time.time(); P = os.path.join(root, "previews")
        try:
            render.view_image(os.path.join(P, "perspective.png"), rend, "persp", (0.35, -0.5, -1.0), (0, 1, 0), label="PERSPECTIVE FROM +Z  X RIGHT")
            render.view_image(os.path.join(P, "top.png"), rend, "ortho", (0, -1, 0), (0, 0, -1), label="TOP  X RIGHT  Z DOWN")
            render.view_image(os.path.join(P, "front.png"), rend, "ortho", (0, 0, -1), (0, 1, 0), label="FRONT FROM +Z  X RIGHT  Y UP")
            render.view_image(os.path.join(P, "wireframe.png"), rend, "persp", (0.35, -0.5, -1.0), (0, 1, 0), wire=True, label="WIREFRAME  COLOUR PER PIECE")
            cw, ch = 220, 170
            render.sheet(os.path.join(P, "asset_sheet.png"), [(r["label"], render.piece_thumb(r, cw, ch)) for r in rend], 5, cw, ch, "PIECES G:GROUP INITIAL  NN:ORDER  MESH ID HEX")
            tcells, seen = [], set()
            for pc in pieces:
                key = (pc["tex_id"], pc["pal_id"])
                if key in seen: continue
                seen.add(key); _, txr = texture_for(pc)
                tcells.append(("T%s P%s" % (hx(pc["tex_id"])[2:], hx(pc["pal_id"])[2:]), render.texture_thumb(txr if txr and "err" not in txr else None, 200, 180)))
            render.sheet(os.path.join(P, "texture_sheet.png"), tcells, 5, 200, 180, "TEXTURES  T:TEXTURE FILE  P:PALETTE FILE  (ORIGINAL SIZE x INTEGER ZOOM)")
            pv = ["previews/%s.png" % n for n in ("perspective", "top", "front", "wireframe", "asset_sheet", "texture_sheet")]
            log("   previews: %.1fs" % (time.time() - t0))
        except Exception as e:
            warnings.append("previews failed: %r" % e); log("   previews failed: " + traceback.format_exc())
    # ---- layout, manifest ----
    layout = {"room": room, "stage": stage, "close_scene_index": idx, "memory_source": mem.kind, "scene": sc,
              "draw_order": "main, extra, single, break, animated_a, animated_b as the builder loads them; inside a group the list order. The game has no depth buffer between pieces. "
                            "Group 'draw_depth_value' is what the builder stores in each group's draw object (+0x24); how the engine sorts with it is NOT verified.",
              "object_positions_and_rotations": "No per-piece transform exists in the close-scene tables: every mesh carries its own position in its vertices (scale + offset in the file header). "
                                                "The only scene-level transform is the place (x, y, z, turn) above and the extra group's offset.",
              "semantic_names_applied": sem_copies}
    write_json(os.path.join(root, "scene_layout.json"), layout)
    tot_v = sum(a.get("vertex_count", 0) for a in manifest_assets); tot_t = sum(a.get("triangle_count", 0) for a in manifest_assets)
    man = {"toolkit": TOOLKIT_VERSION, "room": room, "stage": stage, "close_scene_index": idx, "memory_source": mem.kind, "piece_count": len(manifest_assets),
           "unique_mesh_files": len({a["original_ids"]["mesh_file"] for a in manifest_assets}), "total_vertices": tot_v, "total_triangles": tot_t,
           "previews": pv, "warnings": warnings, "assets": manifest_assets,
           "units": "game units, unchanged; y up; see documentation/NMU_NATIVE_ASSET_REFERENCE.md"}
    write_json(os.path.join(root, "asset_manifest.json"), man)
    log("   %d pieces, %d unique meshes, %d vertices, %d triangles, %d warnings" % (len(manifest_assets), man["unique_mesh_files"], tot_v, tot_t, len(warnings)))
    return {"room": room, "pieces": len(manifest_assets), "manifest": man}


def measured_summary(results, meta):
    L = ["# MEASURED SUMMARY (generated by the extraction run on this computer)", "",
         "Source: %s; ROM SHA-1 %s (%s); table source: %s; toolkit %s." % (meta["rom_name"], meta["sha1"], "matches WWF No Mercy (USA) Rev 1" if meta["sha_ok"] else "DOES NOT match Rev 1 -- values unverified", meta["mem"], TOOLKIT_VERSION), ""]
    for r in results:
        L += ["## %s%s" % (r["room"], " (from an earlier run)" if r.get("earlier") else ""), ""]
        if not r.get("manifest"): L += ["No pieces extracted: %s" % "; ".join(r.get("notes", [])), ""]; continue
        m = r["manifest"]
        L += ["Pieces: %d, unique mesh files: %d, vertices: %d, triangles: %d" % (m["piece_count"], m["unique_mesh_files"], m["total_vertices"], m["total_triangles"]), "",
              "| # | piece | mesh | pal/tex | v | tri | scale | bbox min | bbox max | texture | colours used / palette | wrap |", "|---|---|---|---|---|---|---|---|---|---|---|---|"]
        for a in m["assets"]:
            t = a.get("texture") or {}
            L.append("| %d | %s | %s | %s/%s | %s | %s | %s | %s | %s | %s | %s | %s |" % (a["global_draw_index"], a["piece_id"], a["original_ids_hex"]["mesh_file"], a["original_ids_hex"]["palette_file"], a["original_ids_hex"]["texture_file"],
                     a.get("vertex_count", "-"), a.get("triangle_count", "-"), a.get("original_scale", "-"), a.get("bbox_min", "-"), a.get("bbox_max", "-"),
                     "%dx%d %d-bit" % (t["size"][0], t["size"][1], t["bits_per_pixel"]) if t else "-", ("%s / %s" % (t["indices_used"], t["palette_entries"])) if t else "-", ("%s/%s" % (t["wrap_s"], t["wrap_t"])) if t else "-"))
        flags = sorted({(a["mesh_flags"]["d0_bit7_alt"], a["mesh_flags"]["d1_bit7"], a["mesh_flags"]["d3"]) for a in m["assets"] if "mesh_flags" in a})
        L += ["", "Observed values of fields whose meaning is unknown (alt, d1 bit 7, d3): %s" % flags, ""]
        if m["warnings"]: L += ["Warnings:"] + ["* " + w for w in m["warnings"]] + [""]
    return "\n".join(L) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description="NMU Backstage Asset Extraction")
    ap.add_argument("--rom"); ap.add_argument("--roms-dir", action="append", default=[]); ap.add_argument("--snapshot")
    ap.add_argument("--out", default="NMU_Backstage_Reference_Assets"); ap.add_argument("--rooms", default=",".join(DEFAULT_ROOMS))
    ap.add_argument("--names"); ap.add_argument("--no-previews", action="store_true"); ap.add_argument("--force", action="store_true")
    ap.add_argument("--file-table", help="TABLE,ENTRIES,BASE (hex ok) to override the Rev 1 file table, for tests only")
    a = ap.parse_args(argv)
    logf = []
    def log(s): print(s); logf.append(s)
    here = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))      # the toolkit folder
    # ROM
    if a.rom:
        rom = romfs.read_rom(a.rom); rom_name = os.path.basename(a.rom)
    else:
        p, rom, seen = romfs.find_rom(a.roms_dir)
        if rom is None:
            log("ERROR: no WWF No Mercy (USA) (Rev 1) ROM (SHA-1 %s) found in: %s" % (romfs.NM_REV1_SHA1, ", ".join(a.roms_dir) or "(no folder given)"))
            for q, h in seen: log("   looked at %s  SHA-1 %s" % (q, h))
            return 2
        rom_name = os.path.basename(p)
    h = romfs.sha1(rom); sha_ok = h == romfs.NM_REV1_SHA1
    log("ROM: %s  SHA-1 %s  %s" % (rom_name, h, "= No Mercy Rev 1" if sha_ok else "!! NOT No Mercy (USA) Rev 1"))
    if not sha_ok and not a.force:
        log("ERROR: the file table and the table addresses were measured on Rev 1 only. Use that ROM (or --force to try anyway)."); return 2
    ft = tuple(int(x, 0) for x in a.file_table.split(",")) if a.file_table else romfs.NM_REV1_TABLE
    try: files = romfs.RomFiles(rom, *ft)
    except ValueError as e: log("ERROR: " + str(e)); return 2
    # tables
    mems = []
    if a.snapshot:
        mems.append(st.Mem(st.SnapshotImage(open(a.snapshot, "rb").read())))
    mems.append(st.Mem(st.RomImage(rom)))
    for m in mems:
        ok, msg = st.sanity(m, files.count); log("tables from %s: %s" % (m.kind, msg))
    mem = next((m for m in mems if st.sanity(m, files.count)[0]), None)
    if mem is None:
        log("ERROR: the scene tables are not readable from the ROM (the main segment may sit elsewhere in this ROM) and no valid snapshot was given."); log("       Run the NMU Cutscene Lab's '1 - Take a snapshot.bat' and drag the .rdram.bin onto this toolkit's .bat file."); return 3
    if len(mems) == 2 and all(st.sanity(m, files.count)[0] for m in mems):
        g = lambda m, off, sz, i: (m.u32 if sz == 4 else m.s16)(st.TBL + off + sz * i)
        diffs = sum(1 for i in range(10, 15) for off, sz in ((0x2280, 4), (0x22F8, 4), (0x2334, 2)) if g(mems[0], off, sz, i) != g(mems[1], off, sz, i))
        log("table cross-check (snapshot vs ROM, backstage indices 10-14, main group): %s" % ("identical" if diffs == 0 else "%d differing values" % diffs))
    rooms = [r.strip() for r in a.rooms.split(",") if r.strip()]
    for r in rooms:
        if r not in st.ROOMS: log("ERROR: unknown room %s (known: %s)" % (r, ", ".join(st.ROOMS))); return 2
    out = a.out; os.makedirs(out, exist_ok=True)
    names = {}
    if a.names and os.path.exists(a.names): names = {k.lower(): v for k, v in json.load(open(a.names, encoding="utf-8")).items() if not k.startswith("_")}
    results = []
    for r in rooms:
        rn = dict(names); sp = os.path.join(out, r, "semantic_names.json")
        if os.path.exists(sp): rn.update({k.lower(): v for k, v in json.load(open(sp, encoding="utf-8")).items() if not k.startswith("_")})
        try: results.append(extract_room(out, r, files, mem, rn, not a.no_previews, log))
        except Exception: log("ERROR in %s:\n%s" % (r, traceback.format_exc())); results.append({"room": r, "pieces": 0, "notes": ["exception: see run_log.txt"]})
        # a semantic_names.json template, once
        sp = os.path.join(out, r, "semantic_names.json")
        if not os.path.exists(sp) and os.path.isdir(os.path.join(out, r)):
            write_json(sp, {"_help": "Fill in after looking at previews/asset_sheet.png: {\"0x04A2\": \"locker\"}. Re-run the .bat: copies are written to models/semantic/. Only name a piece when it really is that object; leave the rest."})
    # docs + tools + readme into the output (not game data)
    docs = os.path.join(out, "documentation"); os.makedirs(docs, exist_ok=True)
    src = os.path.join(here, "documentation")
    if os.path.isdir(src):
        for f in os.listdir(src):
            if f.endswith(".md"): shutil.copyfile(os.path.join(src, f), os.path.join(docs, f))
    meta = {"rom_name": rom_name, "sha1": h, "sha_ok": sha_ok, "mem": mem.kind}
    allres = []                       # every room that has results here: this run's, else the earlier run's manifest (rooms are never dropped)
    for r in st.ROOMS:
        cur = next((x for x in results if x["room"] == r), None)
        mp = os.path.join(out, r, "asset_manifest.json")
        if cur is not None and cur.get("manifest"): allres.append(cur)
        elif cur is None and os.path.exists(mp): allres.append({"room": r, "pieces": 1, "earlier": True, "manifest": json.load(open(mp, encoding="utf-8"))})
        elif cur is not None: allres.append(cur)
    open(os.path.join(docs, "MEASURED_SUMMARY.md"), "w", encoding="utf-8", newline="\n").write(measured_summary(allres, meta))
    tdst = os.path.join(out, "tools")
    if os.path.isdir(tdst): shutil.rmtree(tdst)
    shutil.copytree(os.path.join(here, "tools"), tdst, ignore=shutil.ignore_patterns("__pycache__", "*.pyc"))
    rd = os.path.join(here, "OUTPUT_README.md")
    if os.path.exists(rd): shutil.copyfile(rd, os.path.join(out, "README.md"))
    with open(os.path.join(out, "run_log.txt"), "a", encoding="utf-8", newline="\n") as lf:     # appended: an earlier run's log stays
        lf.write("\n===== run %s, rooms: %s, toolkit %s =====\n" % (time.strftime("%Y-%m-%d %H:%M:%S"), ",".join(rooms), TOOLKIT_VERSION) + "\n".join(logf) + "\n")
    log("Done. Output: %s" % os.path.abspath(out))
    return 0 if all(r.get("pieces") for r in results) else 4


if __name__ == "__main__":
    sys.exit(main())
