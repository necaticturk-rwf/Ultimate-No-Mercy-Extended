"""Audit private 0.1.1 diagnostic logs. No image data or ROM required.
Example: python test_plate_trace.py --nitro-pair plates-123-456.log
"""
import argparse
import collections
import re
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('logs', type=Path, nargs='+')
parser.add_argument('--nitro-pair', action='store_true',
                    help='require a settled two-line Nitro caption and test the orange inset')
args = parser.parse_args()

for path in args.logs:
    counts = collections.Counter()
    paired = 0
    for row in path.read_text().splitlines():
        if not row:
            continue
        ver, number, *fields = row.split()
        assert ver == '0.1.1'
        d = dict(f.split('=', 1) for f in fields if '=' in f)
        result = d['result']
        counts[result] += 1
        before, after = d['dl'].split('/')
        step, t = int(d['step']), int(d['t'])
        assert int(d['list'], 16) in (0x8015cda8, 0x80164da8)
        assert 0 <= int(d['bytes']) < 0x8000
        if step % 6 == 4:
            counts['video'] += 1
            assert result == 'pass'
        if result not in ('patched', 'text') or d['mode'] == 'observe':
            assert before == after, number
            continue
        assert d['mode'] == 'apply' and step % 6 == 5 and 0 < t < 144
        if result == 'patched':
            assert int(d['replay']) in (24, 46, 68, 90)
        boxes = [tuple(map(int, box.split(','))) for box in re.findall(r'->\[([0-9,-]+)\]', row)]
        assert 1 <= len(boxes) == int(d['lines']) <= 3
        if args.nitro_pair and len(boxes) == 2 and 32 <= t <= 128:
            paired += 1
            for left, top, right, bottom in boxes:
                assert 564 <= left < right <= 1356 and 744 <= top < bottom <= 856, number
                assert abs(left + right - 1920) <= 1
            upper, lower = sorted(boxes, key=lambda box: box[1])
            assert upper[3] < lower[1]
    assert counts and (not args.nitro_pair or paired)
    print(path.name, dict(counts), 'nitro pairs', paired)
