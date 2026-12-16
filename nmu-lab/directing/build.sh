#!/usr/bin/env bash
# Builds the NMU Directing add-on (nmu_directing.nrm) on Linux, the way libs/AkiMods/build.ps1 builds the bundled mods:
# zig cc (MIPS) -> ld.lld -> RecompModTool (built here from the repository's own N64Recomp copy). No ROM, no game build:
# the only game input is the port's symbol file, exe/WWFNoMercyRecomp/syms/dump.toml.
#   nmu-lab/directing/build.sh [OUT_DIR]          (default: nmu-lab/directing/build)
# Needs: zig 0.14.0 (PyPI: ziglang==0.14.0), ld.lld, cmake, ninja and a C++ compiler.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
OUT="$(mkdir -p "${1:-$HERE/build}" && cd "${1:-$HERE/build}" && pwd)"
N64R="$REPO/exe/WWFNoMercyRecomp/lib/N64ModernRuntime/N64Recomp"
SYMS="$REPO/exe/WWFNoMercyRecomp/syms/dump.toml"
# zig: NMU_ZIG (a command, e.g. a path to the zig binary), else zig on PATH, else the PyPI wheel's module
if [ -n "${NMU_ZIG:-}" ]; then ZIG="$NMU_ZIG"; elif command -v zig >/dev/null 2>&1; then ZIG=zig; else ZIG="python3 -m ziglang"; fi

TOOL="$OUT/n64recomp/RecompModTool"
if [ ! -x "$TOOL" ]; then
  cmake -S "$N64R" -B "$OUT/n64recomp" -G Ninja -DCMAKE_BUILD_TYPE=Release >"$OUT/n64recomp-configure.log"
  cmake --build "$OUT/n64recomp" --target RecompModTool >"$OUT/n64recomp-build.log"
fi

# The same flags as libs/AkiMods/build.ps1 (no odd single-precision FPRs: the mod recompiler mis-handles them)
FLAGS=(-target mips-freestanding-none -mcpu=mips2 -mabi=32 -O2 -G0 -mno-abicalls -mno-odd-spreg
       -Xclang -target-feature -Xclang +nooddspreg -mno-check-zero-division -fomit-frame-pointer -fno-builtin -nostdinc
       -ffreestanding -ffunction-sections -Wall -Wextra -Wno-unused-parameter -Werror -Werror=section
       -I "$REPO/libs/AkiMods/common/include")
rm -f "$OUT/nmu_directing.o"
$ZIG cc "${FLAGS[@]}" -c "$HERE/src/nmu_directing.c" -o "$OUT/nmu_directing.o" 2>&1 | grep -v "small-data accesses" || true
test -s "$OUT/nmu_directing.o"
ld.lld "$OUT/nmu_directing.o" -nostdlib -T "$REPO/libs/AkiMods/common/mod.ld" -Map "$OUT/mod.map" \
  --unresolved-symbols=ignore-all --emit-relocs -e 0 --no-nmagic -gc-sections -o "$OUT/mod.elf"
sed "s#@SYMS@#$SYMS#" "$HERE/mod.template.toml" >"$OUT/mod.toml"
(cd "$OUT" && "$TOOL" mod.toml "$OUT")
test -s "$OUT/nmu_directing.nrm"
echo "built: $OUT/nmu_directing.nrm ($(stat -c %s "$OUT/nmu_directing.nrm") bytes)"
