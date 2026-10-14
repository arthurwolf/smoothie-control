#!/bin/bash
# Whole-job qualification. Task dependencies live under the remote job's isolated HOME.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
export OMP_NUM_THREADS=16 CMAKE_BUILD_PARALLEL_LEVEL=16
mkdir -p "$HOME/tools" .qualification/native
curl --fail --location --retry 2 --silent --show-error https://github.com/bytecodealliance/wasm-micro-runtime/archive/refs/tags/WAMR-2.4.4.tar.gz -o "$HOME/tools/wamr.tar.gz"
curl --fail --location --retry 2 --silent --show-error https://github.com/Kitware/CMake/releases/download/v3.31.8/cmake-3.31.8-linux-x86_64.tar.gz -o "$HOME/tools/cmake.tar.gz"
curl --fail --location --retry 2 --silent --show-error https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-27/wasi-sdk-27.0-x86_64-linux.tar.gz -o "$HOME/tools/wasi.tar.gz"
sha256sum "$HOME/tools/"*.tar.gz
for archive in "$HOME/tools/"*.tar.gz; do tar -xzf "$archive" -C "$HOME/tools"; done
cmake="$HOME/tools/cmake-3.31.8-linux-x86_64/bin/cmake"
clang="$HOME/tools/wasi-sdk-27.0-x86_64-linux/bin/clang"
g++ --version | head -1
"$cmake" --version | head -1
"$clang" --version | head -1
"$clang" --target=wasm32-unknown-unknown -Os -ffreestanding -fno-builtin -nostdlib -fvisibility=hidden -Isdk/c/include -Wl,--no-entry -Wl,--export-memory -Wl,--max-memory=2097152 -Wl,-z,stack-size=32768 sdk/c/src/*.c sdk/c/test/guest.c -o .qualification/native/c.wasm
"$cmake" -S native/plugins/test -B "$HOME/native-build" -DCMAKE_BUILD_TYPE=Debug -DWAMR_ROOT="$HOME/tools/wasm-micro-runtime-WAMR-2.4.4"
"$cmake" --build "$HOME/native-build" --parallel 16
"$HOME/native-build/sc_plugin_codec" .qualification/native/c.wasm
"$HOME/native-build/sc_plugin_wamr" .qualification/native/c.wasm
cp "$HOME/native-build/sc_plugin_codec" "$HOME/native-build/sc_plugin_wamr" .qualification/native/
gcc -std=c11 -Wno-attributes -Isdk/c/include sdk/c/src/json.c sdk/c/test/codec.c -o .qualification/native/c-codec
.qualification/native/c-codec
printf '{"type":"summary","suite":"linked native interpreter and guest codecs","result":"passed"}\n'
