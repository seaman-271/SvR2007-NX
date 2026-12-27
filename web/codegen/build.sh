#!/usr/bin/env bash
# Builds codegen.mjs / codegen.wasm with Emscripten. Usage: web/codegen/build.sh <output folder> (em++ and cmake on the PATH)
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd); sdk=$root/sdk; out=$1
mkdir -p "$out/obj/templates" "$out/obj/rex"
cmake -DTEMPLATE_SOURCE_DIR=$sdk/resources/templates -DTEMPLATE_OUTPUT_DIR=$out/obj/templates -P $sdk/cmake/embed_templates.cmake
printf '#pragma once\n#define REXGLUE_VERSION_STRING "0.10.0"\n#define REXGLUE_VERSION_FLOOR "0.10.0"\n#define REXGLUE_VERSION_CHANNEL "dev"\n' > "$out/obj/rex/version.h"
inc=(-I$sdk/include -I$sdk/thirdparty/inja/single_include -I$sdk/thirdparty/inja/third_party/include -I$sdk/thirdparty/disasm
     -I$sdk/src/codegen -I$sdk/src/codegen/builders -I$out/obj/templates -I$out/obj -I$sdk/thirdparty/simde -I$sdk/thirdparty/simde/simde
     -I$sdk/thirdparty/fmt/include -I$sdk/thirdparty/spdlog/include -I$sdk/thirdparty/xxHash -I$sdk/thirdparty/cli11/include -I$sdk/thirdparty/tomlplusplus/include)
flags=(-O2 "-ffile-prefix-map=$root/=" -DNDEBUG -DREXGLUE_WEB=1 -DREX_PLATFORM_LINUX=1 -DSPDLOG_COMPILED_LIB -DSPDLOG_FMT_EXTERNAL -fwasm-exceptions -fno-strict-aliasing
       -ffunction-sections -Wno-everything)
core=(cvar logging utf8 string_buffer filesystem hash)
src=($(ls $sdk/src/codegen/*.cpp $sdk/src/codegen/ppc/*.cpp $sdk/src/codegen/builders/*.cpp | grep -vE "project_recompiler|test_support")
     $sdk/src/system/export_resolver.cpp $sdk/src/system/guest_path.cpp $root/web/codegen/main.cpp $sdk/thirdparty/fmt/src/format.cc $sdk/thirdparty/fmt/src/os.cc
     $sdk/thirdparty/spdlog/src/*.cpp $sdk/thirdparty/disasm/*.c $sdk/thirdparty/xxHash/xxhash.c)
for c in "${core[@]}"; do src+=($sdk/src/core/$c.cpp); done
objs=()
: > "$out/obj/jobs"
for s in "${src[@]}"; do
    o=$out/obj/$(echo "${s#$root/}" | tr / _).o; objs+=("$o")
    [ "$o" -nt "$s" ] && continue
    case $s in *.c) c="emcc" ;; *) c="em++ -std=c++23 -fno-char8_t -include rex/codegen/function_types.h" ;; esac
    case $s in *thirdparty*) c=${c/ -include rex\/codegen\/function_types.h/} ;; esac
    echo "$c ${flags[*]} ${inc[*]} -c $s -o $o" >> "$out/obj/jobs"
done
xargs -P "${JOBS:-6}" -d '\n' -I{} sh -c '{}' < "$out/obj/jobs"
em++ -O2 -fwasm-exceptions "${objs[@]}" -Wl,--gc-sections -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4GB -sSTACK_SIZE=8MB -sMODULARIZE=1 \
    -sEXPORT_ES6=1 -sINVOKE_RUN=0 -sEXIT_RUNTIME=0 -sFORCE_FILESYSTEM=1 -sEXPORTED_RUNTIME_METHODS=FS,callMain -sENVIRONMENT=web,worker,node \
    -o "$out/codegen.mjs"
ls -la "$out"/codegen.*
