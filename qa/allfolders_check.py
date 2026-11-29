"""allfolders_check.py (allfolders, 2026-11-26): every wrestler a folder -- what an install's first start wrote, checked.

    python qa\\allfolders_check.py layout  --install <game folder> --sources NM,REV,WM,NMP,BB [--log <game log>]
    python qa\\allfolders_check.py media   --run <QA run> --folder <wrestlers\\...> --id 0xNNNN
    python qa\\allfolders_check.py removed --run <QA run> --id <frozen ID> --number 0xNNNN
    python qa\\allfolders_check.py snapshot --install <game folder> --out <file.json>
    python qa\\allfolders_check.py same    --install <game folder> --before <file.json>

layout: each built-in Superstar of the sources there has exactly ONE folder in wrestlers\\ whose wrestler.json says
  "builtin" (his frozen ID) -- No Mercy's 64 (data\\builtin_roster.json "stock_folder") in wrestlers\\No Mercy, the Revenge
  ports in Revenge, WrestleMania 2000's in WrestleMania 2000, No Mercy Plus's in Other\\No Mercy Plus (each game by the roster
  editor's data\\aliases.json; the Revenge ports' "_b" looks have none) -- and none for a source that isn't there; each
  collection's stock_roster.json lists them; Vader is in Other\\Badd Blood with Badd Blood; the record
  (content\\firstrun.json romimport.builtin_folders) says done for each source there. With --log (a game log): each
  folder was read as the built-in himself ("the built-in X himself"), no ID CLASH, nobody REMOVED.
media: the [media] lines say his folder's theme.mp3 is his theme and titantron.mp4 his Titantron video, and an
  "entrance of 0xNNNN: native theme, native video" line.
removed: the game says he is REMOVED (his folder gone), and the Superstar Select's pages (qa_removal 2: 'qa pages')
  don't have him.
snapshot / same: every file under wrestlers\\ (path, size, SHA-1) -- the same after a re-import: nothing added twice,
  nothing changed.
Prints PASS / FAIL lines; exits 1 when any fails.
"""
import argparse, hashlib, json, os, re, sys

FAILS = [0]
def check(ok, what):
    print(("PASS  " if ok else "FAIL  ") + what)
    if not ok: FAILS[0] += 1

def load(p):
    with open(p, encoding="utf-8") as f: return json.load(f)

def walk_wrestlers(root):
    """every wrestler folder as the game finds them (folders starting with _ or . skipped): (rel path, wrestler.json)"""
    out = []
    for d, ds, fs in os.walk(root):
        ds[:] = sorted(x for x in ds if not x.startswith(("_", ".")))
        if "wrestler.json" in fs:
            try: j = load(os.path.join(d, "wrestler.json"))
            except (OSError, ValueError): j = None
            out.append((os.path.relpath(d, root), j))
    return out

def expected(install, have):
    """collection -> [frozen IDs] the first start should write for these sources (from the game's data folder)"""
    roster = load(os.path.join(install, "data", "builtin_roster.json"))["superstars"]
    al = load(os.path.join(install, "data", "aliases.json"))
    game = {}
    for g in ("people", "by_name_only"):
        for p in al.get(g, []):
            for c in p.get("characters", []):
                for ap in c.get("appearances", []):
                    if ap.get("source") == "built-in" and ap.get("string_id"): game[ap["string_id"]] = ap.get("game")
    want = {}
    for s in roster:
        sid = s["id"]
        if s.get("stock_folder"): col, src = "No Mercy", "NM"
        elif sid.endswith("_b"): continue                       # (the Revenge ports' dropped second looks: hidden, no folder)
        elif game.get(sid) == "WCW/nWo Revenge": col, src = "Revenge", "REV"
        elif game.get(sid) == "WWF WrestleMania 2000": col, src = "WrestleMania 2000", "WM"
        elif game.get(sid) == "No Mercy Plus V3" or sid == "big_show": col, src = os.path.join("Other", "No Mercy Plus"), "NMP"
        else: raise SystemExit("no game known for the built-in %s" % sid)
        want.setdefault((col, src), []).append(sid)
    return want

