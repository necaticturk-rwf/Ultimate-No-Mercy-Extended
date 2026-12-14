"""Opt-in real-ROM regressions. Read only the fixture inputs, never operate on the given game.
python test_ecw_arenas.py ri_cli.exe path-to-0.87.0-with-WM-extras ECW.z64 [--fault-injection]
The last flag requires a developer build with UNM_ARENA_FIXTURE. No ROMs in public CI.
"""
import argparse
from array import array
from hashlib import sha256
import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def run_tests(cli, game, source, fault, root):
    for name in ('Ultimate No Mercy.exe', 'firstrun/hdrfill.bin',
                 'firstrun/romimport/frozen/wm_painter_order.json',
                 'content/modextra.bin', 'content/wmport.bin', 'content/firstrun.json'):
        (root / name).parent.mkdir(exist_ok=True, parents=True)
        shutil.copyfile(game / name, root / name)
    shutil.copytree(game / 'roms', root / 'roms')
    raw = source.read_bytes()
    assert sha256(raw).hexdigest() == '817bbb62eefe6030434d3869065e9e110cd7a7f2d13566bddf66c9dd4019b901'
    names = ['Hardcore TV', 'TNN', 'House Party', 'Hardcore Heaven', 'Nov.to Remember', 'Hostile City', 'Heatwave']
    ids = ['ecw_house_party_sk_v1_2_arena_%02d' % i for i in range(7)]
    arenas = root / 'arenas'
    keep = ['arenas/My Arena/arena.json', 'arenas/My Arena/files/5000.bin', 'settings/general.json',
            'saves/wwf.nomercy.us.bin', 'stories/intro.json', 'select_pages.json',
            'controller_map.txt', 'arenas/Revenge/arena.json', 'arenas/Revenge/files/5667.bin',
            'arenas/WM2000/arena.json', 'arenas/WM2000/files/5000.bin']
    for group, count in [('SN', 58), ('MNR', 67), ('ECW', 64)]:
        for i in range(count):
            keep += [f'wrestlers/{group}/{i}/{file}' for file in ('moves.json', 'model/files.bin', 'music.ogg')]
    for name in keep:
        (root / name).parent.mkdir(exist_ok=True, parents=True)
        if name.endswith('arena.json'):
            base = 10 if 'Revenge' in name else 13
            (root / name).write_text(json.dumps({'name': Path(name).parent.name, 'based_on': base}))
        else:
            (root / name).write_text(name)
    before = {p: digest(p) for p in root.rglob('*') if p.is_file()}

    def unchanged():
        assert all(digest(p) == h for p, h in before.items())
        assert all(p in before or p.relative_to(root).parts[0] in ('.unm-arena-history', 'arenas')
                   for p in root.rglob('*') if p.is_file())

    def run(op, *args, rom=source, ok=True, inject=False):
        cmd = [cli, 'arena-' + op, root, *args]
        if op != 'undo':
            cmd += ['--rom', rom]
        env = os.environ.copy()
        if inject:
            env['UNM_FIXTURE_FAIL_AFTER_FIRST'] = '1'
        proc = subprocess.run(cmd, capture_output=True, env=env)
        assert proc.returncode == 0 if ok else proc.returncode != 0, (op, proc.returncode, proc.stderr[:500])
        return json.loads(proc.stdout) if proc.stdout else {}

    def installed():
        return sorted(arenas.glob('*ecw_house_party*'))

    def install(*args, **kw):
        return run('import', '--confirm', *args, **kw)

    def undo(**kw):
        return run('undo', '--confirm', **kw)

    bad = root.parent / 'bad.z64'
    for data in (raw[:-4], raw[:12345] + bytes([raw[12345] ^ 1]) + raw[12346:], bytes(len(raw))):
        bad.write_bytes(data)
        run('scan', rom=bad, ok=False)
    for kind in ('H', 'I'):
        swapped = array(kind, raw)
        swapped.byteswap()
        bad.write_bytes(swapped.tobytes())
        assert run('scan', rom=bad)['discovered'] == 7
    scan = run('scan')
    assert scan['selected'] == 0 and scan['ready'] and scan['installed'] == 0
    assert [v['name'] for v in scan['arenas']] == names
    assert [v['source_id'] for v in scan['arenas']] == ids
    assert [v['stage_parts'] for v in scan['arenas']] == [14,14,21,24,17,22,12]
    assert [v['entrance_parts'] for v in scan['arenas']] == [33,33,34,43,21,45,15]
    assert [v['collision']['walk_cells'] for v in scan['arenas']] == [1803,1803,2684,2681,836,2089,812]
    assert [v['collision']['walls'] for v in scan['arenas']] == [23,23,35,37,11,29,3]
    assert not installed() and not (root/'.unm-arena-history').exists()
    print('PASS exact ROM, both swapped orders, wrong/truncated/corrupt ROM, catalog, stage, entrance, collision')
    run('import', '--all', ok=False)
    install(ok=False)
    pack = root / 'content/wmport.bin'
    saved = pack.read_bytes()
    pack.write_bytes(saved[:-1])
    install('--all', ok=False)
    pack.write_bytes(saved)
    note = root / 'content/firstrun.json'
    current = note.read_bytes()
    stale = json.loads(current)
    stale['extras_bits'] = 0
    note.write_text(json.dumps(stale))
    install('--all', ok=False)
    stale = json.loads(current)
    # Refuse the opposite WM/Revenge layout before resolving any packed IDs.
    stale['romimport']['packs_sources'] ^= 1
    note.write_text(json.dumps(stale))
    install('--all', ok=False)
    note.write_bytes(current)
    existing = arenas/'My Arena/arena.json'
    data = existing.read_bytes()
    existing.write_text('{"name":"HARDCORE TV","based_on":13}')
    assert run('scan')['conflicts'] == 1
    install(ids[0], ok=False)
    existing.write_bytes(data)
    lock = root / '.unm-roster-import.lock'
    lock.mkdir()
    install('--all', ok=False)
    lock.rmdir()
    assert not installed()
    for i in (0, 5):
        report = install(ids[i])
        assert report['selected'] == 1 and len(installed()) == 1
        out = installed()[0]
        assert (out/'label.bin').stat().st_size == 2096
        assert json.loads((out/'arena.json').read_text())['name'] == names[i]
        unchanged()
        undo()
    print('PASS missing confirmation, no selection, stale pack, lock, isolated Hardcore TV / Hostile City pilots')
    install(ids[1], ids[3])
    a, b = installed()
    original = (a/'label.bin').read_bytes()
    (a/'label.bin').write_bytes(b'user')
    undo(ok=False)
    assert (a/'label.bin').read_bytes() == b'user' and b.exists()
    (a/'label.bin').write_bytes(original)
    moved = arenas/'moved'
    a.rename(moved)
    assert run('scan')['installed'] == 2
    install(ids[1], ok=False)
    moved.rename(a)
    undo()
    assert not installed()
    if fault:
        install('--all', inject=True, ok=False)
        assert not installed()
        print('PASS injected interruption after first publish')
    report = install('--all')
    assert len(installed()) == 7
    for row in report['created']:
        folder = arenas / row['folder']
        assert len(row['sha256']) > 150
        for filename, expected in row['sha256'].items():
            assert digest(folder/filename) == expected
    assert install('--all')['selected'] == 0
    entry = installed()[0] / 'arena.json'
    data = entry.read_bytes()
    binding = json.loads(data)
    binding['pack'] = 'different'
    entry.write_text(json.dumps(binding))
    run('scan', ok=False)
    entry.write_bytes(data)
    assert len(installed()) == 7
    manifest = root / '.unm-arena-history' / report['transaction'] / 'complete.json'
    manifest.rename(manifest.with_name('pending.json'))
    install('--all', ok=False)
    undo()
    assert not installed()
    unchanged()
    assert not any(p.suffix in ['.n64', '.z64', '.v64'] for p in (root/'.unm-arena-history').rglob('*'))
    print('PASS multi/all, edited and moved arenas, hashes, repeat import, pending recovery and rollback')
    print('PASS untouched fixture files', len(before), '(189 synthetic wrestler directories)')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('cli', 'game', 'source'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--fault-injection', action='store_true')
    args = parser.parse_args()
    if not __debug__:
        raise RuntimeError('Run without -O')
    with TemporaryDirectory(prefix='unm-arena-') as tmp:
        run_tests(args.cli.resolve(), args.game.resolve(), args.source.resolve(),
                  args.fault_injection, Path(tmp)/'game')
