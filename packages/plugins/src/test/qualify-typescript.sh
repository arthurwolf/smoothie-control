#!/bin/bash
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
mkdir -p "$HOME/tools" "$HOME/workspace" .qualification/browser
curl --fail --location --retry 2 --silent --show-error https://github.com/oven-sh/bun/releases/download/bun-v1.4.0/bun-linux-x64.zip -o "$HOME/tools/bun.zip"
python3 - "$HOME/tools" <<'PY'
import pathlib,sys,zipfile
p=pathlib.Path(sys.argv[1]);zipfile.ZipFile(p/'bun.zip').extractall(p)
(p/'bun-linux-x64/bun').chmod(0o755)
PY
export PATH="$HOME/tools/bun-linux-x64:$PATH"
cp -a packages sdk tsconfig.json "$HOME/workspace/"
cat > "$HOME/workspace/package.json" <<'JSON'
{"private":true,"type":"module","workspaces":["packages/*"],"devDependencies":{"typescript":"6.0.3","@types/bun":"1.4.3"}}
JSON
(cd "$HOME/workspace" && bun install --ignore-scripts && bun ./node_modules/typescript/bin/tsc --noEmit -p packages/plugins/tsconfig.json)
(cd "$HOME/workspace" && bun ./node_modules/typescript/bin/tsc --noEmit -p packages/plugins/tsconfig.worker.json)
(cd "$HOME/workspace" && bun ./node_modules/typescript/bin/tsc --noEmit -p sdk/tsconfig.json)
(cd "$HOME/workspace" && bun build packages/plugins/src/browser/worker_entry.ts --target=browser --outfile "$OLDPWD/.qualification/browser/worker.js" && bun build packages/plugins/src/test/browser-harness.ts --target=browser --outfile "$OLDPWD/.qualification/browser/main.js")
printf '{"type":"summary","typescript":"passed","browser_bundles":"created"}\n'
