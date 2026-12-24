#!/usr/bin/env python3
"""Read-only moveset and taunt audit (2026-12-24, universal moveset audit, Phase 1).

Reads the importer's own per-wrestler reports (conversion.json + moves.json + moves/movex.json) from one or more
wrestler roots and the No Mercy move index (ri move_index(): <source>_index.json), and writes one record per audited
move slot. Nothing is written into the wrestler folders. Developer tool: the user never needs to run it.

    python3 moveset_audit.py --index <dir with *_index.json> --out <dir> <wrestler-root> [<wrestler-root> ...]

Classification (the converter's own "conversion" values, Source verified from ri_wmmoves.cpp):
  identical_motion       -> A_EXACT              the source animation pair is byte-identical to the No Mercy move's
  source_animation       -> B_OWN_ON_CARRIER     the source animation is copied ("own:") and played on a stock carrier
                                                 move; if own animations do not run, the CARRIER is what is seen
  closest_native_motion  -> C_CLOSEST            a different No Mercy animation chosen by motion similarity
  target_engine_move     -> D_ENGINE_MOVE        no animation pair in the source record (strikes, reversals ...):
                                                 the No Mercy move chosen by the converter's ranking
  unconverted            -> E_UNRESOLVED         no compatible target; the slot keeps a stock default or is empty
"""
import argparse, collections, csv, json, os, sys

SLOT_GROUPS = [  # Inferred from the moves No Mercy's packer allows in each slot (move_index slots_by_layout)
    ((1, 4), 'standing_strike_combo'), ((5, 20), 'front_weak_grapple'), ((25, 60), 'front_strong_grapple'),
    ((70, 72), 'front_special'), ((73, 76), 'back_weak_grapple'), ((77, 80), 'back_strong_grapple'),
    ((81, 83), 'back_special'), ((84, 96), 'irish_whip_grapple'), ((97, 105), 'running_grapple'),
    ((106, 129), 'corner'), ((130, 142), 'turnbuckle_opponent'), ((143, 153), 'apron_ringside'),
    ((154, 162), 'ground_grapple'), ((163, 167), 'double_team'), ((168, 171), 'reversal'),
    ((172, 175), 'weak_strike'), ((176, 179), 'strong_strike'), ((180, 185), 'counter'),
    ((186, 206), 'running_attack'), ((207, 208), 'dodge'), ((209, 216), 'ground_attack'),
    ((217, 223), 'apron_or_outside_attack'), ((224, 226), 'entrance'), ((227, 230), 'standing_taunt'),
    ((231, 234), 'special_taunt'), ((235, 235), 'winning_taunt'), ((236, 255), 'submission_hold'),
    ((256, 281), 'diving_attack'), ((282, 291), 'other'),
]
TAUNT_SLOTS = set(range(227, 236))      # in-match taunts; 224..226 are the entrance slots
ENTRANCE_SLOTS = set(range(224, 227))
CLASS = {'identical_motion': 'A_EXACT', 'source_animation': 'B_OWN_ON_CARRIER', 'closest_native_motion': 'C_CLOSEST',
         'target_engine_move': 'D_ENGINE_MOVE'}


def group(slot):
    for (a, b), name in SLOT_GROUPS:
        if a <= slot <= b: return name
    return 'other'


def load_index(path):
    j = json.load(open(path, encoding='utf-8'))
    moves = {m['move']: m for m in j['moves']}
    names = {int(k): v for k, v in j.get('source_move_names', {}).items()}
    return moves, names


