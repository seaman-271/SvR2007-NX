#!/usr/bin/env bash
# Play the PC test build: keyboard or an Xbox-style pad, with sound. Saves in out/play_user. Extra --cvar=value options are passed on.
root="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$root/out/play_user"; cd "$root/app/out/pc" || exit 1
export LD_LIBRARY_PATH="$(dirname "$(find "$root/app/out/pc" "$root/sdk/out" -name librexruntime.so | head -1)")"
exec ./renut --game_data_root="$root/app/assets" --user_data_root="$root/out/play_user" --log_file="$root/out/play_user/last.log" \
  --mnk_mode=true --fullscreen=false --svr_skip_intros=true "$@"
