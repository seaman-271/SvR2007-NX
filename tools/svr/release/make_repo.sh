#!/usr/bin/env bash
# One commit of a release folder on a new repository's branch. usage: make_repo.sh DIR BRANCH MESSAGE   (author: git config of the caller)
set -euo pipefail
cd "$1"; [ -d .git ] || git init -q -b "$2"
[ "$(git rev-parse --show-toplevel)" = "$(pwd -P)" ]
git add -A
# built files that the sources need, although their projects ignore them
for f in app/generated/rexglue.cmake app/thirdparty/reblue-XenosRecomp/thirdparty/dxc-bin/bin/x64/dxc-linux $(git ls-files -o -i --exclude-standard sdk/thirdparty/FFmpeg 2>/dev/null); do [ ! -f "$f" ] || git add -f "$f"; done
git commit -q -m "$3"; git ls-files | wc -l; git status --short | head