def source_key(conv):
    s = (conv.get('source') or {})
    g = s.get('game') if isinstance(s, dict) else None
    sid = conv.get('id') or ''
    for k in ('saturday_night', 'monday_night_raw', 'ecw_house_party', 'hulkamania64'):
        if (g and g.startswith(k)) or sid.startswith(k): return k
    return 'unknown'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--index', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('roots', nargs='+')
    a = ap.parse_args()
    idx = {}
    for key, file in (('saturday_night', 'sn_index.json'), ('ecw_house_party', 'ecw_index.json'),
                      ('hulkamania64', 'hulk_index.json'), ('monday_night_raw', 'mnr_index.json')):
        p = os.path.join(a.index, file)
        if os.path.exists(p): idx[key] = load_index(p)
    target = next(iter(idx.values()))[0]
    tname = lambda m: (target.get(m) or {}).get('name', '') if isinstance(m, int) else ''
    rows, wrestlers = [], []
    for root in a.roots:
        for dirpath, dirs, files in os.walk(root):
            dirs.sort()
            if 'conversion.json' not in files or 'moves.json' not in files: continue
            conv = json.load(open(os.path.join(dirpath, 'conversion.json'), encoding='utf-8'))
            ms = conv.get('moveset')
            if not isinstance(ms, dict) or 'slots' not in ms: continue
            src = source_key(conv)
            snames = idx.get(src, ({}, {}))[1]
            sname = lambda m: snames.get(m - m % 10, '') if isinstance(m, int) else ''
            wid, wname = conv.get('id', os.path.basename(dirpath)), conv.get('name', '')
            moves = json.load(open(os.path.join(dirpath, 'moves.json'), encoding='utf-8'))
            installed = moves.get('slots', [])
            own = {}
            mx = os.path.join(dirpath, 'moves', 'movex.json')
            if os.path.exists(mx): own = json.load(open(mx, encoding='utf-8')).get('moves', {})
            wrestlers.append({'id': wid, 'name': wname, 'source': src, 'own_moves': len(own),
                              'occupied_source_slots': ms.get('occupied_source_slots'),
                              'stance': (ms.get('review') or {}).get('stance', {}).get('status')})
            seen = set()
            for r in ms['slots']:
                ts, cat = r['target_slot'], r['category']
                cls = CLASS.get(r['conversion'], r['conversion'])
                inst = installed[ts][0] if ts < len(installed) else None
                row = {'source': src, 'wrestler_id': wid, 'wrestler': wname, 'category': cat,
                       'source_slot': r['source_slot'], 'target_slot': ts, 'slot_group': group(ts),
                       'source_move': r['source_move'], 'source_name': r.get('source_name') or sname(r['source_move']),
                       'target_move': r['target_move'], 'target_name': r.get('target_name') or tname(r['target_move']),
                       'installed_value': inst, 'special': r.get('special', False), 'classification': cls,
                       'similarity': r.get('motion_similarity_percent', r.get('pose_key_similarity_percent')),
                       'selection': r.get('selection', ''), 'record_overrides': r.get('record_overrides')}
                tm = target.get(r['target_move']) or {}
                row['target_submission'] = tm.get('submission')
                row['carrier_visible_if_own_fails'] = row['target_name'] if cls == 'B_OWN_ON_CARRIER' else ''
                rows.append(row)
                if cat != 'derived': seen.add(ts)
            for u in ms.get('unconverted', []):
                ts = u.get('target_slot', u.get('source_slot'))
                rows.append({'source': src, 'wrestler_id': wid, 'wrestler': wname, 'category': 'unconverted',
                             'source_slot': u.get('source_slot'), 'target_slot': ts, 'slot_group': group(ts or 0),
                             'source_move': u.get('source_move'), 'source_name': u.get('source_name') or sname(u.get('source_move')),
                             'target_move': u.get('target_move'), 'target_name': tname(u.get('target_move')),
                             'installed_value': installed[ts][0] if isinstance(ts, int) and ts < len(installed) else None,
                             'special': u.get('source_special', False), 'classification': 'E_UNRESOLVED',
                             'similarity': None, 'selection': u.get('reason', ''), 'record_overrides': None,
                             'target_submission': None, 'carrier_visible_if_own_fails': ''})
    os.makedirs(a.out, exist_ok=True)
    keys = list(rows[0].keys()) if rows else []
    with open(os.path.join(a.out, 'moveset_audit_slots.csv'), 'w', newline='', encoding='utf-8') as f:
        w = csv.DictWriter(f, keys); w.writeheader(); w.writerows(rows)
    # summaries
    S = collections.defaultdict(lambda: collections.Counter())
    carriers = collections.defaultdict(collections.Counter)
    for r in rows:
        k = r['source']
        S[k]['slots'] += 1
        S[k][r['classification']] += 1
        if r['target_slot'] in TAUNT_SLOTS and r['category'] != 'derived':
            S[k]['taunt_slots'] += 1; S[k]['taunt_' + r['classification']] += 1
            if r['classification'] == 'B_OWN_ON_CARRIER': carriers[k + ':taunt'][r['target_name']] += 1
        elif r['target_slot'] in ENTRANCE_SLOTS and r['category'] != 'derived':
            S[k]['entrance_slots'] += 1; S[k]['entrance_' + r['classification']] += 1
            if r['classification'] == 'B_OWN_ON_CARRIER': carriers[k + ':entrance'][r['target_name']] += 1
        elif r['classification'] == 'B_OWN_ON_CARRIER': carriers[k + ':moves'][r['target_name']] += 1
        if r['special'] and r['category'] != 'derived':
            S[k]['special_slots'] += 1; S[k]['special_' + r['classification']] += 1
    summary = {'wrestlers': collections.Counter(w['source'] for w in wrestlers),
               'by_source': {k: dict(v) for k, v in S.items()},
               'top_carriers': {k: v.most_common(12) for k, v in carriers.items()},
               'wrestler_list': wrestlers}
    json.dump(summary, open(os.path.join(a.out, 'moveset_audit_summary.json'), 'w', encoding='utf-8'), indent=1, ensure_ascii=False)
    print(json.dumps({k: summary[k] for k in ('wrestlers', 'by_source', 'top_carriers')}, indent=1, ensure_ascii=False))


if __name__ == '__main__':
    main()
