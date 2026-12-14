"""Prepare or check private ECW arena QA runs. Never writes to a game.

Use an isolated 0.87.0 QA copy with exactly the seven ECW folders, installed
together. QA arena numbers start at 1. venue in state.csv is the underlying
extra, so also verify the ECW artwork in the private gameplay captures.
"""
import argparse
import csv
import json
import math
from pathlib import Path

QA = Path(__file__).resolve().parent
DATABASE = QA.parent / 'reports' / 'ecw-house-party-arenas' / 'ARENA_DATABASE.json'
STAGES = ('raw_is_war_wm_2000', 'sunday_night_heat', 'royal_rumble_wm_2000',
          'king_of_the_ring_wm_2000', 'survivor_series_wm_2000',
          'wrestlemania_wm_2000', 'summerslam_wm_2000')


def scenario(row, kind):
    slot = row['slot']
    filename = 'stagecpu_' + STAGES[slot] if kind == 'stage' else 'folder_arena'
    case = json.loads((QA / 'scenarios' / (filename + '.json')).read_text(encoding='utf8'))
    case.update(about=f"ECW {row['name']} {kind}", wrestlers=['0x0001', '0x0002'],
                arena=24 + slot, control=['cpu', 'cpu'], matches=1)
    case.pop('camera', None)
    if kind == 'walls':
        case['options'] = dict(qa_walls=1, announcers=True)
        case['expect'].append(dict(name='WM rear barrier at -690', when='any',
                                   check='stage == 2 and (bs_tries & 0xFFFF) == 0xFD4E'))
    case['expect'].extend([
        dict(name='expected base', when='any', check=f"stage == 2 and venue == {row['based_on']}"),
        dict(name='matrix integrity', when='always', check='bad_mtx == 0')
    ])
    return case


def check(row, kind, run):
    slot, base = row['slot'], row['based_on']
    log = (run / 'game_stderr.txt').read_text(encoding='utf8', errors='replace')
    if not any('[arenas]' in line and row['source_id'] in line and
               f'"{row["name"]}", based on {base},' in line for line in log.splitlines()):
        raise ValueError(f'{run} missing expected ECW folder')
    with (run / 'state.csv').open(newline='', encoding='utf-8-sig') as stream:
        records = list(csv.DictReader(stream))
    if any(int(r['bad_mtx'], 0) for r in records):
        raise ValueError(f'{run} invalid matrices')
    match = [r for r in records if r['stage'] == '2' and r['mode'] == '-6' and
             0 < int(r['match_frames'], 0) < 65535]
    if not match or max(int(r['match_frames'], 0) for r in match) <= 30:
        raise ValueError(f'{run} no active match')
    if any(int(r['venue'], 0) != base for r in match):
        raise ValueError(f'{run} unexpected base')
    if any(not math.isfinite(float(r[f's{i}_{axis}']))
           for r in match for i in (0, 1) for axis in 'xyz'):
        raise ValueError(f'{run} invalid coordinates')
    diagnostic = {int(r['bs_tries'], 0) & 0xffff for r in match}
    z = max(float(r[f's{i}_z']) for r in match for i in (0, 1))
    if kind == 'stage' and (z <= row['collision']['front'] or diagnostic.intersection(range(10, 20))):
        raise ValueError(f'{run} stage traversal check failed')
    if kind == 'walls' and (0xfd4e not in diagnostic or 0xfdee in diagnostic):
        raise ValueError(f'{run} check the WM barrier')
    print(f"PASS {slot:02d} {row['name']} {kind}, venue {base}, {len(match)} samples, max Z {z:g}")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=('prepare', 'check'))
    parser.add_argument('kind', choices=('singles', 'stage', 'walls'))
    parser.add_argument('path', type=Path, help='new scenario directory, or run directory with state.csv and game_stderr.txt')
    parser.add_argument('--slot', type=int, choices=range(7), help='required for check')
    args = parser.parse_args()
    arenas = json.loads(DATABASE.read_text(encoding='utf8'))['arenas']
    if args.mode == 'prepare':
        args.path.mkdir()
        for arena in arenas:
            target = args.path / f"ecw_{arena['slot']:02d}_{args.kind}.json"
            target.write_text(json.dumps(scenario(arena, args.kind), indent=2) + '\n', encoding='utf8')
    elif args.slot is None:
        parser.error('check requires --slot')
    else:
        check(arenas[args.slot], args.kind, args.path)
