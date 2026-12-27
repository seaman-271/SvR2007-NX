#!/usr/bin/env bash
# The optimised Switch build from a training session: tools/svr/final_build.sh CARD_FOLDER. Copies the newest
# pgo/banjo_pgo_N.stream of the card (made by app/out/switch-pgo-gen's NRO) to out/training/, merges it into pgo-inplace/ and
# builds app/out/switch-pgo-use (PGO + LTO). No source may have changed since the training build.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$root"; export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
card="${1:?the svr2007-nx folder of the SD card}"
stream="$(ls -t "$card"/pgo/banjo_pgo_*.stream | head -1)"
newer="$(find app/src app/generated sdk/src sdk/include -newer app/out/switch-pgo-gen/renut.nro \( -name '*.cpp' -o -name '*.h' -o -name '*.inc' -o -name '*.c' \) | head)"
[ -z "$newer" ] || { echo "changed since the training build (their profile would be lost):"; echo "$newer"; exit 1; }
if ls pgo-inplace/*.gcda > /dev/null 2>&1; then mv pgo-inplace "out/pgo-inplace_$(date +%m%d_%H%M%S)"; fi
rm -rf out/training; mkdir -p out/training pgo-inplace; cp "$stream" out/training/
python3 tools/pgo_merge.py out/training pgo-inplace
b=app/out/switch-pgo-use
cmake -S app -B $b -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$root/tools/switch/cmake/switch-devkitA64.cmake" \
  -DREXSDK_DIR="$root/sdk" -DREX_SWITCH_OPUS=OFF -DBANJO_GLSLANG_VALIDATOR=/usr/bin/glslangValidator \
  -DBANJO_PGO=use -DBANJO_SWITCH_LTO=ON -DBANJO_SWITCH_LTO_JOBS="${LTO_JOBS:-8}" > out/cfg_use.log
/usr/bin/ninja -C $b -j12 > out/build_use.log 2>&1 || { grep -E "error|undefined" out/build_use.log | head; exit 1; }
grep -ciE "mismatch" out/build_use.log || true
echo "built: $b/renut.nro; then tools/svr/package.sh \"$root/$b\""
