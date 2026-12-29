#!/usr/bin/env bash
# Build and test one immutable revision. The dispatcher checks the input files
# after the job, so install the modules only in a private test copy.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run through ni-build arm}"
sdk=${1:?Supply the Emscripten SDK directory}
source_root=$PWD
work="$(dirname "$source_root")/integrated-work"
mkdir "$work"
cp -R "$source_root/." "$work/"
if [[ -f "$sdk/emsdk_env.sh" ]]; then
    bash native/wasm/build.sh "$sdk"
    bash native/wasm/build_screen_compiler.sh "$sdk"
else
    bash native/wasm/build_with_isolated_sdk.sh "$sdk"
fi
cp engine-output/engine.{mjs,source-sha256} screen-compiler-wasm-output/screen_compiler.{mjs,source-sha256,wasm} "$work/packages/core/generated/"
cd "$work"
bash native/wasm/build_screen_compiler.sh --check
test "$(cat packages/core/generated/engine.source-sha256)" = "$(bash native/wasm/source_hash.sh)"
if [[ " $* " == *" --refresh-fixtures "* ]]; then
    mkdir -p node_modules/@smoothie-control
    ln -s ../../packages/contracts node_modules/@smoothie-control/contracts
    /home/arthur/.bun/bin/bun native/core/qualification/generate_component_fixtures.ts
    /home/arthur/.bun/bin/bun native/core/qualification/generate_component_fixtures.ts --check
    unlink node_modules/@smoothie-control/contracts
    mkdir "$source_root/fixture-output"
    tar czf "$source_root/fixture-output/components.tgz" -C contracts/fixtures components
fi
status=0
bash native/core/qualification/run.sh || status=$?
if [[ ${2:-} == --with-web ]]; then
    export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work/.bun-cache"
    bun install --ignore-scripts --frozen-lockfile
    bun run check:browser || status=$?
    bun run test:browser || status=$?
    (cd web && SMOOTHIE_WEB_BASE=./ bun run build)
    mkdir "$source_root/build-output"
    tar czf "$source_root/build-output/dist.tgz" -C web dist
fi
if [[ " $* " == *" --with-desktop "* ]]; then
    # The Electron development host consumes this same renderer directory.
    test -s web/dist/index.html
    (cd desktop && bun install --ignore-scripts --frozen-lockfile && bun run check &&
        bun run bundle && test -s dist/main.cjs && test -s dist/preload.cjs)
    tar czf "$source_root/build-output/desktop.tgz" -C desktop dist build/icon.png package.json
fi
exit "$status"
