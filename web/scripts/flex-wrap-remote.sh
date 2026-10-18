#!/usr/bin/env bash
# Remote-only isolated build and headless render qualification; no application service changes.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Invoke through ni-build arm.}"
source_root=$PWD
work_root="$(dirname "$source_root")/flex-wrap-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
mkdir qualification-output
trap 'status=$?; printf "{\"exit_code\":%s}\n" "$status" > qualification-output/result.json; cp -R qualification-output "$source_root/"; /usr/bin/tail -n 40 qualification-output/*.log; exit 0' EXIT
bun install --ignore-scripts --frozen-lockfile > qualification-output/install.log 2>&1
(cd web && bun run vite build scripts/flex-wrap --outDir "$work_root/flex-wrap-dist") > qualification-output/build.log 2>&1
bun ./node_modules/typescript/bin/tsc --noEmit -p web/tsconfig.tools.json > qualification-output/types.log 2>&1
status=0
bun web/scripts/flex-wrap-shots.ts > qualification-output/shots.log 2>&1 || status=$?
printf '{"exit_code":%s}\n' "$status" > qualification-output/result.json
cp -R qualification-output "$source_root/"
cat qualification-output/shots.log
exit "$status"
