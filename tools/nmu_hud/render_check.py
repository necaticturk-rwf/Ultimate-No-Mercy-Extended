"""Check synthetic F5 off/on/off frames read back from the D3D12 swap chain."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def verify(before, visible, after):
    if before != after or before[:2] != b'BM':
        raise ValueError('F5 did not restore the original frame')
    w, h = struct.unpack_from('<ii', before, 18)
    stride = (3*w + 3) & ~3
    if len(visible) != 54 + stride*h or len(before) != len(visible):
        raise ValueError('Unexpected screenshot size')
    scale = min(w/1920, h/1080)

    def pixel(x, y):
        col = int(w/2 + scale*(x-960))
        row = h - 1 - int(h/2 + scale*(y-540))
        return struct.unpack_from('BBB', visible, 54 + stride*row + col*3)

    # Bottom-up BGR. Upper half stays identical. Test each tile away from the
    # dynamic letters, then look for the white ink in both participant names.
    if before[54 + stride*(h//2):] != visible[54 + stride*(h//2):]:
        raise ValueError('HUD changed the top half of the picture')
    for left, results in [(433, 'WWLWW'), (843, 'LWWLW')]:
        for i, result in enumerate(results):
            b, g, r = pixel(160+left+i*66+8, 806+134)
            if not (r > 120 and g < 60 and b < 60 if result == 'W' else 20 < r < 100 and b >= r):
                raise ValueError(f'Incorrect {result} tile at {left}, slot {i}: BGR {b,g,r}')
    for start in (206, 1360):
        if sum(min(pixel(x, y)) > 185 for x in range(start, start+350, 2)
               for y in range(898, 940, 2)) < 150:
            raise ValueError('Missing name ink')
    return f'D3D12 readback passed at {w}x{h}: both names, ten result colours, F5 on/off.'


def run(folder):
    with tempfile.TemporaryDirectory() as shots:
        env = dict(os.environ, WCW_QA_DRAW_EVERY='1', WCW_NATIVE_SHOTS=shots)
        p = subprocess.run([folder/'NMU_Preview.exe', '--check-render'], env=env, cwd=folder,
                           capture_output=True, timeout=45)
        log = p.stderr.decode(errors='replace')
        print(log)
        if any(reason in log for reason in ('no DXGI factory', 'no Direct3D 12 device', 'no swap chain')):
            return '::warning::D3D12 readback unavailable on this host. Manual Windows GPU check required.'
        p.check_returncode()
        return verify(*[(Path(shots)/f'{n:05.1f}s.bmp').read_bytes() for n in (0, 2, 3)])


if __name__ == '__main__':
    result = run(Path(sys.argv[1]).resolve())
    print(result)
    if 'GITHUB_STEP_SUMMARY' in os.environ:
        with open(os.environ['GITHUB_STEP_SUMMARY'], 'a', encoding='utf8') as report:
            print(result, file=report)
