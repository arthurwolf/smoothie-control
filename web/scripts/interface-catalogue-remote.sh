#!/usr/bin/env bash
# Isolated whole-job web/type qualification; never compile on the desktop host.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run through ni-build arm}"
source_root=$PWD
work_root="$(dirname "$source_root")/interface-catalogue-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
mkdir "$source_root/interface-catalogue-output"
bun install --ignore-scripts --frozen-lockfile > "$source_root/interface-catalogue-output/install.log" 2>&1
status=0
bun ./node_modules/vue-tsc/bin/vue-tsc.js --noEmit --skipLibCheck -p web/tsconfig.json > "$source_root/interface-catalogue-output/types.log" 2>&1 || status=$?
bun test --timeout 120000 packages/browser-platform/src/test/040-input-render-unit.test.ts packages/browser-platform/src/test/100-surface-input-unit.test.ts packages/core/src/test/186-interface-metadata-unit.test.ts packages/browser-platform/src/test/182-interface-selection-integration.test.ts packages/browser-platform/src/test/184-shared-family-references.test.ts packages/browser-platform/src/test/186-sd-interface-catalogue-unit.test.ts > "$source_root/interface-catalogue-output/tests.log" 2>&1 || status=$?
(cd web && bun run build) > "$source_root/interface-catalogue-output/build.log" 2>&1 || status=$?
if [[ $status -eq 0 ]]; then tar -czf "$source_root/interface-catalogue-output/preview.tgz" -C web/dist .; fi
printf '{"exit":%s}\n' "$status" > "$source_root/interface-catalogue-output/result.json"
for log in types tests build; do if [[ $status -ne 0 ]]; then cat "$source_root/interface-catalogue-output/$log.log"; fi; done
exit "$status"
