#!/usr/bin/env bash
# Copies what is published to TREE: sources and tools, no game data, no builds. The page's compiled parts go to the gh-pages branch. usage: make_tree.sh TREE
set -euo pipefail
root="$(cd "$(dirname "$0")/../../.." && pwd)"; mkdir -p "$1"
rsync -a --delete --delete-excluded --exclude=/.git --exclude=/out --exclude=/package --exclude=/sd-card --exclude=/pgo --exclude=/natives --exclude=/dist --exclude=/docs/svr2007-notes.md --exclude=/docs/katamari-notes.md --exclude=/tools/switch/icon/katamari_icon.jpg \
  --exclude=/app/out --exclude=/app/assets --exclude=/app/cache --include=/app/generated/rexglue.cmake --exclude='/app/generated/*' \
  --exclude=/web/site/kit --exclude=/web/site/wasm --exclude=/web/site/vendor --exclude=/build.sh --exclude=/build.bat \
  --exclude=/tools/svr/release/container_build.sh --exclude=/tools/svr/release/wsl_build.sh --exclude=/tools/svr/release/Containerfile \
  --exclude=/sdk/out --exclude='__pycache__' --exclude='*.log' --exclude='*.iso' --exclude='*.xex' --exclude='*.exe' --exclude='*.nro' "$root/" "$1/"
rsync -a --delete "$root/out/release_pgo/" "$1/pgo-inplace/"  # the profile moved to /svr2007 (pgo_move.py)
du -sh "$1"; find "$1" -type f | wc -l
