#!/usr/bin/env bash
# The six-man Armageddon Hell in a Cell match on PC: tools/svr/cell.sh NAME [SECONDS] [--cvar=v ...]; its own save folder.
set -u; root="$(cd "$(dirname "$0")/../.." && pwd)"; name=$1; secs=${2:-190}; shift 2
u="$root/out/users/$name"; mkdir -p "$root/out/users"; [ -d "$u" ] || cp -r --reflink=auto "$root/out/pc_user" "$u"
s="14:START,18:START,22:START,26:A,30:A,33:DOWN,33.5:DOWN,34:DOWN,34.5:DOWN,35:DOWN,35.5:DOWN,37:A"
s="$s,40:DOWN,40.5:DOWN,41:DOWN,41.5:DOWN,42:DOWN,42.5:DOWN,44:A,48:UP,49:A"; for t in $(LC_ALL=C seq 53 2 ${LAST_A:-150}); do s="$s,${t}:A"; done
USERDIR="$u" "$root/tools/svr/run_pc.sh" "$secs" "$name" --svr_skip_intros=true --headless=true --headless_keyboard_text=PLAYER \
  --svr_switch_prompts=true --svr_frame_log=true --svr_switch_words=true --achievements=false --disable_msaa=false --msaa_level=${MSAA:-1} \
  --banjo_hot_guard_calls=0 "--input_script=$s" "$@" | head -1
