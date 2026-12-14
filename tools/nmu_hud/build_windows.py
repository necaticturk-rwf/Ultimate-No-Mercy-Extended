"""Package only the ROM-free HUD diagnostics, using the port's llvm-mingw, DirectX headers and SDL2."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
PORT = ROOT / 'exe/WWFNoMercyRecomp'
RUNTIME = PORT / 'lib/N64ModernRuntime'
DOC = ROOT / 'docs/nmu_hud'


def build(out, llvm, dx, sdl, temp):
    out.mkdir(parents=True, exist_ok=False)
    compiler = llvm / 'bin' / ('x86_64-w64-mingw32-clang++' + ('.exe' if os.name == 'nt' else ''))
    base = [compiler, '-std=c++20', '-O1', '-static', '-s', '-march=nehalem', '-ffunction-sections',
            '-fdata-sections', '-Wl,--gc-sections', '-fms-extensions', '-include', 'intrin.h',
            '-D_WIN32_WINNT=0x0A00', '-DWINVER=0x0A00', '-DNOMINMAX=', '-DNOMERCY_STANDALONE=1',
            '-ffile-prefix-map=' + str(ROOT) + '=.', '-ffile-prefix-map=' + str(llvm) + '=toolchain']
    if os.name != 'nt':
        # Windows resolves Windows.h and windows.h as the same file.
        (temp / 'Windows.h').symlink_to(llvm / 'x86_64-w64-mingw32/include/windows.h')
    for inc in [temp, dx/'include/directx', dx/'include/dxguids', dx/'include', sdl/'include',
                'src/main', 'include', RUNTIME/'thirdparty', RUNTIME/'thirdparty/concurrentqueue',
                RUNTIME/'ultramodern/include', RUNTIME/'librecomp/include', RUNTIME/'N64Recomp/include']:
        base += ['-I', inc]
    base += ['src/main/nmu_hud/' + f + '.cpp' for f in ('nmu_hud', 'data', 'recent_form')]
    base += ['src/main/lodepng/lodepng.cpp']
    subprocess.run(base + [HERE/'test.cpp', '-o', out/'NMU_Test.exe'], cwd=PORT, check=True)
    subprocess.run(base + ['src/main/arcade_view.cpp', 'src/main/arcade_view_d3d12.cpp',
                           'src/main/arcade_platform_win32.cpp', HERE/'preview_win.cpp',
                           sdl/'lib/x64/SDL2.lib', '-ld3d12', '-ldxgi', '-ld3dcompiler_47',
                           '-luser32', '-lshell32', '-lole32', '-luuid', '-o', out/'NMU_Preview.exe'],
                   cwd=PORT, check=True)

    shutil.copyfile(sdl/'lib/x64/SDL2.dll', out/'SDL2.dll')
    assets = out/'assets/nmu_hud'
    assets.mkdir(parents=True)
    for name in ('plate.png', 'type.png', 'w.png', 'l.png', 'd.png', 'nc.png', 'empty.png',
                 'barlowcondensed-OFL.txt', 'robotocondensed-OFL.txt', 'nmu_hud_config.json', 'nmu_live_data.json'):
        shutil.copyfile(PORT/'assets/nmu_hud'/name, assets/name)
    for name in ('stage.png', 'NMU_HUD_README.md', 'NMU_HUD_TEST_PLAN.md'):
        shutil.copyfile(DOC/name, out/name)
    shutil.copyfile(ROOT/'LICENSE', out/'LICENSE.txt')
    licenses = out/'licenses'
    licenses.mkdir()
    for name, path in [('SDL2', sdl/'COPYING.txt'), ('LLVM', llvm/'LICENSE.TXT'), ('DirectX-Headers', dx/'LICENSE'),
                       ('xxHash', RUNTIME/'thirdparty/xxHash/LICENSE'), ('N64Recomp', RUNTIME/'N64Recomp/LICENSE')]:
        shutil.copyfile(path, licenses/(name+'.txt'))
    for name, path in [('json', RUNTIME/'thirdparty/json/json.hpp'), ('lodepng', PORT/'src/main/lodepng/lodepng.h')]:
        notice = path.read_text(encoding='utf8').split('*/', 1)[0]
        (licenses/(name+'.txt')).write_text(notice+'*/\n', encoding='utf8')
    if os.name == 'nt':
        subprocess.run([out/'NMU_Test.exe', 'assets/nmu_hud'], cwd=out, check=True)
        subprocess.run([out/'NMU_Preview.exe', '--check-input'], cwd=out, check=True, timeout=30)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='a new directory outside the checkout')
    parser.add_argument('--llvm', type=Path, default=ROOT/'toolchain/llvm-mingw')
    parser.add_argument('--dx', type=Path, default=ROOT/'toolchain/mingw/DirectX-Headers')
    parser.add_argument('--sdl', type=Path, default=PORT/'third_party/sdl2-src')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        build(args.output.resolve(), args.llvm.resolve(), args.dx.resolve(), args.sdl.resolve(), Path(temp))
