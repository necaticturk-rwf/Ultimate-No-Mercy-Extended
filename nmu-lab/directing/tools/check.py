#!/usr/bin/env python3
"""check.py: static checks of the NMU Directing add-on (milestone 1). Nothing here runs the game.

    python3 nmu-lab/directing/tools/check.py [--nrm build/nmu_directing.nrm] [--out DIR] [--report FILE]

1. The demo story through both Ultimate No Mercy 0.87.0 story compilers (storyc.py and the game's arcade_stories.cpp):
   accepted, the same bytes.
2. Every directing block in it is well formed and sits right after its fallback step (POS / FACE after an actor
   command, CAM after a camera command), in the compiled commands.
3. The add-on's own C code (src/nmu_directing.c, built for this computer) on a model of the scene interpreter, over the
   compiled demo: every placement and every shot must be what an independent Python model of the rules expects.
4. The same over every other story the compilers accept here (the Phase 2 labs, mod/stories): the add-on must change
   nothing (no directing blocks in them).
5. The built .nrm (with --nrm): exactly the three hooks (ovl_b func_8010CE9C entry and return, func_8010DE5C entry), no
   replaced function, no import.
"""
import glob, json, math, os, struct, subprocess, sys, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
DIR = os.path.dirname(HERE)
REPO = os.path.abspath(os.path.join(DIR, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "nmu-lab", "phase2", "tools"))
import storylib  # noqa: E402

DEMO = os.path.join(DIR, "stories", "nmu_m1_directing_demo.json")
ENTRANCE, WALK = (0, 26), (10, 22, 34, 40)       # storyc.py ANIMS; walks 34 and 40: SNAPSHOT_1_FINDINGS.md
OVL_B = 0x81210
HOOKS = {(OVL_B, 0x8010CE9C, 0), (OVL_B, 0x8010CE9C, 1), (OVL_B, 0x8010DE5C, 0)}
SIZES = {1: 4, 2: 6, 3: 1}                       # POS, CAM, FACE: value words


def words_of(pk):
    return [struct.unpack(">I", c)[0] for c in pk.cmds]


def starts_of(pk):
    return [struct.unpack(">HHBB", s)[1] for s in pk.scenes]


def value(w):
    b0 = w >> 24
    if b0 not in (0x7C, 0x7D) or (w >> 16) & 0xFF:
        return None
    digits = "%04X" % (w & 0xFFFF)
    if not digits.isdigit():
        return None
    return -int(digits) if b0 == 0x7D else int(digits)


def block(ws, i):
    """(kind, values) of a directing block at i, or None"""
    if i >= len(ws) or ws[i] >> 16 != 0x7E00 or ws[i] & 0xFF:
        return None
    kind = (ws[i] >> 8) & 0xFF
    if kind not in SIZES:
        return None
    vals = [value(w) for w in ws[i + 1:i + 1 + SIZES[kind]]]
    if len(vals) != SIZES[kind] or None in vals:
        return None
    return kind, vals


def facing(deg):
    u = int((deg * 4096 + (180 if deg >= 0 else -180)) / 360)   # C: integer division toward zero
    return u & 4095


def structure(ws):
    """Every 0x7A-0x7F word must belong to a well-formed block right after its fallback command."""
    errs, blocks, i = [], 0, 0
    while i < len(ws):
        w = ws[i]
        if 0x7A <= w >> 24 <= 0x7F:
            b = block(ws, i)
            if b is None:
                errs.append("command %d: %08X is not the start of a well-formed directing block" % (i, w))
                i += 1
                continue
            prev = ws[i - 1] >> 24 if i else 0
            if b[0] in (1, 3) and not 0x20 <= prev <= 0x23:
                errs.append("command %d: POS/FACE not right after an actor command (%02X)" % (i, prev))
            if b[0] == 2 and prev >> 4 != 6:
                errs.append("command %d: CAM not right after a camera command (%02X)" % (i, prev))
            if (w >> 16) & 0xFF:
                errs.append("command %d: byte 1 must be 0 (it is the game's skip count)" % i)
            blocks += 1
            i += 1 + SIZES[b[0]]
            continue
        i += 1
    return blocks, errs


