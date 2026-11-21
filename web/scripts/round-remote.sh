#!/usr/bin/env bash
# Whole-job runner: tests, type check, build and round-layout screenshots. Invoke only through ni-build.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run this script through ni-build.}"
source_root=$PWD;work_root="$(dirname "$source_root")/round-work";mkdir "$work_root";cp -R "$source_root/." "$work_root/";cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
bun install --ignore-scripts --frozen-lockfile
# packages/core tests, including the native-vs-Wasm parity cases that need the compiled native binary, run in native/core/qualification/run.sh.
st=0;bun test packages/browser-platform/src/test > tests.log 2>&1 || st=$?;tail -25 tests.log
ty=0;bun ./node_modules/vue-tsc/bin/vue-tsc.js --noEmit > types.log 2>&1 || ty=$?;cat types.log
tt=0;bun ./node_modules/typescript/bin/tsc --noEmit -p web/tsconfig.tools.json > tools.log 2>&1 || tt=$?;cat tools.log
bs=0;(cd web && bun run build) > build.log 2>&1 || bs=$?;tail -5 build.log
sh=0;if test $bs -eq 0;then bun web/scripts/round-layout-shots.ts > shots.log 2>&1 || sh=$?;else sh=125;fi;tail -c 3000 shots.log || true
mkdir "$source_root/qualification-output";cp *.log "$source_root/qualification-output/";cp round-*.png round-layout-report.json "$source_root/qualification-output/" 2>/dev/null || true
if test -d web/dist; then tar czf "$source_root/qualification-output/dist.tgz" -C web dist; fi
printf '{"tests":%s,"types":%s,"tools":%s,"build":%s,"shots":%s}\n' $st $ty $tt $bs $sh > "$source_root/qualification-output/result.json"
