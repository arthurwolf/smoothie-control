#!/usr/bin/env bash
# Provision the pinned SDK outside the dispatcher tree, then build both browser modules.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run through ni-build arm.}"

sdk_root=${1:?Supply a fresh /data/smoothie-control-* scratch directory}
if [[ ! "$sdk_root" =~ ^/data/smoothie-control-[a-zA-Z0-9_-]+$ ]]; then
    echo "Expected a task-owned scratch directory directly under /data" >&2
    exit 2
fi
findmnt --mountpoint /data >/dev/null
mkdir "$sdk_root"
touch "$sdk_root/.scratch-reaper"
sdk="$sdk_root/emsdk"
mkdir "$sdk"
curl --fail --silent --show-error --location \
    https://codeload.github.com/emscripten-core/emsdk/tar.gz/refs/tags/7.0.0 \
    --output "$sdk_root/emsdk-release.tar.gz"
tar -xzf "$sdk_root/emsdk-release.tar.gz" --strip-components=1 -C "$sdk"
"$sdk/emsdk" install 7.0.0
"$sdk/emsdk" activate 7.0.0
bash native/wasm/build.sh "$sdk"
bash native/wasm/build_screen_compiler.sh "$sdk"
