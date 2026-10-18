#!/usr/bin/env bash
# Whole-job runner for the web controls card: input unit tests, vue-tsc type check and a production build. Invoke only through ni-build.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run this script through ni-build.}"
source_root=$PWD;work_root="$(dirname "$source_root")/controls-work";mkdir "$work_root";cp -R "$source_root/." "$work_root/";cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
bun install --ignore-scripts --frozen-lockfile
st=0;bun test packages/browser-platform/src/test > tests.log 2>&1 || st=$?;tail -25 tests.log
ty=0;bun ./node_modules/vue-tsc/bin/vue-tsc.js --noEmit > types.log 2>&1 || ty=$?;cat types.log
bs=0;(cd web && bun run build) > build.log 2>&1 || bs=$?;tail -5 build.log
tt=0;bun ./node_modules/typescript/bin/tsc --noEmit -p web/tsconfig.tools.json > tools.log 2>&1 || tt=$?;cat tools.log
sh=125;if test $bs -eq 0;then sh=0;bun web/scripts/controls-shots.ts > shots.log 2>&1 || sh=$?;fi;tail -c 4000 shots.log || true
bs2=125;if test $bs -eq 0;then bs2=0;bun web/scripts/indicators-shots.ts > ind.log 2>&1 || bs2=$?;fi;tail -c 3000 ind.log || true
mkdir "$source_root/qualification-output";cp *.log "$source_root/qualification-output/";cp indicators-*.png indicators-report.json controls-*.png controls-shots-report.json "$source_root/qualification-output/" 2>/dev/null || true
printf '{"tests":%s,"types":%s,"tools":%s,"build":%s,"shots":%s}\n' $st $ty $tt $bs $sh > "$source_root/qualification-output/result.json"
