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
check_status=0
bun ./node_modules/vue-tsc/bin/vue-tsc.js --noEmit >gesture-settings-output/types.log 2>&1 || check_status=$?
build_status=0
(cd web && bun run build) >gesture-settings-output/build.log 2>&1 || build_status=$?
runtime_status=125
if test "$build_status" -eq 0; then runtime_status=0; bun web/scripts/qualify-gesture-settings.ts >gesture-settings-output/runtime.log 2>&1 || runtime_status=$?; fi
for capture in gesture-help-round.png gesture-help-reduced-motion-round.png gesture-context-round.png gesture-favorites-round.png gesture-settings-desktop-panel.png gesture-settings-mobile-panel.png gesture-settings-desktop.png gesture-settings-mobile.png gesture-settings-failure.png gesture-settings-failure.html; do if test -f "$capture"; then cp "$capture" gesture-settings-output/; fi; done
printf '{"types_exit":%s,"build_exit":%s,"runtime_exit":%s}\n' "$check_status" "$build_status" "$runtime_status" >gesture-settings-output/result.json
cp -R gesture-settings-output "$source_root/gesture-settings-output"
cat gesture-settings-output/types.log gesture-settings-output/build.log
if test -f gesture-settings-output/runtime.log; then cat gesture-settings-output/runtime.log; fi
# Preserve failure captures through the artifact transport; the launcher checks result.json.
exit 0
