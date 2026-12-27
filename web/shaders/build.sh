#!/usr/bin/env bash
# The installer's shader tools in WebAssembly, from this project's sources (inside docker.io/emscripten/emsdk:4.0.15):
#   web/shaders/build.sh OUT BUILD
# After the scripts of nfsmw-nx-installer (StevensND) and renut_nx_ultimate_installer (ChanseyIsTheBest), GPL-3.0.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"; here=$root/web/shaders; out=$1; build=$2; mkdir -p "$out" "$build"
X=$root/app/thirdparty/reblue-XenosRecomp/XenosRecomp; T=$root/sdk/thirdparty; U=$root/app/thirdparty/uam
em=(-sEXPORT_ES6=1 -sMODULARIZE=1 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web,worker,node)
em++ -std=c++20 -O2 "-ffile-prefix-map=$root/=" -I"$X/.." -I"$X" -I"$T/fmt/include" -I"$T/xxHash" -include "$here/renut_hlsl_pch.h" -fexceptions \
  -Wno-null-arithmetic -Wno-switch -fms-extensions -DFMT_HEADER_ONLY -DXXH_INLINE_ALL ${TRANSLATOR_DEFS:--DRENUT_RECOMP} \
  "$here/renut_hlsl_frontend.cpp" "$X/shader_recompiler.cpp" -o "$out/renut_hlsl.mjs" -sEXPORT_NAME=createRenutHlslModule \
  "${em[@]}" -sINVOKE_RUN=0 -sEXIT_RUNTIME=0 -sSTACK_SIZE=4MB -sEXPORTED_RUNTIME_METHODS=FS,callMain & a=$!
em++ -std=c++20 -O3 "$here/bpe_shaders_web.cpp" -o "$out/bpe_shaders.mjs" -sEXPORT_NAME=createBpeModule "${em[@]}" \
  -sMAXIMUM_MEMORY=4GB -sEXPORTED_FUNCTIONS=_scan,_get,_bad,_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPU32 & b=$!
emcmake cmake -G "Unix Makefiles" -S "$U" -B "$build" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_C_FLAGS=-DPIPE_ARCH_LITTLE_ENDIAN" \
  "-DCMAKE_CXX_FLAGS=-DPIPE_ARCH_LITTLE_ENDIAN" > "$build/cmake.log" 2>&1 || { tail "$build/cmake.log"; exit 1; }
cmake --build "$build" --target uamlib -j "${JOBS:-4}" > "$build/ninja.log" 2>&1 || { grep -m5 error "$build/ninja.log"; exit 1; }
em++ -std=c++17 -O2 -I"$U" "$here/uam_wasm.cpp" "$build/libuamlib.a" -o "$out/uam.mjs" -sEXPORT_NAME=createUamModule "${em[@]}" \
  -sINITIAL_MEMORY=64MB -sSTACK_SIZE=8MB -sEXPORTED_FUNCTIONS=_banjo_uam_init,_banjo_uam_compile,_banjo_uam_log,_banjo_uam_free,_malloc,_free \
  -sEXPORTED_RUNTIME_METHODS=UTF8ToString,HEAPU8,HEAPU32
wait $a; wait $b
