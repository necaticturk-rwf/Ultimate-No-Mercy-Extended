#!/usr/bin/env bash
# Builds and runs the add-on's host test for the three modes (static check on a simulated memory; nothing about the game itself).
#   nmu-lab/asset-smoke/test/run_host_test.sh [BUILD_DIR]     (needs gcc/cc and python3; the data header is made from the converter)
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
OUT="$(mkdir -p "${1:-$HERE/build}/host" && cd "${1:-$HERE/build}/host" && pwd)"
PILOT="$REPO/nmu-lab/original-asset-converter/pilot/NMU_Executive_Desk_Pilot_v0.1"
python3 -I "$REPO/nmu-lab/original-asset-converter/convert.py" "$PILOT" "$OUT/conv" >/dev/null
python3 -I "$HERE/tools/gen_data.py" "$OUT/conv" "$OUT/desk_data.h" >/dev/null
CC="${CC:-cc}"
rc=0
for m in 0 1 2; do
  "$CC" -std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -DNMU_HOST_TEST -DSMOKE_MODE=$m -I "$OUT" \
    "$HERE/src/nmu_asset_smoke.c" "$HERE/test/host_test.c" -o "$OUT/host_test_$m"
  "$OUT/host_test_$m" | tee "$OUT/host_test_$m.txt" || rc=1
done
exit $rc