def model(ws, starts, flags):
    """The rules, written independently of the C code: the trace the add-on must produce."""
    out = []
    for start in starts:
        out.append("SCENE %d" % start)
        hold = {}
        pos = start
        while True:
            i, shot = pos, None
            ended = False
            while True:
                w = ws[i]
                op, lo, wt, prm = w >> 28, (w >> 24) & 0xF, (w >> 16) & 0xFF, w & 0xFFFF
                if op == 0 or op >= 0xB:
                    out.append("END %d" % i)
                    ended = True
                    break
                waits = wt != 0
                if op == 2 and not flags[i] & 1:
                    a, m = lo, prm >> 8
                    b = block(ws, i + 1)
                    if b and b[0] == 1:
                        hold[a] = (m, tuple(b[1][:3]), facing(b[1][3]))
                    elif b and b[0] == 3:
                        h = hold.get(a)
                        keep = h and h[0] == m and h[1] is not None
                        hold[a] = (m, h[1] if keep else None, facing(b[1][0]))
                    h = hold.get(a)
                    if h and h[0] != m:
                        hold.pop(a)
                        h = None
                    x, y, z, f = 1000 + m, 2000 + m, 3000 + m, m * 8
                    if h:
                        if h[1] is not None:
                            x, y, z = h[1]
                        f = h[2]
                    out.append("PLACE %d actor %d mark %d -> %d %d %d %d" % (i, a, m, x, y, z, f))
                    if flags[i] & 2:
                        nx = ws[i + 1]
                        if nx >> 24 == w >> 24 and nx & 0xFF == prm & 0xFF:
                            i += 1
                            waits = (nx >> 16) & 0xFF != 0
                elif op in (4, 0xA):
                    waits = True
                elif op == 5 and lo in (0, 1, 2, 7, 8):
                    waits = False
                elif op == 6:
                    shot = i
                elif op == 7:
                    waits = False
                    if wt:
                        out.append("NOTE condition at %d (skip %d) assumed not taken" % (i, wt))
                elif op in (8, 9):
                    waits = False
                if waits:
                    break
                i += 1
            if ended:
                break
            pos = i + 1
            if shot is not None:
                b = block(ws, shot + 1)
                if b and b[0] == 2:
                    e, l = b[1][:3], b[1][3:]
                    d = [l[k] - e[k] for k in range(3)]
                    n = math.sqrt(sum(c * c for c in d))
                    out.append("SHOT %d custom eye %d %d %d dir %s" % (pos, e[0], e[1], e[2],
                                                                       " ".join("%.4f" % (c / n) for c in d)))
                else:
                    out.append("SHOT %d fallback %d mask %d" % (pos, ws[shot] & 0xFFFF, (ws[shot] >> 24) & 0xF))
    return out


def same_trace(got, want):
    """Line by line; the custom shot's direction within 0.002 (the add-on's own square root, as in story.c)."""
    if len(got) != len(want):
        return "the C code gives %d lines, the model %d" % (len(got), len(want))
    for k, (g, w) in enumerate(zip(got, want)):
        if g == w:
            continue
        gp, wp = g.split(), w.split()
        if len(gp) == len(wp) and "dir" in gp and gp[:gp.index("dir")] == wp[:wp.index("dir")]:
            if all(abs(float(a) - float(b)) <= 0.002 for a, b in zip(gp[gp.index("dir") + 1:], wp[wp.index("dir") + 1:])):
                continue
        return "line %d: C %r, model %r" % (k + 1, g, w)
    return None