def layout(o):
    have = {s for s in re.split(r"[ ,]+", o.sources) if s} | {"NM"}
    root = os.path.join(o.install, "wrestlers")
    folders = walk_wrestlers(root)
    builtin_at = {}
    for rel, j in folders:
        if isinstance(j, dict) and "builtin" in j and "based_on" not in j: builtin_at.setdefault(str(j["builtin"]).lower(), []).append(rel)
    print("      %d wrestler folders, %d of them a built-in's own" % (len(folders), sum(len(v) for v in builtin_at.values())))
    want = expected(o.install, have)
    for (col, src), ids in sorted(want.items()):
        if src in have:
            ok = [i for i in ids if len(builtin_at.get(i, [])) == 1]
            dup = [i for i in ids if len(builtin_at.get(i, [])) > 1]
            miss = [i for i in ids if not builtin_at.get(i)]
            check(not dup and not miss, "%s: all %d built-ins have one folder each%s%s" % (col, len(ids),
                  " -- MISSING " + " ".join(miss) if miss else "", " -- TWICE " + " ".join(dup) if dup else ""))
            here = [i for i in ok if os.path.dirname(builtin_at[i][0]) == col]
            check(len(here) == len(ok), "%s: they are in wrestlers\\%s (%d of %d)" % (col, col, len(here), len(ok)))
            sr = os.path.join(root, col, "stock_roster.json")
            lst = set(load(sr).get("builtin", [])) if os.path.exists(sr) else set()
            check(set(here) <= lst, "%s: its stock_roster.json lists them (%d listed)" % (col, len(lst)))
            for i in here[:1]:
                j = load(os.path.join(root, builtin_at[i][0], "wrestler.json"))
                check(set(j) == {"about", "id", "builtin", "source"} and j["id"] == i == j["builtin"] and isinstance(j["source"].get("game"), str),
                      "%s: %s's wrestler.json holds only who he is (keys %s)" % (col, i, sorted(j)))
                extra = sorted(set(os.listdir(os.path.join(root, builtin_at[i][0]))) - {"wrestler.json"})
                check(not extra, "%s: %s's folder holds nothing else%s" % (col, i, " -- " + " ".join(extra) if extra else ""))
        else:
            there = [i for i in ids if builtin_at.get(i)]
            check(not there, "%s: no folders without its source game (%d)" % (col, len(there)))
    vader = [rel for rel, j in folders if os.path.basename(rel) == "vader"]
    if o.upgrade:     # (an update over an older install: his folder stays where it was made)
        if "BB" in have: check(len(vader) == 1, "Badd Blood: Vader's one folder kept where it was (%s)" % vader)
    else:
        if "BB" in have: check(any(os.path.dirname(v) == os.path.join("Other", "Badd Blood") for v in vader), "Badd Blood: Vader in wrestlers\\Other\\Badd Blood (%s)" % vader)
        check(not os.path.isdir(os.path.join(root, "Imported")), "no wrestlers\\Imported collection on a new install")
    rec = load(os.path.join(o.install, "content", "firstrun.json")).get("romimport", {}).get("builtin_folders", {})
    games = {"NM": "nomercy", "REV": "revenge", "WM": "wm2000", "NMP": "nmplus_v3"}
    for s, g in games.items():
        if s in have: check(rec.get(g, {}).get("state") == "done", "record: %s's built-ins done (%s)" % (g, rec.get(g, {}).get("state")))
        else: check(g not in rec, "record: nothing for %s (not there)" % g)
    if o.log:
        lines = open(o.log, encoding="utf-8", errors="replace").read().splitlines()
        himself = {m.group(1) for l in lines for m in [re.search(r"\[wrestlers\] .+?: (\S+) \(0x[0-9A-F]{4}\), the built-in (\S+) himself", l)] if m}
        n_want = sum(len(ids) for (col, src), ids in want.items() if src in have)
        check(len(himself) == n_want, "log: each folder read as the built-in himself (%d of %d)" % (len(himself), n_want))
        # (an import named as a built-in -- Revenge's british_bulldog -- was always <id>~2: the built-in has the ID. What must not
        #  be is a built-in's own folder given another ID)
        own = {os.path.join("wrestlers", rel) for rel in sum(builtin_at.values(), [])}
        clash = [l for l in lines if "ID CLASH" in l and any(("ID CLASH: %s:" % p) in l for p in own)]
        check(not clash, "log: no built-in's folder in an ID CLASH%s" % (" -- " + clash[0][:150] if clash else ""))
        print("      (ID CLASH lines of other folders, as before this change: %d)" % sum("ID CLASH" in l for l in lines))
        rem = [l for l in lines if "[wrestlers] REMOVED" in l]
        check(not rem, "log: nobody REMOVED%s" % (" -- " + rem[0][:150] if rem else ""))

