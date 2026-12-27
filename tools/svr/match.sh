#!/usr/bin/env bash
# A one on one match on PC (entrances skipped, the bell at about 95 s): tools/svr/match.sh NAME [SECONDS] [--cvar=v ...]; its own save folder.
set -u; root="$(cd "$(dirname "$0")/../.." && pwd)"; name=$1; secs=${2:-125}; shift 2
u="$root/out/users/$name"; mkdir -p "$root/out/users"; [ -d "$u" ] || cp -r --reflink=auto "$root/out/pc_user" "$u"
s="14:START,18:START,22:START"; for t in $(LC_ALL=C seq 26 2.5 ${LAST_A:-110}); do s="$s,$t:A"; done
USERDIR="$u" "$root/tools/svr/run_pc.sh" "$secs" "$name" --svr_skip_intros=true --headless=true --headless_keyboard_text=PLAYER \
  --svr_switch_prompts=true --svr_frame_log=true --disable_msaa=false --msaa_level=${MSAA:-2} --banjo_hot_guard_calls=0 "--input_script=$s" "$@" | head -1
