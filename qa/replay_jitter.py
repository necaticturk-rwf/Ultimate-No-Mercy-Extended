#!/usr/bin/env python3
"""replayjit (2026-11-26, GitHub issue #3): Smooth Motion over a match, from a picture trace (WCW_VIEW_TRACE; the lag, scene and
shown columns). Made for qa\scenarios\vis_replay_jitter.json and vis_replay_pause.json, whose runner sets WCW_VIEW_TRACE.

  python qa/replay_jitter.py <trace.csv> [--bin 5] [--max-unmatched 2.0]

Per bin of seconds (the trace's clock): pictures, updates, the timing error (each picture step's game moment shown -- vi_prev +
k (vi - vi_prev) -- against the screen's step, rms ms), updates never shown, the lag, the replay bits seen (scene word & 0xF: 2 and 8
while an instant replay plays), pauses of the game's updates (more than 8 retraces), and the keyed point loads: how many a picture,
how many found last update's to blend from, and the points that did not (they move in the game's 30 steps a second).
--max-unmatched: exit 1 when more than that percentage of the keyed loads of the pictures with any found none (the men stepping)."""
import csv, sys, math, argparse

ap = argparse.ArgumentParser()
ap.add_argument('trace'); ap.add_argument('--bin', type=float, default=5.0); ap.add_argument('--max-unmatched', type=float, default=None)
a = ap.parse_args()
T = 1000.0 / 60.0
P = []; h = None
for r in csv.reader(open(a.trace, newline='')):
    if not r: continue
    if r[0] == 'P' and r[1] == 'pic': h = r; continue
    if r[0] == 'P' and h and len(r) == len(h):
        d = dict(zip(h, r))
        P.append({k: (int(v, 16) if k == 'scene' else float(v)) for k, v in d.items() if k != 'P'})
if not h or 'scene' not in h: sys.exit(f'{a.trace}: no lag / scene columns (a trace from before replayjit)')
P.sort(key=lambda r: r['pic'])
bins = {}
for x, y in zip(P, P[1:]):
    b = bins.setdefault(int(y['t_ms'] // (a.bin * 1000.0)), dict(n=0, e2=0.0, skip=0, lag=[], scene=0, gap=0, pics=0, ups=0, keyed=0, matched=0, unm=0))
    b['pics'] += 1; b['lag'].append(y['lag']); b['scene'] |= int(y['scene']) & 0xF
    b['keyed'] += y['loads_keyed']; b['matched'] += y['loads_matched']; b['unm'] += y['verts_unmatched']
    if y['serial'] != x['serial']: b['ups'] += 1
    if y['serial'] > x['serial'] + 1: b['skip'] += int(y['serial'] - x['serial'] - 1)
    if y['vi'] - y['vi_prev'] > 8: b['gap'] += 1
    if y['snap'] or x['snap'] or y['pic'] != x['pic'] + 1 or y['vi_prev'] <= 0 or x['vi_prev'] <= 0 or y['vi'] - y['vi_prev'] > 8 or x['vi'] - x['vi_prev'] > 8: continue
    nd = round((y['t_ms'] - x['t_ms']) / T)
    if nd < 1: continue
    e = ((y['vi_prev'] + y['k'] * (y['vi'] - y['vi_prev'])) - (x['vi_prev'] + x['k'] * (x['vi'] - x['vi_prev']))) * T - nd * T
    b['n'] += 1; b['e2'] += e * e
print(f"{a.trace}: {len(P)} pictures")
print("  t(s)  pics  ups  rms_ms  unshown  lag_ms(min/max)  replay  pauses  keyed  matched  unmatched_points (a picture)")
K = M = 0
for k in sorted(bins):
    b = bins[k]
    rms = math.sqrt(b['e2'] / b['n']) if b['n'] else float('nan')
    print(f"{k * a.bin:6.0f} {b['pics']:5d} {b['ups']:4d} {rms:7.2f} {b['skip']:8d}  {min(b['lag']):7.1f}/{max(b['lag']):7.1f}     {b['scene']:X}     {b['gap']:4d}  {b['keyed'] / b['pics']:6.0f}  {b['matched'] / b['pics']:6.0f}  {b['unm'] / b['pics']:8.0f}")
    K += b['keyed']; M += b['matched']
share = 100.0 * (K - M) / K if K else 0.0
print(f"keyed point loads that found none to blend from: {share:.1f}% of {K:.0f}")
if a.max_unmatched is not None and share > a.max_unmatched:
    print(f"FAIL: more than {a.max_unmatched}%"); sys.exit(1)
