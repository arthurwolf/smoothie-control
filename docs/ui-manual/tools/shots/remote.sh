#!/usr/bin/env bash
# Whole-job runner executed by `ni-build arm` on ni-vm: builds the harness and renders every prepared documentation shot.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run this script through ni-build.}"
source_root=$PWD;work_root="$(dirname "$source_root")/shots-work";mkdir "$work_root";cp -R "$source_root/." "$work_root/";cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
out="$source_root/shots-output";mkdir "$out"
trap 'cp -f *.log "$out/" 2>/dev/null || true' EXIT
bun install --ignore-scripts --frozen-lockfile > install.log 2>&1 || { tail -20 install.log; exit 1; }
mkdir -p web/shots-harness
cp docs/ui-manual/tools/shots/harness/* web/shots-harness/
mkdir -p web/shots-harness/public
printf '[' > icons/index.json;first=1;for f in icons/*.png;do s=$(stat -c %s "$f");if [ $first = 0 ];then printf ',' >> icons/index.json;fi;first=0;printf '{"path":"%s","byte_length":%s}' "$f" "$s" >> icons/index.json;done;printf ']' >> icons/index.json
bun docs/ui-manual/tools/shots/prepare.ts web/shots-harness/public "$(cat shot-kinds.txt)"
(cd web && bun --bun ./node_modules/vite/bin/vite.js build --config shots-harness/vite.config.ts) > build.log 2>&1 || { tail -40 build.log; exit 1; }
cp -R icons shots-dist/icons
bun web/shots-harness/shoot.ts "$out" > shots.log 2>&1 || { tail -c 4000 shots.log; exit 1; }
tail -c 8000 shots.log
