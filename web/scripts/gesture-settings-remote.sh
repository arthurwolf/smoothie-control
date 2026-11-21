#!/usr/bin/env bash
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run through ni-build}"
source_root=$PWD
work_root="$(dirname "$source_root")/gesture-settings-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH"
bun install --ignore-scripts --frozen-lockfile
mkdir gesture-settings-output
layout_test_status=0
bun test packages/core/src/test/200-gesture-help-unit.test.ts >gesture-settings-output/layout-tests.log 2>&1 || layout_test_status=$?
screen_edit_test_status=0
bun test packages/browser-platform/src/test/192-screen-edit-integration.test.ts >gesture-settings-output/screen-edit-tests.log 2>&1 || screen_edit_test_status=$?
context_test_status=0
bun test packages/core/src/test/199-gesture-context-unit.test.ts >gesture-settings-output/context-tests.log 2>&1 || context_test_status=$?
check_status=0
bun ./node_modules/vue-tsc/bin/vue-tsc.js --noEmit >gesture-settings-output/types.log 2>&1 || check_status=$?
build_status=0
(cd web && bun run build) >gesture-settings-output/build.log 2>&1 || build_status=$?
runtime_status=125
if test "$build_status" -eq 0; then runtime_status=0; bun web/scripts/qualify-gesture-settings.ts >gesture-settings-output/runtime.log 2>&1 || runtime_status=$?; fi
input_tests_status=125
if test "$build_status" -eq 0; then input_tests_status=0; bun test packages/browser-platform/src/test/100-surface-input-unit.test.ts >gesture-settings-output/input-tests.log 2>&1 || input_tests_status=$?; fi
source_tests_status=125
if test "$build_status" -eq 0; then source_tests_status=0; bun test packages/browser-platform/src/test/194-file-list-source.test.ts >gesture-settings-output/source-tests.log 2>&1 || source_tests_status=$?; fi
for capture in gesture-help-round.png gesture-help-round-light.png gesture-help-round-dark.png gesture-help-compact-light.png gesture-help-compact-dark.png gesture-help-reduced-motion-round.png gesture-context-round.png gesture-favorites-round.png gesture-settings-desktop-panel.png gesture-settings-mobile-panel.png gesture-settings-mobile-destination.png gesture-settings-desktop.png gesture-settings-mobile.png gesture-settings-failure.png gesture-settings-failure.html; do if test -f "$capture"; then cp "$capture" gesture-settings-output/; fi; done
for capture in gesture-reorder-*.png gesture-screen-context-*.png; do if test -f "$capture"; then cp "$capture" gesture-settings-output/; fi; done
printf '{"layout_tests_exit":%s,"screen_edit_tests_exit":%s,"context_tests_exit":%s,"types_exit":%s,"build_exit":%s,"runtime_exit":%s,"input_tests_exit":%s,"source_tests_exit":%s}\n' "$layout_test_status" "$screen_edit_test_status" "$context_test_status" "$check_status" "$build_status" "$runtime_status" "$input_tests_status" "$source_tests_status" >gesture-settings-output/result.json
cp -R gesture-settings-output "$source_root/gesture-settings-output"
cat gesture-settings-output/layout-tests.log gesture-settings-output/screen-edit-tests.log gesture-settings-output/context-tests.log gesture-settings-output/types.log gesture-settings-output/build.log gesture-settings-output/source-tests.log
if test -f gesture-settings-output/runtime.log; then cat gesture-settings-output/runtime.log; fi
# Keep monitor outcome aligned with every recorded qualification stage.
if test "$layout_test_status" -ne 0 || test "$screen_edit_test_status" -ne 0 || test "$context_test_status" -ne 0 || test "$check_status" -ne 0 || test "$build_status" -ne 0 || test "$runtime_status" -ne 0 || test "$input_tests_status" -ne 0 || test "$source_tests_status" -ne 0; then
    exit 1
fi
