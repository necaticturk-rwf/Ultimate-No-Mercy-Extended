#!/usr/bin/env python3
"""Cross-overlay static-bind audit (the session-6 sweep, now a committed tool).

RULE (bringup-plan session 6): for every direct-bound cross-section call in the
recompiled output, every CO-LOADABLE overlay covering the target address must
have a function start at that exact address -- otherwise N64Recomp silently
binds the call to the wrong overlay's copy of that vram (boot81: ovl_a's music
service ran OVL_B code on ovl_c data).

Run after any re-split or symbol change, BEFORE regenerating; a finding means
"add a mid-entry to syms/extra_funcs.txt for the listed overlay(s)".

Co-residency model (No Mercy descriptor table rom 0x539A0, nm_recon 2026-07-14):
  - main segments co-load with everything
  - slot 0x800D9960 holds ovl_a; slot 0x80106760 holds ovl_b/ovl_c/ovl_d
  - ovl_a <-> {ovl_b, ovl_c, ovl_d} are the legal pairs (ovl_a's bss ends
    exactly at 0x80106760)
  - ovl_e spans BOTH slots: never co-resident with any other overlay
  - ovl_b/ovl_c/ovl_d never with each other (same slot)
  - no pocket/island aliases discovered yet (Wm2k's main_D0C2C/main_70EF8
    precedent — add to ALIAS if the bring-up finds any)
"""
import re, os, sys, glob
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
dump = open(os.path.join(ROOT, 'syms', 'dump.toml'), encoding='utf-8').read()

sections = []  # (name, vram, size)
for m in re.finditer(r'\[\[section\]\]\nname = "(\w+)"\nrom = 0x[0-9A-Fa-f]+\n'
                     r'vram = (0x[0-9A-Fa-f]+)\nsize = (0x[0-9A-Fa-f]+)', dump):
    sections.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16)))

# effective overlay identity for co-residency purposes
ALIAS = {}
OVERLAYS = {'ovl_a', 'ovl_b', 'ovl_c', 'ovl_d', 'ovl_e'}

def ident(sec):
    return ALIAS.get(sec, sec)

def coloadable(a, b):
    """Can overlays (identities) a and b be resident simultaneously?"""
    a, b = ident(a), ident(b)
    if a == b:
        return True
    if a not in OVERLAYS or b not in OVERLAYS:
        return True  # main segments co-load with everything
    pair = frozenset((a, b))
    return pair in (frozenset(('ovl_a', 'ovl_b')),
                    frozenset(('ovl_a', 'ovl_c')),
                    frozenset(('ovl_a', 'ovl_d')))

# function name -> section; (section, vram) -> True
sec_positions = [(m.start(), m.group(1)) for m in re.finditer(r'^name = "(\w+)"', dump, re.M)]
name2sec, starts = {}, defaultdict(set)
for m in re.finditer(r'\{ name = "(\w+)", vram = (0x[0-9A-Fa-f]+)', dump):
    sec = None
    for pos, s in sec_positions:
        if pos < m.start(): sec = s
        else: break
    name2sec[m.group(1)] = sec
    starts[int(m.group(2), 16)].add(sec)

def covering(v):
    return [n for n, vr, sz in sections if vr <= v < vr + sz]

def six_origins():
    """Recover execution context for the port's overlay-specific replacements.

    The code lives in rwblob, but each replacement runs with the overlay that
    jumped to it resident. Check the actual J/JAL sites before using that fact.
    See six-engine/work/kb/context.md and build_rom.py (rw_col_result).
    """
    import tomllib
    from pathlib import Path
    table = (Path(ROOT) / 'src/main/six_rompatch.h').read_text(encoding='utf-8')
    blob = {}
    mapped = []
    for s in tomllib.loads(dump)['section']:
        if s['name'] == 'rwblob':
            blob = {f['vram']: f['name'] for f in s['functions']}
        else:
            mapped.append(s)
    required = {
        'rw_800DFED0': {('ovl_e', 0x800DFED0)},
        'rw_800E0D20': {('ovl_e', 0x800E0D20)},
        'rw_800EC484': {('ovl_e', 0x800EC484)},
        'rw_800EDCF4': {('ovl_e', 0x800EDCF4)},
        'rw_800EDE48': {('ovl_a', 0x800EDE48)},
        'rw_80117438': {('ovl_e', 0x80117438)},
        'rw_80118A20': {('ovl_e', 0x80118A20)},
        'rw_col_result': {('ovl_c', 0x8011FED4), ('ovl_c', 0x80138EFC)},
    }
    sites = defaultdict(set)
    for off, word in re.findall(r'\{\s*(0x\w+),\s*(0x\w+)\s*\}', table):
        off, word = int(off, 16), int(word, 16)
        dest = blob.get(0x80000000 | ((word & 0x03FFFFFF) << 2))
        if word >> 26 in (2, 3) and dest in required:
            for s in mapped:
                if 0 <= off - s['rom'] < s['size']:
                    sites[dest].add((s['name'], s['vram'] + off - s['rom']))
    if sites != required:
        sys.exit('Unexpected six-engine call sites. Review rwblob execution contexts.')
    return {name: next(iter(calls))[0] for name, calls in sites.items()}

origins = six_origins() if '--six-engine' in sys.argv else {}

call_re = re.compile(r'^\s{4,8}(func_([0-9A-Fa-f]{8})\w*)\(rdram, ctx\);', re.M)
func_re = re.compile(r'RECOMP_FUNC void (\w+)\(uint8_t\* rdram, recomp_context\* ctx\) \{(.*?)^;\}',
                     re.S | re.M)

violations = 0
for path in sorted(glob.glob(os.path.join(ROOT, 'RecompiledFuncs', 'funcs_*.c'))):
    src = open(path, 'rb').read().decode('utf-8', errors='replace')
    for fm in func_re.finditer(src):
        caller, body = fm.group(1), fm.group(2)
        csec = name2sec.get(caller)
        if csec is None:
            sm = re.match(r'static_(\d+)_[0-9A-Fa-f]+$', caller)
            if sm and int(sm.group(1)) < len(sec_positions):
                csec = sec_positions[int(sm.group(1))][1]
            else:
                continue
        for cm in call_re.finditer(body):
            target = int(cm.group(2), 16)
            if caller in origins and OVERLAYS.intersection(covering(target)):
                # Require the bound symbol itself to belong to the active overlay.
                # The generic audit below also checks every other co-resident slot.
                csec = origins[caller]
                if name2sec.get(cm.group(1)) != csec:
                    print('VIOLATION %s bound to %s outside %s' % (caller, cm.group(1), csec))
                    violations += 1
            for osec in covering(target):
                if ident(osec) == ident(csec):
                    continue
                if ident(osec) not in OVERLAYS:
                    # main segments are always resident; overlapping main
                    # sections (main_3A1D8 tail == main_3C0D0) map identical
                    # rom bytes, so either binding behaves the same
                    continue
                if not coloadable(csec, osec):
                    continue
                if osec not in starts.get(target, set()) and ident(osec) not in {
                        ident(s) for s in starts.get(target, set())}:
                    print('VIOLATION %s (%s) calls 0x%08X: co-loadable %s has no '
                          'function start there (add a mid-entry to extra_funcs.txt)'
                          % (caller, csec, target, osec))
                    violations += 1
print('%d violations' % violations)
sys.exit(1 if violations else 0)
