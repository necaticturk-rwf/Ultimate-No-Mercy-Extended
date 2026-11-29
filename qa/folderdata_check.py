"""folderdata_check.py (folderdata, 2026-11-26): every built-in's folder data, removal by the first start's record, a
re-import without duplicates -- checked. New checks: allfolders_check.py and the others are left as they are.

    python qa\\folderdata_check.py twin     --a <hashes a.csv> --b <hashes b.csv> [--min <retraces>]
    python qa\\folderdata_check.py twinptr  --a <hashes a.csv> --b <hashes b.csv> [--moved <structures>] [--control <c.csv>]
    python qa\\folderdata_check.py edited   --run <QA run>
    python qa\\folderdata_check.py removed  --run <QA run> --ids <frozen id>[,<frozen id>...]
    python qa\\folderdata_check.py media0201 --run <QA run> --want <wrestlers\\... folder> --not <wrestlers\\... folder>
    python qa\\folderdata_check.py snapshot --install <game folder> --out <file.json>
    python qa\\folderdata_check.py reimport --install <game folder> --before <file.json> --edited <rel> --added <rel>
                                            --deleted <rel> --moved <from rel>=<to rel> --builtin-deleted <rel> [--legacy]

twin: two lockstep runs' per-retrace hashes (exe nm_replay.cpp NM_REPLAY_HASH): every engine structure (random, step_context,
  controls, ai, match, match_objects, ring_arena, moves_animation, wrestler) the same at every retrace both have, at least
  --min of them (3000). The "ram" column (the 8 MB, and the mods' memory unless NM_REPLAY_MOD_SPAN=0) and the host columns
  are said, not required: a mod built from other source has other code and data in its own memory.
twinptr: the same two runs with NM_REPLAY_DUMP (the game's 8 MB kept at some retraces: <csv>.ram_<r>.bin), for a mod built
  from other source: the engine structures but those named by --moved the same at every retrace; and at every retrace kept
  in both, each word of those structures' members that differs is a pointer into the mods' memory (0x81000000-0x81600000) in
  both runs -- the same object, at the address the other build's mod has it (the mod's data moved); and every other word of
  the 8 MB that differs is outside every hashed structure (said: the addresses, for the record -- a thread's stack below
  its top and its saved registers hold what another build's mod code left there). With --control (main's install run
  twice): the same build agrees with itself, every structure and the whole 8 MB, so what differs is the build's alone.
edited: the edited tag match (scenario fd_edit_tag on an install whose folders fd_edit.ps1 edited): Bret Hart's folder
  read with record and looks; his record differs from the built-in's (name, short name, height) and his model built from
  his folder's looks (the same numbers as his own) is the built-in's byte for byte; Big Show's folder read with record and
  moves.json, his music slot the folder's; The Rock's moves.json read; in the match the lists of Big Show and The Rock put
  in from their own folders.
removed: the game says each is REMOVED, and the Superstar Select's pages (qa_removal 2) don't have him.
media0201: the [media] lines for the entrance of 0x0201 name --want's folder, never --not's.
snapshot / reimport: every file under wrestlers\\ (path, size, SHA-1) before, against after a reimport.txt start: nothing
  made twice (no folder whose name ends _<source> or _<source>~N that wasn't there); every folder the same but these --
  --edited (changed by hand: left as it was, byte for byte), --added (a file added: left as it was), --deleted (made again,
  at the same path, the same files as before it was deleted), --moved (still where it was moved to, only there),
  --builtin-deleted (a built-in's folder: written again); with --legacy the install had no record of its folders yet.
Prints PASS / FAIL lines; exits 1 when any fails.
"""
import argparse, csv, hashlib, json, os, re, sys

FAILS = [0]
def check(ok, what):
    print(("PASS  " if ok else "FAIL  ") + what)
    if not ok: FAILS[0] += 1

ENGINE = ["random", "step_context", "controls", "ai", "match", "match_objects", "ring_arena", "moves_animation", "wrestler"]

