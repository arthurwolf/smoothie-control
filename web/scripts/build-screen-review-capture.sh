#!/usr/bin/env bash
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Build the review capture bundle through ni-build.}"
source_root=$PWD
work_root="$(dirname "$source_root")/screen-review-web-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
bun install --ignore-scripts --frozen-lockfile
if ! cmp -s packages/core/generated/engine.source-sha256 <(bash native/wasm/source_hash.sh); then
    sdk=${SMOOTHIE_EMSDK:-/data/emsdk}
    # A local build names a kept SDK folder; the compiler's presence shows an earlier install finished.
    if [[ ! -x "$sdk/upstream/emscripten/em++" ]]; then
        [[ -n "${SMOOTHIE_EMSDK:-}" ]] || sdk="$work_root/emsdk"
        mkdir -p "$sdk"
        curl --fail --silent --show-error --location \
            https://codeload.github.com/emscripten-core/emsdk/tar.gz/refs/tags/7.0.0 \
            --output "$work_root/emsdk-release.tar.gz"
        tar -xzf "$work_root/emsdk-release.tar.gz" --strip-components=1 -C "$sdk"
        "$sdk/emsdk" install 7.0.0
        "$sdk/emsdk" activate 7.0.0
    fi
    bash native/wasm/build.sh "$sdk"
    cp engine-output/engine.mjs engine-output/engine.source-sha256 packages/core/generated/
fi
bun test packages/core/src/test/086-controls-indicators.test.ts packages/core/src/test/200-screen-edit-preview.test.ts
mkdir "$source_root/screen-review-bundle"
cp packages/core/generated/engine.mjs packages/core/generated/engine.source-sha256 "$source_root/screen-review-bundle/"
cd web
bun -e '
import { build } from "vite";
const built = await build({
    configFile: false,
    build: {
        target: "esnext",
        emptyOutDir: false,
        outDir: process.argv[1],
        // The offline renderer imports capture.js from a blob URL without a base directory.
        rolldownOptions: { output: { codeSplitting: false } },
        lib: { entry: "scripts/screen-review-capture.ts", formats: ["es"], fileName: () => "capture.js" },
    },
});
const chunks = [built].flat().flatMap(result => result.output).filter(item => item.type === "chunk");
if (chunks.length !== 1 || chunks[0].fileName !== "capture.js" ||
    chunks[0].imports.length || chunks[0].dynamicImports.length) {
    throw new Error("Offline screen capture requires one self-contained JavaScript module");
}
' -- "$source_root/screen-review-bundle"
