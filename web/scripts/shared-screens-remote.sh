#!/usr/bin/env bash
# Whole-job qualification of the shared device library; never run locally.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run through ni-build arm.}"
source_root=$PWD
work_root="$(dirname "$source_root")/shared-screen-browser-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
bun install --ignore-scripts --frozen-lockfile > install.log 2>&1
types_status=0
bun ./node_modules/vue-tsc/bin/vue-tsc.js --noEmit > types.log 2>&1 || types_status=$?
tools_status=0
bun ./node_modules/typescript/bin/tsc --noEmit -p web/tsconfig.tools.json > tools.log 2>&1 || tools_status=$?
tests_status=0
bun test --timeout 30000 packages/core/src/test/092-package-reference-walk-unit.test.ts packages/browser-platform/src/test > tests.log 2>&1 || tests_status=$?
build_status=0
(cd web && bun run build) > build.log 2>&1 || build_status=$?
browser_status=125
if test "$build_status" -eq 0; then
 browser_status=0
 bun web/scripts/qualify-shared-screens.ts > browser.log 2>&1 || browser_status=$?
fi
mkdir "$source_root/shared-screen-output"
cp install.log types.log tools.log tests.log build.log "$source_root/shared-screen-output/"
if test -f browser.log; then cp browser.log "$source_root/shared-screen-output/"; fi
if test -d shared-screen-qualification; then cp -R shared-screen-qualification "$source_root/shared-screen-output/"; fi
printf '{"types_exit":%s,"tools_types_exit":%s,"tests_exit":%s,"build_exit":%s,"browser_exit":%s}\n' "$types_status" "$tools_status" "$tests_status" "$build_status" "$browser_status" > "$source_root/shared-screen-output/result.json"
# Keep failure artifacts: result.json, not transport exit, is the acceptance verdict.
