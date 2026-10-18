#!/usr/bin/env bash
# Invoked only inside an isolated ni-build whole-job source snapshot.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run this script through ni-build, never a local compiler.}"
if test "${1:-}" != --bounded; then
 allowed_cpus=$(python3 -c 'import os; print(",".join(map(str, sorted(os.sched_getaffinity(0))[:16])))')
 exec taskset -c "$allowed_cpus" bash "$0" --bounded
fi
source_root=$PWD
work_root="$(dirname "$source_root")/browser-qualification-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH"
export BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
bun --version
bun install --ignore-scripts --frozen-lockfile
test_status=0
bun test packages/browser-platform/src/test > browser-tests.log 2>&1 || test_status=$?
cat browser-tests.log
check_status=0
bun ./node_modules/vue-tsc/bin/vue-tsc.js --noEmit > browser-types.log 2>&1 || check_status=$?
cat browser-types.log
test_types_status=0
bun ./node_modules/typescript/bin/tsc --noEmit -p packages/browser-platform/tsconfig.test.json > browser-test-types.log 2>&1 || test_types_status=$?
cat browser-test-types.log
tools_types_status=0
bun ./node_modules/typescript/bin/tsc --noEmit -p web/tsconfig.tools.json > browser-tools-types.log 2>&1 || tools_types_status=$?
cat browser-tools-types.log
build_status=0
(cd web && bun run build && test -s dist/index.html) > browser-build.log 2>&1 || build_status=$?
cat browser-build.log
browser_status=0
if test "$build_status" -eq 0; then
 bun web/scripts/qualify-browser.ts > browser-runtime.log 2>&1 || browser_status=$?
else
 browser_status=125
 printf '%s\n' 'Browser verification skipped because production build failed.' > browser-runtime.log
fi
cat browser-runtime.log
demo_status=0
if test "$build_status" -eq 0; then bun web/scripts/qualify-demo.ts > demo-runtime.log 2>&1 || demo_status=$?; else demo_status=125; fi
cat demo-runtime.log
design_status=0
if test "$build_status" -eq 0; then bun web/scripts/qualify-design.ts > design-runtime.log 2>&1 || design_status=$?; else design_status=125; fi
cat design-runtime.log
mkdir "$source_root/qualification-output"
cp design-runtime.log demo-runtime.log browser-tests.log browser-types.log browser-test-types.log browser-tools-types.log browser-build.log browser-runtime.log bun.lock "$source_root/qualification-output/"
for artifact in browser-desktop.png browser-narrow.png browser-failure.png browser-failure.html demo-1440.png demo-390.png demo-failure.html demo-failure.png demo-home-1440.png demo-home-390.png; do if test -f "$artifact"; then cp "$artifact" "$source_root/qualification-output/"; fi; done
for artifact in design-*.png design-failure.html; do if test -f "$artifact"; then cp "$artifact" "$source_root/qualification-output/"; fi; done
if test -d web/dist; then cp -R web/dist "$source_root/qualification-output/dist"; fi
printf '{"design_exit":%s,"demo_exit":%s,"tests_exit":%s,"types_exit":%s,"build_exit":%s,"browser_exit":%s,"test_types_exit":%s,"tools_types_exit":%s}\n' "$design_status" "$demo_status" "$test_status" "$check_status" "$build_status" "$browser_status" "$test_types_status" "$tools_types_status" > "$source_root/qualification-output/result.json"
# Preserve diagnostic artifacts even if a qualification stage failed. The result
# file, rather than this wrapper's transport status, is the qualification verdict.
