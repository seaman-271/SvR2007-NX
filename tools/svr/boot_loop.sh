#!/usr/bin/env bash
# N boots side by side, each with its own save folder: which ones never reach the menus (mode 1)? A hung one's stacks go to
# out/boots/K.gdb.txt. usage: tools/svr/boot_loop.sh N [SECONDS] [--cvar=v ...]
set -u; root="$(cd "$(dirname "$0")/../.." && pwd)"; n=$1; secs=${2:-32}; shift 2; o="$root/out/boots"; mkdir -p "$o"; cd "$root/app/out/pc"
export LD_LIBRARY_PATH="$(dirname "$(find "$root/app/out/pc" "$root/sdk/out" -name librexruntime.so | head -1)")"
pids=()
for ((k = 0; k < n; k++)); do
  [ -d "$o/user$k" ] || cp -r --reflink=auto "$root/out/pc_user" "$o/user$k"; rm -f "$o/$k.gdb.txt"
  ./renut --log_file="$o/$k.log" --audio_mute=true --fullscreen=false --game_data_root="$root/app/assets" --user_data_root="$o/user$k" \
    --log_file_writer=false --svr_skip_intros=true --headless=true --headless_keyboard_text=PLAYER --input_script="14:START,18:START,22:START" "$@" > /dev/null 2>&1 & pids+=($!)
done
sleep "$secs"
for ((k = 0; k < n; k++)); do
  if grep -q "\[svr\] mode 1" "$o/$k.log"; then echo "boot $k: menus"; else echo "boot $k: NOT in the menus"
    timeout 60 gdb -p "${pids[$k]}" -batch -ex "set pagination off" -ex "thread apply all bt 14" > "$o/$k.gdb.txt" 2>/dev/null; fi
done
kill "${pids[@]}" 2>/dev/null; sleep 3; kill -9 "${pids[@]}" 2>/dev/null; wait 2>/dev/null
