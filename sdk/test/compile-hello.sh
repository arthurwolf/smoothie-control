#!/bin/bash
# Whole-job remote route only (ni-build arm ... -- bash sdk/test/compile-hello.sh). Builds the minimal on-device guest.
set -euo pipefail
mkdir -p "$HOME/tools" out
if [[ ! -x "$HOME/tools/wasi-sdk-27.0-x86_64-linux/bin/clang" ]]; then
  curl --fail --location --retry 2 --silent --show-error https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-27/wasi-sdk-27.0-x86_64-linux.tar.gz -o "$HOME/tools/wasi.tar.gz"
  tar -xzf "$HOME/tools/wasi.tar.gz" -C "$HOME/tools"
fi
clang="$HOME/tools/wasi-sdk-27.0-x86_64-linux/bin/clang"
flags=(--target=wasm32-unknown-unknown -mcpu=mvp -Os -ffreestanding -fno-builtin -nostdlib -fvisibility=hidden -Isdk/c/include)
link=(-Wl,--no-entry -Wl,--export-memory -Wl,--max-memory=2097152 -Wl,-z,stack-size=32768)
"$clang" "${flags[@]}" "${link[@]}" sdk/c/src/*.c sdk/c/test/hello.c -o out/hello.wasm
sha256sum out/hello.wasm; ls -l out/hello.wasm
