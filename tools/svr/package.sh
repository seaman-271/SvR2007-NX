#!/usr/bin/env bash
# The SD card folder: package/switch/svr2007-nx (NRO, options file, game_root = the extracted disc, as hard links: no
# second 6.5 GB). FAT32: refuses a file of 4 GiB or more. usage: tools/svr/package.sh [BUILD_DIR]
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"; b="${1:-$root/app/out/switch}"; out="$root/package/switch/svr2007-nx"
game="$(readlink -f "$root/app/assets")"
big="$(find "$game" -type f -size +4294967294c)"; [ -z "$big" ] || { echo "too big for FAT32: $big"; exit 1; }
# std::thread::detach throws on the Switch (no pthread_detach in libnx): a build with it crashed at the first frame.
nm="${DEVKITPRO:-/opt/devkitpro}/devkitA64/bin/aarch64-none-elf-nm"
symbols="$("$nm" -C "$b/renut")"
if grep -q "std::thread::detach" <<< "$symbols"; then echo "refused: the build calls std::thread::detach"; exit 1; fi
# Host code that enters the game without its registers in x27 (the crash at the first entrance, 2026-12-26).
python3 "$root/tools/fixed_ctx_check.py" "$b/renut" --src "$root/app/src" --objdump "${nm%nm}objdump" || { echo "refused: see fixed_ctx_check above"; exit 1; }
mkdir -p "$out"
cp "$b/renut.nro" "$out/svr2007-nx.nro"; cp "$root/app/svr2007_switch.toml" "$out/svr2007.toml"
[ -d "$out/game_root" ] || cp -rl "$game" "$out/game_root" 2>/dev/null || cp -r "$game" "$out/game_root"
echo "$(find "$out/game_root" -type f | wc -l) game files, $(du -shL "$out" | cut -f1) in $out"
