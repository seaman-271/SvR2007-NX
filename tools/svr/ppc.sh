#!/usr/bin/env bash
# The PowerPC lines of generated functions: tools/svr/ppc.sh sub_XXXXXXXX ... ; callers: ppc.sh -c XXXXXXXX
cd "$(dirname "$0")/../../app/generated" || exit 1
if [ "$1" = -c ]; then awk -v t="0x${2,,}" '/^DEFINE_REX_FUNC\(/{f=$1} index(tolower($0),"// bl " t)||index(tolower($0),"// b " t){print f, $0}' renut_recomp.*.cpp; exit; fi
for f; do echo "== $f"; awk -v k="DEFINE_REX_FUNC($f)" 'index($0,k){p=1} p&&/^\t\/\/|^loc_/{print} p&&/^}/{exit}' renut_recomp.*.cpp; done
