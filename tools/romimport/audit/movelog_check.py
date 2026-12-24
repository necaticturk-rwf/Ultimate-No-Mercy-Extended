#!/usr/bin/env python3
"""Read NoMercyRecompiled.log and say whether imported wrestlers' own move animations load and play (2026-12-24, universal
moveset audit). Developer tool: run it on a log the user sends; it reads only the log, prints a verdict, changes nothing.

    movelog_check.py <NoMercyRecompiled.log>
    movelog_check.py --selftest

The line formats are the game's own (exe/WWFNoMercyRecomp/src/main/arcade_wrestlers.cpp, mod/src/movex.c note 7). What
each finding means is in reports/universal-moveset-audit/RUNTIME_CARRIER_INVESTIGATION.md.
"""
import re, sys

PATTERNS = {
    # every library and own move switched off (movex.c lib_ok): the mod and the exe disagree on the built-in library
    'library_mismatch': re.compile(r"\[moves\] the mod's built-in move library has (\d+) moves, the exe's (\d+) \(stamp ([0-9A-Fa-f]+)\)"),
    # the exe found no Revenge library and no shipped numbers: lib_n = 0, so the mod's check fails as well
    'no_library': re.compile(r"\[moves\] (.+?) (.*): no built-in library moves"),
    # no Revenge library file, but its numbers were kept: own moves still numbered after it
    'numbers_kept': re.compile(r"\[moves\] content\\movelib_revenge\.bin (.*): its (\d+) moves' numbers kept from"),
    'library_read': re.compile(r"\[moves\] (.+?): (\d+) library moves \(numbers (\d+) \.\. (\d+)\)"),
    # per folder at load
    'own_loaded': re.compile(r"\[wrestlers\] (.+?): (\d+) moves? of his own \(moves\\movex\.json\), (\d+) animation files"),
    'own_rejected': re.compile(r"\[wrestlers\] (.+?): moves\\movex\.json (.*): no moves of his own"),
    'names_unknown': re.compile(r"\[wrestlers\] (.+?): moves\.json names (\d+) moves? no built-in or folder library has yet: (.*) -- (.*) kept"),
    'slots_rejected': re.compile(r"\[wrestlers\] (.+?): moves\.json (.*): his packed moveset is used"),
    # in a match
    'own_numbered': re.compile(r"\[moves\] numbers: (.+?)'s own moves: (\d+) game file numbers"),
    'pool_full': re.compile(r"\[moves\] (.+?): no game file numbers free for its animations"),
}

def analyse(lines):
    found = {k: [] for k in PATTERNS}
    for line in lines:
        for key, rx in PATTERNS.items():
            m = rx.search(line)
            if m: found[key].append(m.groups())
    verdict = []
    if found['library_mismatch'] or found['no_library']:
        verdict.append('OWN ANIMATIONS OFF EVERYWHERE: the built-in move library check failed (mod/exe library count or stamp '
                       'differ, or no library at all). Every imported source animation plays its stock carrier instead.')
    if found['own_rejected']:
        verdict.append(f"{len(found['own_rejected'])} folder(s) had moves\\movex.json rejected: those wrestlers play carriers only.")
    if found['names_unknown']:
        verdict.append(f"{len(found['names_unknown'])} folder(s) name own moves that were not found: those slots keep the packed carrier.")
    if found['pool_full']:
        verdict.append(f"{len(found['pool_full'])} animation set(s) got no game file numbers in a match: played with the carrier.")
    if found['own_numbered'] and not verdict:
        verdict.append('OWN ANIMATIONS PLAY: own moves were given game file numbers in a match and no failure line was found.')
    if not found['own_loaded'] and not found['own_numbered'] and not verdict:
        verdict.append('NO EVIDENCE: no [wrestlers]/[moves] own-move lines. Was a match with an imported wrestler played?')
    if found['own_loaded'] and not found['own_numbered'] and not verdict:
        verdict.append('LOADED, NOT SEEN IN A MATCH: own moves were read at start, but no match numbered them in this log.')
    return found, verdict

def report(found, verdict):
    for key, rows in found.items():
        print(f'{key}: {len(rows)}')
        for row in rows[:5]: print('   ', ' | '.join(row))
    print('VERDICT:')
    for v in verdict: print(' -', v)

SAMPLE = r"""[moves] content\movelib_revenge.bin missing: its 1200 moves' numbers kept from firstrun\romimport\handlers\revenge (stamp 0000ABCD) -- none of them played; the libraries after it as with it
[wrestlers] wrestlers\STING: 55 moves of his own (moves\movex.json), 118 animation files (game file numbers given while he's in a match)
[moves] numbers: wrestlers\STING's own moves: 118 game file numbers from 0x3000 (in use now 118 of 4000; animation sets given 1, let go 0)
"""
SAMPLE_BAD = r"""[moves] the mod's built-in move library has 1200 moves, the exe's 0 (stamp 00000000): a mod and an exe of different builds, or no library file -- no library moves
[wrestlers] wrestlers\STING: 55 moves of his own (moves\movex.json), 118 animation files (game file numbers given while he's in a match)
"""

if __name__ == '__main__':
    if len(sys.argv) == 2 and sys.argv[1] == '--selftest':
        good = analyse(SAMPLE.splitlines())[1]
        bad = analyse(SAMPLE_BAD.splitlines())[1]
        ok = good[0].startswith('OWN ANIMATIONS PLAY') and bad[0].startswith('OWN ANIMATIONS OFF')
        print('selftest', 'passed' if ok else 'FAILED'); sys.exit(0 if ok else 1)
    if len(sys.argv) != 2: print(__doc__); sys.exit(2)
    with open(sys.argv[1], encoding='utf-8', errors='replace') as f:
        report(*analyse(f.read().splitlines()))