def media(o):
    lines = open(os.path.join(o.run, "game_stderr.txt"), encoding="utf-8", errors="replace").read().splitlines()
    leaf = os.path.basename(o.folder.rstrip("\\/"))
    check(any(re.search(r"\[media\] %s: theme\.mp3 is his theme" % re.escape(leaf), l) for l in lines), "%s: [media] theme.mp3 is his theme" % o.folder)
    check(any(re.search(r"\[media\] %s: titantron\.mp4 is his Titantron video" % re.escape(leaf), l) for l in lines), "%s: [media] titantron.mp4 is his Titantron video" % o.folder)
    n = int(o.id, 16)
    ent = [l for l in lines if re.search(r"\[media\] entrance of 0x%04X: native theme, native video" % n, l)]
    check(bool(ent), "0x%04X: [media] his entrance played the native theme and video%s" % (n, (" (" + ent[0].strip() + ")") if ent else ""))

def removed(o):
    lines = open(os.path.join(o.run, "game_stderr.txt"), encoding="utf-8", errors="replace").read().splitlines()
    n = int(o.number, 16)
    check(any(re.search(r"\[wrestlers\] REMOVED: %s \(0x%04X\)" % (re.escape(o.id), n), l) for l in lines), "%s (0x%04X): the game says REMOVED" % (o.id, n))
    pages = [l for l in lines if re.search(r"qa pages \d+:", l)]
    check(bool(pages), "the Superstar Select's pages are in the log (%d lines)" % len(pages))
    # (the last layout: from its page 1 on, as romsets_check.py takes it)
    start = max((i for i, l in enumerate(pages) if re.search(r"qa pages 1:", l)), default=0)
    ids = {int(x, 16) for l in pages[start:] for x in re.findall(r"(?:@|0x)([0-9A-F]{4})\b", l.split(":", 1)[1])}
    check(n not in ids and len(ids) > 50, "0x%04X is on no page (%d men on the pages)" % (n, len(ids)))

def files_of(install):
    root = os.path.join(install, "wrestlers")
    out = {}
    for d, ds, fs in os.walk(root):
        for f in fs:
            p = os.path.join(d, f)
            out[os.path.relpath(p, root)] = hashlib.sha1(open(p, "rb").read()).hexdigest()
    return out

def main():
    a = argparse.ArgumentParser()
    a.add_argument("mode")
    for k in ("--install", "--sources", "--log", "--run", "--folder", "--id", "--number", "--out", "--before", "--added-under"): a.add_argument(k, default="")
    a.add_argument("--upgrade", action="store_true")
    o = a.parse_args()
    if o.mode == "layout": layout(o)
    elif o.mode == "media": media(o)
    elif o.mode == "removed": removed(o)
    elif o.mode == "snapshot":
        json.dump(files_of(o.install), open(o.out, "w", encoding="utf-8"), indent=0, sort_keys=True)
        print("snapshot: %d files" % len(load(o.out)))
    elif o.mode == "same":
        b, n = load(o.before), files_of(o.install)
        added = sorted(set(n) - set(b)); gone = sorted(set(b) - set(n)); changed = sorted(k for k in set(b) & set(n) if b[k] != n[k])
        if o.added_under:   # (a ROM added later: its built-ins' folders and its imports, there only)
            under = [x.strip() for x in o.added_under.split(";") if x.strip()]
            elsewhere = [k for k in added if not any(k.startswith(u + os.sep) for u in under)]
            check(bool(added) and not elsewhere, "added: %d files, all under %s%s" % (len(added), " / ".join(under), " -- ELSEWHERE " + " ".join(elsewhere[:6]) if elsewhere else ""))
        else: check(not added, "re-import: no file added (%d)%s" % (len(added), " -- " + " ".join(added[:6]) if added else ""))
        check(not gone, "re-import: no file gone (%d)%s" % (len(gone), " -- " + " ".join(gone[:6]) if gone else ""))
        check(not changed, "re-import: no file changed (%d)%s" % (len(changed), " -- " + " ".join(changed[:6]) if changed else ""))
    else: raise SystemExit("mode: layout, media, removed, snapshot, same")
    sys.exit(1 if FAILS[0] else 0)

if __name__ == "__main__":
    main()
