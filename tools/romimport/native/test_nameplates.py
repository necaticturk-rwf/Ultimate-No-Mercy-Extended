"""Run without a ROM on Windows CI. --rom and --game enable private conversion tests.
Only copy the four compatibility files and portable.txt into a new sandbox.
"""
import argparse
import hashlib
import json
import shutil
import subprocess
import tempfile
import zipfile
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('cli', type=Path)
parser.add_argument('--wine', action='store_true')
parser.add_argument('--rom', type=Path)
parser.add_argument('--game', type=Path)
parser.add_argument('--previous', type=Path)
parser.add_argument('--base-release', type=Path, help='install through v0.1.0 first to test a chained upgrade')
args = parser.parse_args()
db = Path(__file__).resolve().parents[3] / 'reports/revenge-nameplates/NAMEPLATE_DATABASE.json'
shows = json.loads(db.read_text())['shows']
assert len({s['id'] for s in shows}) == 6
assert [s['target_arena'] for s in shows] == [10, 11, 12, 14, 15, 16]
assert [s['source_slot'] for s in shows] == [0, 4, 3, 1, 2, 5]


def run(*values, ok=True, cli=None):
    cmd = (['wine64'] if args.wine else []) + [str(cli or args.cli)]
    result = subprocess.run(cmd + [str(x) for x in values], capture_output=True, timeout=60)
    assert result.returncode == (0 if ok else 1), (cmd, values, result.returncode, result.stderr)
    return result.stdout.decode('ascii').strip()


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def snapshot(root):
    return {str(p.relative_to(root)): digest(p) for p in root.rglob('*')
            if p.is_file() and '.unm-nameplate-history' not in p.parts}


