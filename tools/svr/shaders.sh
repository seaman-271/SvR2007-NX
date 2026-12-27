#!/usr/bin/env bash
# tools/switch_shaders.ps1's steps on Linux. "release" (build.sh's container): with Microsoft's Linux DXC and the translator built
# before. Otherwise DXC under Wine (tools/svr/dxc_wine).
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$root"
exe=out/xenos_recomp/XenosRecomp/XenosRecomp; common=app/thirdparty/reblue-XenosRecomp/XenosRecomp/shader_common.h
[ "${1:-}" = release ] || (. out/pcenv.sh; /usr/bin/ninja -C out/xenos_recomp XenosRecomp | tail -1)  # its own copy of the translator: never an older one
work=out/deko3d_shaders; early=$work/early_alpha_hlsl; spirv=$work/spirv; mkdir -p "$work"; rm -rf "$early" "$spirv"; mkdir -p "$early" "$spirv" out/dxc/tmp
export WINEPREFIX="$root/out/dxc/prefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml=" SVR_DXC_HELPER="$root/out/dxc/dxch.exe" SVR_DXC_TMP="$root/out/dxc/tmp"
unset DISPLAY WAYLAND_DISPLAY
BANJO_HLSL_DUMP_ONLY=1 $exe out/renut_shader_dump $work/early_alpha_pass1.cpp $common $early
python3 tools/renut_early_alpha.py $early
BANJO_HLSL_OVERRIDE=$early BANJO_DEKO3D_SPIRV_DIR=$spirv $exe out/renut_shader_dump $work/shader_cache_deko3d.cpp $common
ls $spirv | wc -l
[ "${1:-}" = spirv ] && exit 0
python3 tools/deko3d_shaders.py --spirv $spirv --out $work
python3 tools/deko3d_glsl_opt.py --in $work/glsl --out $work/glsl_opt
for h in 0567E1EB097EB829 B2AF404D40215C87; do  # the near crowd is drawn in instances (svr_crowd_instances)
  sed -n "/void main/,\$p" $work/glsl_opt/vs_$h.glsl | grep -q "g_UboVertex.v\[7[456]u\]" && { echo "vs_$h: its matrix is not read by instance"; exit 1; }
done
python3 tools/deko3d_shader_package.py --glsl $work/glsl_opt --out app/out/renut_switch
[ "${1:-}" != release ] || { mkdir -p app/out/pc/renut_gpu; cp $work/shader_cache_deko3d.cpp app/out/pc/renut_gpu/shader_cache.cpp; }
python3 tools/renut_switch_shader_cache.py --pc app/out/pc
