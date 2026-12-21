#!/usr/bin/env python3
"""NMU Asset Smoke Test (M5.2.3A): the static checks (nothing here runs the game).

    python3 nmu-lab/asset-smoke/tools/check.py --build BUILD_DIR [--report FILE]

BUILD_DIR is what build.sh wrote (files/*.nrm, data/<variant>/conv). Checks:
  1  the seven add-on files exist; each is a version 1 mod symbol file with exactly the two hooks (func_800012B0 entry,
     func_8010DD38 entry), both places compiled into 0.87.0's converted code, no replacement / export / callback / event, one
     import (recomp_arcade_heap_note); manifest id nmu_asset_smoke
  2  the three data variants differ from std in ONE setting each (nolook: the header's WM_LOOK bit only; rgb200: the vertex
     colour bytes only); textures and palettes identical in all three
  3  the data the add-on embeds: 7 meshes, 168 vertices, 84 triangles, 4 textures, 4 palettes, every mesh <= the game's mesh buffer
  4  the three stories compile with both of the game's story compilers to the same bytes, every directing block is well formed,
     they use only POS, CAM and GLIDE, every camera eye lies inside the range of the room's own native eyes
"""
import json, os, re, struct, sys, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
REPO = os.path.abspath(os.path.join(ROOT, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "nmu-lab", "phase2", "tools"))
sys.path.insert(0, os.path.join(REPO, "nmu-lab", "directing", "tools"))
import storylib  # noqa: E402
import check as dcheck  # noqa: E402  (the Directing add-on's own checker: its functions, unchanged)

NAMES = ["off", "single_std", "single_nolook", "single_rgb200", "full_std", "full_nolook", "full_rgb200"]
VARS = ("std", "nolook", "rgb200")
HOOK_VRAMS = {0x800012B0, 0x8010DD38}
IMPORTS = {"recomp_arcade_heap_note"}
EYE_X, EYE_Y, EYE_Z = (-119, 409), (76, 268), (-379, 445)      # the Locker Room's native eyes (data/backstage_geometry.json)
STORIES = ["nmu_m523a_s1_fixed_views.json", "nmu_m523a_s2_sweeps.json", "nmu_m523a_s3_scale.json"]
KINDS_OK = {1: "POS", 2: "CAM", 6: "GLIDE"}


def nrm_errors(path):
    z = zipfile.ZipFile(path)
    data = z.read("mod_syms.bin")
    if data[:8] != b"N64RSYMS" or struct.unpack_from("<I", data, 8)[0] != 1:
        return ["not a version 1 mod symbol file"]
    (sections, deps, imports, dep_events, repl, exports, callbacks, events, hooks, strings) = struct.unpack_from("<10I", data, 12)
    at = 12 + 40 + strings
    for _ in range(sections):
        nf, nr = struct.unpack_from("<2I", data, at + 20)
        at += 28 + 8 * nf + 16 * nr
    at += 12 * deps + 12 * imports + 12 * dep_events + 16 * repl + 12 * exports + 8 * callbacks + 8 * events
    got = {struct.unpack_from("<4I", data, at + 16 * i)[1:4] for i in range(hooks)}
    at += 16 * hooks
    errs = []
    if at != len(data):
        errs.append("mod_syms.bin did not read as expected")
    if repl or exports or callbacks or events:
        errs.append("replacements %d, exports %d, callbacks %d, events %d: all must be 0" % (repl, exports, callbacks, events))
    names = {n for n in IMPORTS if n.encode() in data}
    if imports != 1 or names != IMPORTS:
        errs.append("imports %d (%s), expected exactly %s" % (imports, ", ".join(sorted(names)) or "-", ", ".join(sorted(IMPORTS))))
    if {h[1] for h in got} != HOOK_VRAMS or len(got) != 2 or any(h[2] != 0 for h in got):
        errs.append("hooks %s, expected the entries of %s" % (sorted(got), sorted("%08X" % v for v in HOOK_VRAMS)))
    places = dcheck.compiled_places()
    for h in sorted(got):
        if h not in places:
            errs.append("hook %08X is not a place compiled into the converted game code: it would never run" % h[1])
    man = json.loads(z.read("mod.json"))
    if man.get("id") != "nmu_asset_smoke" or man.get("game_id") != "wwfnomercy":
        errs.append("manifest id / game_id")
    return errs


def mesh_files(build, v):
    d = os.path.join(build, "data", v, "conv", "meshes")
    return {n: open(os.path.join(d, n), "rb").read() for n in sorted(os.listdir(d))}


