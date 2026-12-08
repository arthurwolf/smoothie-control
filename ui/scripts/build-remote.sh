#!/usr/bin/env bash
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run the review build through ni-build.}"
source_root="$PWD"
work_root="$(dirname "$source_root")/review-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
bun install --ignore-scripts --frozen-lockfile
bun ./node_modules/vue-tsc/bin/vue-tsc.js --project ui/tsconfig.json --noEmit
bun ./node_modules/typescript/bin/tsc --project ui/tsconfig.server.json --noEmit
bun run --filter @smoothie-control/review build
mkdir "$source_root/review-output"
tar czf "$source_root/review-output/dist.tgz" -C ui dist
