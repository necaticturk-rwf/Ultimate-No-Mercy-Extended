#!/usr/bin/env bash
# Builds the seven NMU Asset Smoke Test add-on files (M5.2.3A) on Linux: converter -> desk_data.h -> zig cc (MIPS) -> ld.lld ->
# RecompModTool (the repository's own N64Recomp copy). No ROM, no game build: the only game input is syms/dump.toml.
#   nmu-lab/asset-smoke/build.sh [OUT_DIR]        (default: nmu-lab/asset-smoke/build)
# Writes OUT/files/<name>.nrm for  off  single_std single_nolook single_rgb200  full_std full_nolook full_rgb200
# Needs: zig 0.14.0 (PyPI ziglang==0.14.0), ld.lld, cmake, ninja, a C++ compiler, python3. NMU_ZIG: a zig command.
# NMU_ONLY="off full_std" builds just those names. The RecompModTool is built once into OUT/n64recomp (or NMU_TOOL_DIR).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
OUT="$(mkdir -p "${1:-$HERE/build}" && cd "${1:-$HERE/build}" && pwd)"
N64R="$REPO/exe/WWFNoMercyRecomp/lib/N64ModernRuntime/N64Recomp"
SYMS="$REPO/exe/WWFNoMercyRecomp/syms/dump.toml"
PILOT="$REPO/nmu-lab/original-asset-converter/pilot/NMU_Executive_Desk_Pilot_v0.1"
CONV="$REPO/nmu-lab/original-asset-converter/convert.py"
if [ -n "${NMU_ZIG:-}" ]; then ZIG="$NMU_ZIG"; elif command -v zig >/dev/null 2>&1; then ZIG=zig; else ZIG="python3 -m ziglang"; fi

TOOLDIR="${NMU_TOOL_DIR:-$OUT/n64recomp}"
TOOL="$TOOLDIR/RecompModTool"
if [ ! -x "$TOOL" ]; then
  cmake -S "$N64R" -B "$TOOLDIR" -G Ninja -DCMAKE_BUILD_TYPE=Release >"$OUT/n64recomp-configure.log"
  cmake --build "$TOOLDIR" --target RecompModTool >"$OUT/n64recomp-build.log"
fi

FLAGS=(-target mips-freestanding-none -mcpu=mips2 -mabi=32 -O2 -G0 -mno-abicalls -mno-odd-spreg
       -Xclang -target-feature -Xclang +nooddspreg -mno-check-zero-division -fomit-frame-pointer -fno-builtin -nostdinc
       -ffreestanding -ffunction-sections -fno-jump-tables -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Werror -Werror=section
       -I "$REPO/libs/AkiMods/common/include")

# the three data variants: the converter's output for the pilot, one setting changed at a time
declare -A CONVARGS=( [std]="" [nolook]="--plain" [rgb200]="--vertex-rgb 200,200,200" )
for v in std nolook rgb200; do
  mkdir -p "$OUT/data/$v"
  # shellcheck disable=SC2086
  python3 -I "$CONV" "$PILOT" "$OUT/data/$v/conv" ${CONVARGS[$v]} >"$OUT/data/$v/convert.log"
  python3 -I "$HERE/tools/gen_data.py" "$OUT/data/$v/conv" "$OUT/data/$v/desk_data.h" >"$OUT/data/$v/gen_data.log"
done

mkdir -p "$OUT/files"
# name  mode  variant-number  data-variant  description
BUILDS=(
  "off:0:0:std:Mode OFF: the stock Locker Room, nothing is built; it only writes log lines."
  "single_std:1:0:std:Mode SINGLE (std): desk_left_pedestal only; WM_LOOK on, vertex bytes 255,255,255."
  "single_nolook:1:1:nolook:Mode SINGLE (nolook): desk_left_pedestal only; WM_LOOK off (the one change)."
  "single_rgb200:1:2:rgb200:Mode SINGLE (rgb200): desk_left_pedestal only; vertex bytes 200,200,200 (the one change)."
  "full_std:2:0:std:Mode FULL (std): the seven desk parts; WM_LOOK on, vertex bytes 255,255,255."
  "full_nolook:2:1:nolook:Mode FULL (nolook): the seven desk parts; WM_LOOK off (the one change)."
  "full_rgb200:2:2:rgb200:Mode FULL (rgb200): the seven desk parts; vertex bytes 200,200,200 (the one change)."
)
for b in "${BUILDS[@]}"; do
  IFS=: read -r name mode var dv desc <<<"$b"
  if [ -n "${NMU_ONLY:-}" ] && ! [[ " $NMU_ONLY " == *" $name "* ]]; then continue; fi
  W="$OUT/work/$name"; mkdir -p "$W"
  rm -f "$W/mod.o"
  $ZIG cc "${FLAGS[@]}" -DSMOKE_MODE="$mode" -DSMOKE_VARIANT="$var" -I "$OUT/data/$dv" -c "$HERE/src/nmu_asset_smoke.c" -o "$W/mod.o" 2>&1 | grep -v "small-data accesses" || true
  test -s "$W/mod.o"
  ld.lld "$W/mod.o" -nostdlib -T "$REPO/libs/AkiMods/common/mod.ld" -Map "$W/mod.map" \
    --unresolved-symbols=ignore-all --emit-relocs -e 0 --no-nmagic -gc-sections -o "$W/mod.elf"
  sed -e "s#@SYMS@#$SYMS#" -e "s#@LABEL@#$name#g" -e "s#@DESC@#$desc#" "$HERE/mod.template.toml" >"$W/mod.toml"
  (cd "$W" && "$TOOL" mod.toml "$W")
  test -s "$W/nmu_asset_smoke.nrm"
  cp "$W/nmu_asset_smoke.nrm" "$OUT/files/$name.nrm"
  echo "built: files/$name.nrm ($(stat -c %s "$OUT/files/$name.nrm") bytes)"
done
