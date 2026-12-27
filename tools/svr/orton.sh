#!/usr/bin/env bash
# Randy Orton's entrance on PC (pyro at about 113-122 s): tools/svr/orton.sh NAME [SECONDS] [--cvar=v ...]; its own save folder.
set -u; root="$(cd "$(dirname "$0")/../.." && pwd)"; name=$1; secs=${2:-124}; shift 2
u="$root/out/users/$name"; mkdir -p "$root/out/users"; [ -d "$u" ] || cp -r --reflink=auto "$root/out/pc_user" "$u"
s="14:START,18:START,22:START"; for t in $(seq 26 4 46); do s="$s,$t:A"; done; for t in $(seq 49 $((48 + ${UPS:-13}))); do s="$s,$t:UP"; done
for t in $(seq 64 4 88); do s="$s,$t:A"; done
s="$s${EXTRA:+,$EXTRA}"
USERDIR="$u" "$root/tools/svr/run_pc.sh" "$secs" "$name" --svr_skip_intros=true --headless=true --headless_keyboard_text=PLAYER \
  --svr_switch_prompts=true --svr_frame_log=true --disable_msaa=false --msaa_level=${MSAA:-2} --banjo_hot_guard_calls=0 "--input_script=$s" "$@" | head -1
