#!/usr/bin/env bash
# A match (ring shot 92 s, fight 100 s) and an entrance (60 fps) side by side, each scene profiled: scenes.sh TAG [--cvar=v ...]
cd "$(dirname "$0")/../.."; t=$1; shift; export MSAA=${MSAA:-1}
nm -C --defined-only app/out/pc/renut | grep -iE " [tw] " | sort > out/prof/syms.txt
P(){ out/prof/sampler $(pgrep -f "[.]/renut .*$1.log" | tail -1) $2 out/prof/$3.txt >/dev/null 2>&1; }
(LAST_A=110 tools/svr/match.sh ${t}m 116 --svr_switch_words=true --achievements=false "$@" & (sleep 92; P ${t}m 3 ${t}m_ring; sleep 5; P ${t}m 6 ${t}m_match) &
 tools/svr/orton.sh ${t}o 124 --svr_switch_words=true --achievements=false --svr_60fps=true "$@" & (sleep 97; P ${t}o 6 ${t}o_ent; sleep 11; P ${t}o 6 ${t}o_pyro) & wait)
