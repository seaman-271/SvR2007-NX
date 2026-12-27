#!/usr/bin/env bash
# The gh-pages branch: the installer's page with its compiled parts (web/README.md). usage: make_pages.sh DIR
set -euo pipefail
root="$(cd "$(dirname "$0")/../../.." && pwd)"; mkdir -p "$1"
rsync -a --delete --exclude=/.git --exclude='__pycache__' "$root/web/site/" "$1/"
cp "$root/LICENSE" "$root/THIRD_PARTY_NOTICES.md" "$1/"; touch "$1/.nojekyll"
du -sh "$1"; find "$1" -type f -size +50M