def main(argv):
    build, report = os.path.join(ROOT, "build"), None
    i = 0
    while i < len(argv):
        if argv[i] == "--build": build = argv[i + 1]
        elif argv[i] == "--report": report = argv[i + 1]
        else: raise SystemExit("check.py: unknown argument %r" % argv[i])
        i += 2
    lines, bad = ["NMU Asset Smoke Test M5.2.3A: static checks (no game run)", ""], 0

    def res(ok, text):
        nonlocal bad
        lines.append(("PASS  " if ok else "FAIL  ") + text)
        if not ok: bad += 1

    # 1 the add-on files
    for n in NAMES:
        p = os.path.join(build, "files", n + ".nrm")
        if not os.path.exists(p):
            res(False, "%s.nrm exists" % n); continue
        errs = nrm_errors(p)
        res(not errs, "%s.nrm (%d bytes): two hooks (func_800012B0, func_8010DD38) compiled in, one import, no replacement%s" % (
            n, os.path.getsize(p), "" if not errs else ": " + "; ".join(errs)))
    # 2 the variants
    m = {v: mesh_files(build, v) for v in VARS}
    names = list(m["std"])
    ok_look = ok_rgb = True
    for n in names:
        a, b, c = m["std"][n], m["nolook"][n], m["rgb200"][n]
        nv = a[1] & 0x7F
        d1 = [k for k in range(len(a)) if a[k] != b[k]]
        ok_look &= len(a) == len(b) and d1 == [1] and (a[1] & 0x80) and not (b[1] & 0x80) and (a[1] & 0x7F) == (b[1] & 0x7F)
        d2 = [k for k in range(len(a)) if a[k] != c[k]]
        allowed = {8 + 8 * j + q for j in range(nv) for q in (5, 6, 7)}
        ok_rgb &= len(a) == len(c) and set(d2) <= allowed and len(d2) == len(allowed) and all(c[k] == 200 for k in allowed)
    res(ok_look, "variant nolook = std with WM_LOOK (header byte 1 bit 7) cleared and nothing else, in all %d meshes" % len(names))
    res(ok_rgb, "variant rgb200 = std with every vertex's colour bytes (5-7) = 200 and nothing else, in all %d meshes" % len(names))
    same = True
    for t in ("textures", "palettes"):
        d = os.path.join(build, "data", "std", "conv", t)
        for f in sorted(os.listdir(d)):
            same &= all(open(os.path.join(build, "data", v, "conv", t, f), "rb").read() == open(os.path.join(d, f), "rb").read() for v in VARS)
    res(same, "textures and palettes identical in the three variants")
    # 3 the embedded data
    rep = json.load(open(os.path.join(build, "data", "std", "conv", "conversion_report.json")))
    parts = rep["parts"]
    res(len(parts) == 7 and sum(p["vertices"] for p in parts) == 168 and sum(p["triangles"] for p in parts) == 84,
        "the pilot: %d meshes, %d vertices, %d triangles" % (len(parts), sum(p["vertices"] for p in parts), sum(p["triangles"] for p in parts)))
    tex = sorted({p["texture"] for p in parts})
    res(len(tex) == 4 and all(os.path.getsize(os.path.join(build, "data", "std", "conv", "textures", t + ".tex.bin")) == 2056 and
                              os.path.getsize(os.path.join(build, "data", "std", "conv", "palettes", t + ".pal.bin")) == 32 for t in tex),
        "%d native textures of 2056 bytes and %d native palettes of 32 bytes" % (len(tex), len(tex)))
    res(all(p["bytes"] <= 0x600 for p in parts), "every mesh fits the game's mesh buffer (0x600 bytes; the largest is %d)" % max(p["bytes"] for p in parts))
    hdr = open(os.path.join(build, "data", "std", "desk_data.h")).read()
    res("DESK_PART_COUNT 7" in hdr and "DESK_TEX_COUNT 4" in hdr and "DESK_IDX_DESK_LEFT_PEDESTAL 2" in hdr,
        "desk_data.h: 7 parts, 4 textures, desk_left_pedestal is part 2 (the order of scene_layout.json)")
    # 4 the stories
    exe, roster = storylib.prepare(os.path.join(build, "compilers"))
    for fn in STORIES:
        path = os.path.join(ROOT, "stories", fn)
        st = json.load(open(path, encoding="utf-8"))
        py, perr = storylib.py_compile(st, fn)
        cpp, cerr = storylib.cpp_compile(exe, roster, path, os.path.join(build, fn + ".pack"))
        res(py is not None and py == cpp, "%s: storyc.py and the game's compiler (arcade_stories.cpp) make the same %s bytes%s" % (
            fn, len(py) if py else "-", "" if py is not None else " (%s / %s)" % (perr, cerr)))
        if py is None: continue
        res("NMU Directing M" in st.get("$comment", ""), "%s: carries the marker text the .bat files look for" % fn)
        pk = storylib.py_pack(st, fn)
        ws = dcheck.words_of(pk)
        nblocks, errs = dcheck.structure(ws)
        res(not errs and nblocks > 0, "%s: %d directing blocks, each well formed and right after its fallback step%s" % (
            fn, nblocks, "" if not errs else ": " + "; ".join(errs)))
        kinds, eyes = set(), []
        for k, w in enumerate(ws):
            b = dcheck.block(ws, k)
            if b:
                kinds.add(b[0])
                if b[0] in (2, 6): eyes.append(b[1][:3])
        res(kinds <= set(KINDS_OK), "%s: directing commands used: %s (only the verified POS, CAM, GLIDE allowed)" % (
            fn, ", ".join(sorted(dcheck.NAMES.get(x, str(x)) for x in kinds))))
        res(eyes and all(EYE_X[0] <= e[0] <= EYE_X[1] and EYE_Y[0] <= e[1] <= EYE_Y[1] and EYE_Z[0] <= e[2] <= EYE_Z[1] for e in eyes),
            "%s: %d camera eyes, all inside the room's native eye range (x %s, y %s, z %s)" % (fn, len(eyes), EYE_X, EYE_Y, EYE_Z))
    lines += ["", "%s: %d failed" % ("FAIL" if bad else "ALL PASS", bad), "",
              "Static only: nothing here shows how the desk, a camera or a position looks in the game."]
    text = "\n".join(lines) + "\n"
    sys.stdout.write(text)
    if report:
        os.makedirs(os.path.dirname(os.path.abspath(report)), exist_ok=True)
        open(report, "w", encoding="utf-8", newline="\n").write(text)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
