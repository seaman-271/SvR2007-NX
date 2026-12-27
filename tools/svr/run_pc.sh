#!/usr/bin/env bash
# vsync is off: with the monitor off a window gets one frame a second (the game paces itself). HEADLESS=1: a virtual display, no captures.
# USERDIR: another save folder (one per run when several go at once).
# One PC test run: tools/svr/run_pc.sh SECONDS NAME [--cvar=value ...]. Muted, own profile, log and captures in out/pc_runs/NAME.
set -u
root="$(cd "$(dirname "$0")/../.." && pwd)"; secs=$1; name=$2; shift 2
runs="$root/out/pc_runs/$name"; user="${USERDIR:-$root/out/pc_user}"; mkdir -p "$runs" "$user"; bin="$runs/bin"; rm -rf "$bin"; mkdir -p "$bin"
# its own program folder (captures and svr_frames.csv go beside the program), so runs can go side by side
for f in "$root"/app/out/pc/*; do case "${f##*/}" in renut) ln "$f" "$bin/renut";; capturas|*.csv|CMakeFiles) ;; *) ln -s "$f" "$bin/";; esac; done
[ -n "${MODS:-}" ] && ln -s "$MODS" "$bin/mods"  # MODS: a mods folder for this run
cd "$bin" || exit 1
export LD_LIBRARY_PATH="$(dirname "$(find "$root/app/out/pc" "$root/sdk/out" -name librexruntime.so | head -1)")"
touch "$runs/.start"; : > "$runs/$name.log"
wrap=(); [ -n "${HEADLESS:-}" ] && wrap=(gamescope --backend headless -W 1280 -H 720 -w 1280 -h 720 -r 60 --)
timeout -k 5 "$secs" "${wrap[@]}" ./renut --log_file="$runs/$name.log" --audio_mute=true --fullscreen=false --renut_vsync=false \
  --game_data_root="$root/app/assets" --user_data_root="$user" \
  --nfsmw_captura_cada_s=${EVERY:-10} --nfsmw_captura_max=${MAXCAP:-200} --log_file_writer=false "$@" > "$runs/stdout.txt" 2> "$runs/stderr.txt"
echo "exit $? (124: stopped after $secs s)"
rm -f "$runs"/captura_*.png; [ -d captures ] && { rm -rf "$runs/captures"; mv captures "$runs/"; }; find ./capturas \( -name '*.png' -o -name 'video_*' -o -name '*.mp4' \) -exec mv -t "$runs" {} + 2>/dev/null; mv svr_frames.csv glow.bin "$runs/" 2>/dev/null; cd "$runs"; rm -rf "$bin"
ls "$runs"