def read_hashes(p):
    rows, cols = {}, None
    with open(p, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line or line.startswith("#"): continue
            v = line.split(",")
            if cols is None: cols = v; continue
            if len(v) != len(cols): continue
            rows[int(v[0])] = dict(zip(cols, v))
    return cols or [], rows

def cmd_twin(a):
    ca, ra = read_hashes(a.a); cb, rb = read_hashes(a.b)
    both = sorted(set(ra) & set(rb))
    check(len(both) >= a.min, "%d retraces in both runs (at least %d)" % (len(both), a.min))
    for s in ENGINE:
        if s not in ca or s not in cb: check(False, "structure %s in both logs" % s); continue
        first = next((r for r in both if ra[r][s] != rb[r][s]), None)
        check(first is None, "%s: the same at every retrace%s" % (s, "" if first is None else " -- first differs at retrace %d" % first))
    for s in ("ram", "host"):
        if s in ca and s in cb:
            first = next((r for r in both if ra[r][s] != rb[r][s]), None)
            print("info  %s: %s" % (s, "the same at every retrace" if first is None else "first differs at retrace %d (not required)" % first))

def members(p):
    out = []
    for line in open(p + ".members.txt", encoding="utf-8"):
        if line.startswith("#"): continue
        f = line.rstrip("\n").split("\t")
        out.append((f[1], f[2], int(f[3], 16), int(f[4], 16)))
    return out

def words(p):
    import struct
    b = open(p, "rb").read()
    return struct.unpack("<%dI" % (len(b) // 4), b)

def modptr(v): return 0x81000000 <= v < 0x81600000

def cmd_twinptr(a):
    ca, ra = read_hashes(a.a); cb, rb = read_hashes(a.b)
    both = sorted(set(ra) & set(rb))
    moved = set(a.moved.split(","))
    check(len(both) >= a.min, "%d retraces in both runs (at least %d)" % (len(both), a.min))
    for s_ in ENGINE:
        if s_ in moved: continue
        first = next((r for r in both if ra[r][s_] != rb[r][s_]), None)
        check(first is None, "%s: the same at every retrace%s" % (s_, "" if first is None else " -- first differs at retrace %d" % first))
    mem = [m for m in members(a.a) if m[0] in moved]
    dumps = sorted(int(f.rsplit("_", 1)[1][:-4]) for f in os.listdir(os.path.dirname(os.path.abspath(a.a)))
                   if f.startswith(os.path.basename(a.a) + ".ram_") and os.path.exists(a.b + ".ram_" + f.rsplit("_", 1)[1]))
    check(len(dumps) >= 3, "the 8 MB kept at %d retraces in both runs (%s)" % (len(dumps), ",".join(map(str, dumps))))
    allmem = members(a.a)
    inside = lambda addr: any(lo <= addr < hi for (_, _, lo, hi) in allmem)
    for r in dumps:
        wa, wb = words(a.a + ".ram_%d.bin" % r), words(a.b + ".ram_%d.bin" % r)
        bad, ptrs = [], 0
        for (st, name, lo, hi) in mem:
            for i in range((lo - 0x80000000) // 4, (hi - 0x80000000 + 3) // 4):
                if wa[i] == wb[i]: continue
                if modptr(wa[i]) and modptr(wb[i]): ptrs += 1
                else: bad.append("%s.%s 0x%08X: %08X / %08X" % (st, name, 0x80000000 + 4 * i, wa[i], wb[i]))
        check(not bad, "retrace %d: %s -- %d words differ, all pointers into the mods' memory%s" % (r, "+".join(sorted(moved)), ptrs, "" if not bad else "; NOT: " + "; ".join(bad[:6])))
        other = [i for i in range(len(wa)) if wa[i] != wb[i] and not (modptr(wa[i]) and modptr(wb[i]))]
        in_struct = [i for i in other if inside(0x80000000 + 4 * i)]
        check(not in_struct, "retrace %d: the 8 MB's other differing words (%d) are in no hashed structure%s" % (r, len(other),
              "" if not in_struct else "; NOT: " + ", ".join("0x%08X" % (0x80000000 + 4 * i) for i in in_struct[:6])))
        print("info  retrace %d: those words: %s" % (r, " ".join("0x%08X" % (0x80000000 + 4 * i) for i in other[:24])))
    if a.control:
        cc, rc = read_hashes(a.control)
        bc = sorted(set(ra) & set(rc))
        same = all(ra[r][x] == rc[r][x] for r in bc for x in ENGINE + ["ram"] if x in ca and x in cc)
        check(same and len(bc) >= a.min, "the control (the same build twice): every structure and the 8 MB the same at all %d retraces" % len(bc))

def stderr_of(run):
    with open(os.path.join(run, "game_stderr.txt"), encoding="utf-8", errors="replace") as f: return f.read().splitlines()

def cmd_edited(a):
    L = stderr_of(a.run)
    def has(rx): return any(re.search(rx, l) for l in L)
    check(has(r"bret_hart \(0x060D\), the built-in .* himself, loaded from his folder: record.* looks"), "Bret Hart's folder read: record and looks")
    check(has(r"stock twin bret_hart costume 0: record DIFFERENT"), "Bret Hart's record is his folder's (not the built-in's)")
    check(has(r"stock twin bret_hart costume 0: model IDENTICAL"), "Bret Hart's model from his folder's looks (his own numbers) = the built-in's")
    check(not has(r"stock twin bret_hart costume \d: model DIFFERENT"), "no costume of Bret Hart's model differs")
    check(has(r"big_show \(0x0201\), the built-in .* himself, loaded from his folder: record.* moves\.json"), "Big Show's folder read: record and moves.json")
    check(has(r"stock twin big_show costume 0: music DIFFERENT from the built-in -- slot 11\b"), "Big Show's music slot is his folder's (11)")
    check(has(r"the_rock \(0x0001\), the built-in .* himself, loaded from his folder:.* moves\.json"), "The Rock's folder read: moves.json")
    check(has(r"\[moves\] list 0x0201 slot \d+ \(a built-in's own folder, his moves\.json\): his list put in"), "in the match: Big Show's list put in from his own folder")
    check(has(r"\[moves\] list 0x0001 slot \d+ \(a built-in's own folder, his moves\.json\): his list put in"), "in the match: The Rock's list put in from his own folder")
    check(not has(r"stock .*isn't a built-in Superstar the mod builds"), "every built-in's folder taken (no 'isn't a built-in' note)")

def pages_of(L):
    out = []
    for l in L:
        m = re.search(r"qa pages \d+:(.*)$", l)
        if m: out += m.group(1).split()
    return out

def cmd_removed(a):
    L = stderr_of(a.run)
    boxes = pages_of(L)
    check(len(boxes) > 0, "the select's pages were written (%d boxes)" % len(boxes))
    for sid in a.ids.split(","):
        check(any(re.search(r"REMOVED: %s \(0x[0-9A-F]{4}\)" % re.escape(sid), l) for l in L), "%s is REMOVED" % sid)
        check(sid not in boxes, "%s has no box on the select" % sid)

def cmd_media0201(a):
    L = [l for l in stderr_of(a.run) if l.startswith("[media]") or "[media]" in l]
    want = a.want.replace("/", "\\"); bad = a.__dict__["not"].replace("/", "\\")
    check(any(want in l for l in L), "a [media] line names %s" % want)
    check(not any(bad in l for l in L), "no [media] line names %s" % bad)

def walk(root):
    out = {}
    for d, ds, fs in os.walk(root):
        ds.sort()
        for f in fs:
            p = os.path.join(d, f)
            h = hashlib.sha1(open(p, "rb").read()).hexdigest()
            out[os.path.relpath(p, root).replace("\\", "/")] = [os.path.getsize(p), h]
    return out

def cmd_snapshot(a):
    snap = walk(os.path.join(a.install, "wrestlers"))
    json.dump(snap, open(a.out, "w", encoding="utf-8"), indent=0)
    print("snapshot: %d files" % len(snap))

def under(files, rel):
    rel = rel.replace("\\", "/").rstrip("/") + "/"
    return {k[len(rel):]: v for k, v in files.items() if k.startswith(rel)}

def cmd_reimport(a):
    before = json.load(open(a.before, encoding="utf-8"))
    after = walk(os.path.join(a.install, "wrestlers"))
    def dirs(files): return set(k.rsplit("/", 1)[0] for k in files if k.endswith("/wrestler.json"))
    db, da = dirs(before), dirs(after)
    dup = sorted(d for d in da - db if re.search(r"_(revenge|wm2000|baddblood|builtin)(~\d+)?$", d.rsplit("/", 1)[-1]))
    check(not dup, "nothing made twice under a new name%s" % ("" if not dup else ": " + ", ".join(dup[:8])))
    special = set()
    for r in [a.edited, a.added]:
        special.add(r)
        check(under(after, r) == under(before, r) and under(before, r), "%s left exactly as it was (%d files)" % (r, len(under(before, r))))
    special.add(a.deleted)
    check(bool(under(after, a.deleted)), "%s (deleted) made again at the same path" % a.deleted)
    want = under(json.load(open(a.before + ".pristine.json", encoding="utf-8")), a.deleted)   # (the snapshot before any change)
    check(under(after, a.deleted) == want and want, "%s made again with the same files as before it was deleted" % a.deleted)
    frm, to = a.moved.split("=")
    special.update([frm, to])
    check(not under(after, frm), "%s (moved away) not made again there" % frm)
    check(under(after, to) == under(before, to) and under(before, to), "%s (moved here) still there, the same files" % to)
    special.add(a.builtin_deleted)
    check(os.path.isfile(os.path.join(a.install, "wrestlers", a.builtin_deleted, "wrestler.json")), "%s (a built-in's, deleted) written again" % a.builtin_deleted)
    # every other folder: the same files, byte for byte (the importer is the same: a refresh writes what was there)
    others_b = {d for d in db if not any(d == s or d.startswith(s + "/") for s in special)}
    changed = sorted(d for d in others_b if under(after, d) != under(before, d))
    check(not changed, "every other folder (%d) the same, byte for byte%s" % (len(others_b), "" if not changed else ": " + ", ".join(changed[:8])))
    new_dirs = sorted(d for d in da - db if not any(d == s or d.startswith(s + "/") for s in special))
    check(not new_dirs, "no other new folder%s" % ("" if not new_dirs else ": " + ", ".join(new_dirs[:8])))
    if not a.legacy:
        fr = json.load(open(os.path.join(a.install, "content", "firstrun.json"), encoding="utf-8"))
        own = {g: v.get("own", {}) for g, v in fr["romimport"]["folders"].items()}
        n = sum(len(v) for v in own.values())
        check(n > 0 and all(e.get("sha1") for v in own.values() for e in v.values()), "the record keeps every import folder's digest (%d)" % n)

def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("twin"); p.add_argument("--a", required=True); p.add_argument("--b", required=True); p.add_argument("--min", type=int, default=3000)
    p = sub.add_parser("twinptr"); p.add_argument("--a", required=True); p.add_argument("--b", required=True); p.add_argument("--min", type=int, default=3000)
    p.add_argument("--moved", default="match_objects,wrestler"); p.add_argument("--control", default="")
    p = sub.add_parser("edited"); p.add_argument("--run", required=True)
    p = sub.add_parser("removed"); p.add_argument("--run", required=True); p.add_argument("--ids", required=True)
    p = sub.add_parser("media0201"); p.add_argument("--run", required=True); p.add_argument("--want", required=True); p.add_argument("--not", required=True)
    p = sub.add_parser("snapshot"); p.add_argument("--install", required=True); p.add_argument("--out", required=True)
    p = sub.add_parser("reimport"); p.add_argument("--install", required=True); p.add_argument("--before", required=True)
    for k in ("edited", "added", "deleted", "moved", "builtin-deleted"): p.add_argument("--" + k, required=True)
    p.add_argument("--legacy", action="store_true")
    a = ap.parse_args()
    {"twin": cmd_twin, "twinptr": cmd_twinptr, "edited": cmd_edited, "removed": cmd_removed, "media0201": cmd_media0201, "snapshot": cmd_snapshot,
     "reimport": cmd_reimport}[a.cmd](a)
    print("RESULT: %s (%d failed)" % ("PASS" if not FAILS[0] else "FAIL", FAILS[0]))
    sys.exit(1 if FAILS[0] else 0)

if __name__ == "__main__":
    main()