def test(tmp):
    game = tmp / 'fixture'
    game.mkdir()
    for p in ['Ultimate No Mercy.exe', 'portable.txt', 'firstrun/mod_syms.bin',
              'wwf.nomercy.us.z64', 'mods/nomercy_arcade.nrm']:
        (game / p).parent.mkdir(exist_ok=True)
        if args.game:
            shutil.copyfile(args.game / p, game / p)
        else:
            (game / p).write_bytes(b'unsupported')
    for p in (['saves/save.bin', 'select_pages.json', 'stories/story.json', 'mods.json',
               'settings.json', 'controllers.json', 'mods/other.dll', 'mod_config/nomercy_arcade.json',
               'wrestlers/user/video.bin', 'wrestlers/user/theme.bin', 'nameplates/custom/own.txt'] +
              [f'wrestlers/w{i}/model.bin' for i in range(189)] +
              [f'arenas/ECW{i}/arena.json' for i in range(7)]):
        (game / p).parent.mkdir(parents=True, exist_ok=True)
        (game / p).write_text(p)
    before = snapshot(game)
    hist = game / '.unm-nameplate-history'
    undo = ['plate-undo', game, '--confirm']
    query = lambda a: run('plate-query', game, a)
    run('plate-upgrade', game, '--confirm', ok=False)
    assert query(10) == 'wwf'
    bad = tmp / 'bad.z64'
    bad.write_bytes(bytes.fromhex('80371240') + bytes(16777212))
    run('plate-check', bad, ok=False)
    bad.write_bytes(b'short')
    run('plate-check', bad, ok=False)
    run('plate-import', game, bad, '--all', ok=False)
    run('plate-import', game, bad, '--all', '--confirm', ok=False)
    # Reproduce a crash with a published file and one uncommitted staged file.
    txn = hist / '00000001'
    key = 'nameplates/revenge_nitro/layers.tex'
    meta = 'nameplates/revenge_nitro/nameplate.json'
    (game / key).parent.mkdir(parents=True, exist_ok=True)
    (game / key).write_bytes(b'pending')
    (txn / 'stage' / meta).parent.mkdir(parents=True)
    (txn / 'stage' / meta).write_bytes(b'staged')
    journal = dict(schema=1, transaction=txn.name,
                   files={key: digest(game / key), meta: digest(txn / 'stage' / meta)})
    pending = txn / 'pending.json'
    pending.write_text(json.dumps(journal))
    (game / key).write_bytes(b'user edit')
    run(*undo, ok=False)
    assert (game / key).read_bytes() == b'user edit'
    (game / key).write_bytes(b'pending')
    pending.write_text(json.dumps(dict(journal, files={'../settings.json': 'bad'})))
    run(*undo, ok=False)
    pending.write_text(json.dumps(journal))
    run(*undo)
    assert (txn / 'backup' / key).read_bytes() == b'pending'
    assert (txn / 'stage' / meta).is_file() and snapshot(game) == before
    print('PASS synthetic, isolation, missing, rejection, manifest, edit guard, pending recovery', flush=True)
    if not args.rom:
        return
    assert args.game
    raw = bytearray(args.rom.read_bytes())
    expected = ['{id} {target_arena} {bytes} {tex_sha256} {preview_bgra_sha256}'.format(**s) for s in shows]
    assert run('plate-check', args.rom).splitlines() == expected
    run('plate-check', game / 'wwf.nomercy.us.z64', ok=False)
    for n in [2, 4]:
        swap = bytearray(len(raw))
        for i in range(n):
            swap[i::n] = raw[n-i-1::n]
        bad.write_bytes(swap)
        assert run('plate-check', bad).splitlines() == expected
    zipped = tmp / 'test.zip'
    with zipfile.ZipFile(zipped, 'w') as z:
        z.writestr('test.z64', raw)
    assert run('plate-check', zipped).splitlines() == expected
    raw[-1] ^= 1
    bad.write_bytes(raw)
    run('plate-check', bad, ok=False)
    bad.write_bytes(raw[:-1])
    run('plate-check', bad, ok=False)
    print('PASS fingerprints, three byte orders, ZIP, six TEX, previews', flush=True)
    install = ['plate-import', game, args.rom]
    all_six = install + ['--all', '--confirm']
    nitro = shows[0]['id']
    run(*install, nitro, nitro, '--confirm', ok=False)
    run(*install, nitro, '--confirm')
    assert query(10) == nitro and query(11) == 'wwf'
    run(*all_six)
    after = snapshot(game)
    run(*all_six, ok=False)
    assert snapshot(game) == after
    for s in shows:
        assert query(s['target_arena']) == s['id']
    for i in [0, 7, 13, 22]:
        assert query(i) == 'wwf'
    for p in [game / key, game / meta]:
        old = p.read_bytes()
        p.unlink()
        assert query(10) == 'wwf'
        p.write_bytes(b'{"schema":1,"schema":2}')
        assert query(10) == 'wwf'
        run(*all_six, ok=False)
        p.write_bytes(old)
    assign = ['plate-assign', game, 10]
    run(*assign, shows[2]['id'], '--confirm')
    assert query(10) == shows[2]['id']
    run(*assign, 'wwf', '--confirm')
    assert query(10) == 'wwf'
    run(*undo)
    assert query(10) == shows[2]['id']
    run(*undo)
    assert snapshot(game) == after
    run(*undo)
    assert query(10) == nitro and query(11) == 'wwf'
    run(*undo)
    assert snapshot(game) == before
    run(*all_six)
    run(*undo)
    assert snapshot(game) == before
    print('PASS single, batch, repeated, assignments, fallback, undo, protected file hashes')

    if args.previous:
        run(*all_six, cli=args.base_release or args.previous)
        if args.base_release:
            run('plate-upgrade', game, '--confirm', cli=args.previous)
        run(*assign, shows[2]['id'], '--confirm', cli=args.previous)
        old = snapshot(game)
        upgrade = ['plate-upgrade', game, '--confirm']
        run(*upgrade[:-1], ok=False)
        # A changed file in either manifest must fail before the first move.
        for p in [game / 'mods/unm_plates.nrm', game / 'mods/unm_plates.dll',
                  game / key, next((game / 'nameplates/assignments').rglob('*.json'))]:
            content = p.read_bytes()
            p.write_bytes(b'edited')
            changed = snapshot(game)
            run(*upgrade, ok=False)
            assert snapshot(game) == changed
            p.write_bytes(content)
        run(*upgrade)
        assert query(10) == shows[2]['id']
        current = snapshot(game)
        pair = [Path('mods/unm_plates.' + ext) for ext in ('dll', 'nrm')]
        assert {k for k in old if old[k] != current[k]} == set(map(str, pair))
        assert current.keys() == old.keys()
        txn = max(hist.iterdir())
        assert all(digest(txn / 'old' / p) == old[str(p)] for p in pair)
        run(*upgrade, ok=False)
        for p in [game / pair[0], txn / 'old' / pair[1]]:
            content = p.read_bytes()
            p.write_bytes(b'edited')
            run(*undo, ok=False)
            p.write_bytes(content)
            assert snapshot(game) == current
        run(*undo)
        assert snapshot(game) == old
        # Simulate interruption with new DLL live, NRM still staged.
        run(*upgrade)
        txn = max(hist.iterdir())
        (txn / 'complete.json').rename(txn / 'pending.json')
        (txn / 'stage' / 'mods').mkdir(parents=True, exist_ok=True)
        (game / pair[1]).rename(txn / 'stage' / pair[1])
        run(*undo)
        assert snapshot(game) == old
        run(*undo)
        if args.base_release:
            run(*undo, cli=args.previous)
        run(*undo)
        assert snapshot(game) == before
        print('PASS published release migration, assignments, edit guard, rollback and recovery')

with tempfile.TemporaryDirectory(dir='.') as d:
    test(Path(d).resolve().relative_to(Path.cwd()))
