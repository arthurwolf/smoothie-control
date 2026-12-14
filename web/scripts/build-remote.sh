#!/usr/bin/env bash
# Whole-job runner: production web build only, returns web/dist as dist.tgz. Invoke only through ni-build arm.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run this script through ni-build.}"
source_root=$PWD;work_root="$(dirname "$source_root")/build-work";mkdir "$work_root";cp -R "$source_root/." "$work_root/";cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
bun install --ignore-scripts --frozen-lockfile
(cd web && SMOOTHIE_WEB_BASE=./ bun run build) > build.log 2>&1 || { tail -40 build.log; exit 1; }
tail -5 build.log
mkdir "$source_root/build-output";tar czf "$source_root/build-output/dist.tgz" -C web dist;cp build.log "$source_root/build-output/"
