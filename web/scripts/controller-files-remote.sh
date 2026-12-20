#!/usr/bin/env bash
# Verify file selection in the browser engine and directory framing in the machine service.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run through ni-build arm}"
work="$(dirname "$PWD")/controller-file-tests"
mkdir "$work"
cp -R . "$work/"
cd "$work"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work/.bun-cache"
bun install --ignore-scripts --frozen-lockfile
bun test packages/machine/src/test/010-protocol-unit.test.ts packages/core/src/test/210-operator-start-integration.test.ts
