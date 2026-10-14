#!/usr/bin/env bash
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
root=$(pwd)
build=$(mktemp -d "$root/.core-typecheck.XXXXXX")
trap 'rm -rf -- "$build" "$root/node_modules"' EXIT
# Keep dependency changes inside this private snapshot, outside the real workspace.
cat > "$build/package.json" <<'JSON'
{"private":true,"devDependencies":{"typescript":"6.0.3","@types/bun":"1.4.3"}}
JSON
(cd "$build" && /home/arthur/.bun/bin/bun install --ignore-scripts)
mkdir -p node_modules
cp -LR "$build/node_modules/." node_modules/
/home/arthur/.bun/bin/bun "$build/node_modules/typescript/bin/tsc" --version
/home/arthur/.bun/bin/bun "$build/node_modules/typescript/bin/tsc" --noEmit -p packages/core/tsconfig.json