def run_host(exe, ws, starts, flags, path):
    with open(path, "w") as f:
        for w, fl in zip(ws, flags):
            f.write("C %08X %d\n" % (w, fl))
        for s in starts:
            f.write("S %d\n" % s)
    r = subprocess.run([exe, path], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("host_test failed: " + r.stderr)
    return r.stdout.splitlines()


def flags_for(ws):
    fl = []
    for w in ws:
        an = w & 0xFF
        fl.append((1 if an in ENTRANCE else 2 if an in WALK else 0) if w >> 28 == 2 else 0)
    return fl


def check_nrm(path):
    data = zipfile.ZipFile(path).read("mod_syms.bin")
    if data[:8] != b"N64RSYMS" or struct.unpack_from("<I", data, 8)[0] != 1:
        return ["not a version 1 mod symbol file"]
    (sections, deps, imports, dep_events, repl, exports, callbacks, events, hooks,
     strings) = struct.unpack_from("<10I", data, 12)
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
    if repl or imports or deps or exports or callbacks or events:
        errs.append("replacements %d, imports %d, dependencies %d, exports %d, callbacks %d, events %d: all must be 0"
                    % (repl, imports, deps, exports, callbacks, events))
    if got != HOOKS:
        errs.append("hooks %s, expected %s" % (sorted(got), sorted(HOOKS)))
    man = json.loads(zipfile.ZipFile(path).read("mod.json"))
    if man.get("id") != "nmu_directing" or man.get("game_id") != "wwfnomercy":
        errs.append("manifest id / game_id")
    return errs


def main(argv):
    out, report, nrm = os.path.join(DIR, "build", "check"), None, None
    i = 0
    while i < len(argv):
        k = argv[i]
        if k in ("--out", "--report", "--nrm"):
            v = argv[i + 1]
            out, report, nrm = (v, report, nrm) if k == "--out" else (out, v, nrm) if k == "--report" else (out, report, v)
            i += 2
        else:
            raise SystemExit("check.py: unknown argument %r" % k)
    os.makedirs(out, exist_ok=True)
    lines, bad = ["NMU Directing M1: static checks (no game run)", ""], 0

    def res(ok, text):
        nonlocal bad
        bad += 0 if ok else 1
        lines.append(("OK    " if ok else "FAIL  ") + text)

    exe, roster = storylib.prepare(os.path.join(out, "compilers"))
    st = json.load(open(DEMO, encoding="utf-8"))
    py, perr = storylib.py_compile(st, os.path.basename(DEMO))
    cpp, cerr = storylib.cpp_compile(exe, roster, DEMO, os.path.join(out, "demo.pack"))
    res(py is not None, "demo: storyc.py accepts it" + ("" if py is not None else ": " + str(perr)))
    res(cpp is not None, "demo: the game's compiler (arcade_stories.cpp) accepts it" + ("" if cpp is not None else ": " + str(cerr)))
    res(py is not None and py == cpp, "demo: both compilers make the same bytes (%s)" % (len(py) if py else "-"))
    if py is None:
        return finish(lines, bad, report)
    pk = storylib.py_pack(st, os.path.basename(DEMO))
    ws, starts = words_of(pk), starts_of(pk)
    nblocks, errs = structure(ws)
    res(not errs and nblocks > 0, "demo: %d directing blocks, each well formed and right after its fallback step%s"
        % (nblocks, "" if not errs else ": " + "; ".join(errs)))

    host = os.path.join(out, "host_test")
    cc = os.environ.get("CC", "gcc")
    r = subprocess.run([cc, "-std=c99", "-O1", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
                        os.path.join(DIR, "test", "host_test.c"), "-o", host, "-lm"], capture_output=True, text=True)
    res(r.returncode == 0, "the add-on's C code builds for the host test" + ("" if r.returncode == 0 else ": " + r.stderr[-2000:]))
    if r.returncode:
        return finish(lines, bad, report)
    fl = flags_for(ws)
    got = run_host(host, ws, starts, fl, os.path.join(out, "demo.cmds"))
    want = model(ws, starts, fl)
    diff = same_trace(got, want)
    res(diff is None, "demo: the add-on's code and the rules' model agree on every placement and shot (%d lines)%s"
        % (len(got), "" if diff is None else ": " + diff))
    custom_p = sum(1 for g in got if g.startswith("PLACE") and not g.endswith(" -> %s" % fake_tail(g)))
    custom_s = sum(1 for g in got if " custom " in g)
    lines.append("      demo trace: %d placements directed, %d custom shots" % (custom_p, custom_s))
    lines += ["      | " + g for g in got]

    others, changed, skipped = 0, [], 0
    paths = sorted(glob.glob(os.path.join(REPO, "nmu-lab", "phase2", "labs", "*", "*.json"))
                   + glob.glob(os.path.join(REPO, "mod", "stories", "*.json")))
    for p in paths:
        name = os.path.basename(p)
        if name.startswith("_") or name in ("manifest.json", "story.schema.json"):
            continue
        try:
            s = json.load(open(p, encoding="utf-8"))
            opk = storylib.py_pack(s, name)
        except (SystemExit, Exception):     # noqa: BLE001  (a story these headless compilers can't take: not counted)
            skipped += 1
            continue
        ows = words_of(opk)
        og = run_host(host, ows, starts_of(opk), flags_for(ows), os.path.join(out, "other.cmds"))
        others += 1
        if any(" custom " in g for g in og) or any(g.startswith("PLACE") and not g.endswith(" -> %s" % fake_tail(g)) for g in og):
            changed.append(name)
    res(not changed, "existing stories: the add-on changes nothing in %d of them (%d not compiled here)%s"
        % (others, skipped, "" if not changed else ": changed " + ", ".join(changed)))

    if nrm:
        errs = check_nrm(nrm)
        res(not errs, "%s: three hooks (ovl_b func_8010CE9C entry + return, func_8010DE5C entry), nothing replaced, "
            "nothing imported%s" % (os.path.basename(nrm), "" if not errs else ": " + "; ".join(errs)))
    return finish(lines, bad, report)


def fake_tail(line):
    m = int(line.split(" mark ")[1].split()[0])
    return "%d %d %d %d" % (1000 + m, 2000 + m, 3000 + m, m * 8)


def finish(lines, bad, report):
    lines += ["", "check.py: %s" % ("all checks passed" if not bad else "%d check(s) failed" % bad),
              "Static only: nothing here shows how a position, a facing or a shot looks in the game."]
    text = "\n".join(lines) + "\n"
    sys.stdout.write(text)
    if report:
        os.makedirs(os.path.dirname(os.path.abspath(report)), exist_ok=True)
        with open(report, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
