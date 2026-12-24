#!/usr/bin/env python3
"""Developer regression check for the moveset converter (2026-12-24, universal moveset audit, Phase 2).

    moveset_regression.py legacy <baseline dir> <rebuilt dir>
        The output of the same fix bits must be byte-identical (proves WM_HACK_MOVESET_V3 changes nothing when it is off).
    moveset_regression.py v3 <legacy dir> <v3 dir> <no_mercy_move_index.json>
        Tier A protection and validity of a V3 run against the legacy run of the same profile.

Directories are conv_dump outputs (one JSON per record, sub-folders sn/ecw/hulk). Exit code 1 on any failure.
Allowed Tier A exception, reported by count: a derived step that stays byte-identical but moves to another stock move
because its parent was repaired to its own exact match.
"""
import filecmp, json, os, sys

def load(d):
    out = {}
    for f in sorted(os.listdir(d)):
        j = json.load(open(os.path.join(d, f)))
        if 'error' not in j: out[j['id']] = j
    return out

def legacy(a, b):
    bad = []
    for sub in sorted(os.listdir(a)):
        cmp = filecmp.dircmp(os.path.join(a, sub), os.path.join(b, sub))
        files = set(os.listdir(os.path.join(a, sub))) | set(os.listdir(os.path.join(b, sub)))
        for f in sorted(files):
            pa, pb = os.path.join(a, sub, f), os.path.join(b, sub, f)
            if not (os.path.exists(pa) and os.path.exists(pb) and filecmp.cmp(pa, pb, shallow=False)): bad.append(f'{sub}/{f}')
        print(f'{sub}: {len(files)} records, {sum(1 for x in bad if x.startswith(sub + "/"))} differ')
    return not bad

def v3(a, b, index):
    known = {m['move'] for m in json.load(open(index))['moves']}
    ok = True
    for sub in sorted(os.listdir(a)):
        A, B = load(os.path.join(a, sub)), load(os.path.join(b, sub))
        lost, moved, invalid = [], 0, []
        if set(A) != set(B): print(f'{sub}: record sets differ'); ok = False
        for wid in A:
            ra = {(r['target_slot'], r['category']): r for r in A[wid]['report']['slots']}
            rb = {(r['target_slot'], r['category']): r for r in B[wid]['report']['slots']}
            for k, x in ra.items():
                if x['conversion'] != 'identical_motion': continue
                y = rb.get(k)
                if not y or y['conversion'] != 'identical_motion': lost.append((wid, k)); continue
                if y['target_move'] != x['target_move']:
                    if k[1] == 'derived': moved += 1
                    else: lost.append((wid, k))
            for y in rb.values():
                if y['target_move'] not in known: invalid.append((wid, y['target_slot'], y['target_move']))
        print(f'{sub}: {len(A)} records; exact rows lost {len(lost)}; derived exact rows moved to another identical move {moved}; '
              f'unknown target moves {len(invalid)}')
        for item in lost[:20]: print('   lost', item)
        ok = ok and not lost and not invalid
    return ok

if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else ''
    if mode == 'legacy' and len(sys.argv) == 4: sys.exit(0 if legacy(sys.argv[2], sys.argv[3]) else 1)
    if mode == 'v3' and len(sys.argv) == 5: sys.exit(0 if v3(sys.argv[2], sys.argv[3], sys.argv[4]) else 1)
    print(__doc__); sys.exit(2)
