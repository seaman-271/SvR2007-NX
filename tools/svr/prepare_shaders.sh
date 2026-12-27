#!/usr/bin/env bash
# The Switch shaders of every pipeline seen in play, compiled here and built into the NRO (app/out/renut_switch/deko3d_prepared.bin):
# the console then draws with them at once instead of with slow stand-ins while it compiles them. Run after shaders.sh.
# Lists: the console's (out/session*/pipeline_list.bin), the PC's and those in pipelines/. Without any: each shader's general form.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$root"
args=(); for f in out/session*/pipeline_list.bin app/out/pc/pipeline_list.bin out/pc_runs/*/pipeline_list.bin pipelines/*.bin; do [ -f "$f" ] && args+=(--list "$f"); done
[ ${#args[@]} -gt 0 ] || args=(--generic)
out=app/out/renut_switch
python3 tools/deko3d_variant_cache.py "${args[@]}" --jobs $(nproc) --out "$root/$out/deko3d_prepared.bin"
python3 - "$out" <<'P'
import os,sys
o=sys.argv[1]; inc=os.path.relpath(f'{o}/deko3d_prepared.bin','app')
t=('// tools/svr/prepare_shaders.sh\n#include <cstddef>\n#include <cstdint>\n__asm__(".section .rodata.svr_prepared,\\"a\\"\\n"\n'
 '        ".global g_svrPreparedShaders\\n.type g_svrPreparedShaders, %object\\n.balign 16\\n"\n'
 f'        "g_svrPreparedShaders:\\n.incbin \\"{inc}\\"\\n"\n        ".size g_svrPreparedShaders, .-g_svrPreparedShaders\\n.previous\\n");\n'
 f'extern const size_t g_svrPreparedShadersSize = {os.path.getsize(o+"/deko3d_prepared.bin")};\n')
open(f'{o}/deko3d_prepared_switch.cpp','w').write(t)
P
