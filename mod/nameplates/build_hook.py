"""Package a frame hook using libs/N64Recomp/src/mod_symbols.cpp V1.
No game code or data. Pass the relocated BSS as argument 3.
"""
import json
import struct
import sys
import zipfile
from pathlib import Path


def words(*args):
    return struct.pack('<' + 'I' * len(args), *args)


def build(out):
    names = ['plate_frame_021']
    manifest = dict(id='unm_plates', version='0.2.1', display_name='Arena nameplates',
                    short_description='Entrance and VS graphics for Ultimate No Mercy 0.87.0',
                    authors=['Ultimate No Mercy Extended'], game_id='wwfnomercy',
                    minimum_recomp_version='0.1.0', native_libraries={'unm_plates': names})
    # addiu sp,-24 / save ra / la a2,storage / jal native / nop / restore ra / jr ra / pop
    stub = struct.pack('>9I', 0x27bdffe8, 0xafbf0014, 0x3c068100, 0x24c60050, 0x0c000000,
                       0, 0x8fbf0014, 0x03e00008, 0x27bd0018)
    binary = stub.ljust(80, b'\0')
    strings = ('.' + ''.join(names)).encode()
    strings += bytes(-len(strings) % 4)
    sym = b'N64RSYMS' + words(1, 1, 1, 1, 0, 0, 0, 0, 0, 1, len(strings)) + strings
    sym += words(0, 0, 0x81000000, len(binary), 0xa000, 1, 3)
    sym += words(0, len(stub))
    sym += words(8, 5, 80, 0x80000000) + words(12, 6, 80, 0x80000000)
    sym += words(16, 4, 0, 0xfffffffe)
    sym += words(0, 0, 1)  # DependencySelf
    for name in names:
        sym += words(strings.index(name.encode()), len(name), 0)
    sym += words(0, 0x1050, 0x80002730, 0)  # queue_frame_draw_passes, entry
    with zipfile.ZipFile(out, 'w') as mod:
        for name, data in [('mod.json', json.dumps(manifest)), ('mod_syms.bin', sym), ('mod_binary.bin', binary)]:
            mod.writestr(zipfile.ZipInfo(name), data)


if __name__ == '__main__':
    build(Path(sys.argv[1]))
