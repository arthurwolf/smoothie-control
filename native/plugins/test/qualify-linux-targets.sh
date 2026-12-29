#!/usr/bin/env bash
# Whole-job interpreter qualification: native Linux plus arm64 cross-build and user-mode emulation.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
work=${1:?pass a new marked task scratch directory under /data}
test "$(findmnt -n -o TARGET /data)" = /data
test -d "$work" && test -f "$work/.scratch-reaper"
test ! -e "$work/wamr" && test ! -e "$work/native-build" && test ! -e "$work/arm-build"
archive="$work/wamr-2.4.4.tar.gz"
curl -fsSL --retry 3 -m 300 https://codeload.github.com/bytecodealliance/wasm-micro-runtime/tar.gz/refs/tags/WAMR-2.4.4 -o "$archive"
printf '%s  %s\n' 03ad51037f06235577b765ee042a462326d8919300107af4546719c35525b298 "$archive" | sha256sum -c -
mkdir "$work/wamr"
tar -xzf "$archive" --strip-components=1 -C "$work/wamr"
clang=${SC_TEST_WASM_CLANG:-/data/emsdk/upstream/bin/clang}
test -x "$clang"
"$clang" --target=wasm32-unknown-unknown -Os -ffreestanding -fno-builtin -nostdlib -fvisibility=hidden \
  -Isdk/c/include -Wl,--no-entry -Wl,--export-memory -Wl,--max-memory=2097152 -Wl,-z,stack-size=32768 \
  sdk/c/src/*.c sdk/c/test/guest.c -o "$work/guest.wasm"
cmake -S native/plugins/test -B "$work/native-build" -DCMAKE_BUILD_TYPE=Debug -DWAMR_ROOT="$work/wamr"
cmake --build "$work/native-build" --parallel 4
"$work/native-build/sc_plugin_codec" "$work/guest.wasm"
"$work/native-build/sc_plugin_wamr" "$work/guest.wasm"
tc=${SC_AARCH64_TOOLCHAIN:-/data/smoothie-control-pi-cache/arm-gnu-toolchain-11.3.rel1-x86_64-aarch64-none-linux-gnu}
test -x "$tc/bin/aarch64-none-linux-gnu-g++"
cmake -S native/plugins/test -B "$work/arm-build" -DCMAKE_BUILD_TYPE=Debug -DWAMR_ROOT="$work/wamr" \
  -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
  -DCMAKE_C_COMPILER="$tc/bin/aarch64-none-linux-gnu-gcc" \
  -DCMAKE_CXX_COMPILER="$tc/bin/aarch64-none-linux-gnu-g++" \
  -DCMAKE_ASM_COMPILER="$tc/bin/aarch64-none-linux-gnu-gcc"
cmake --build "$work/arm-build" --parallel 4
file "$work/arm-build/sc_plugin_wamr" | grep -q 'ARM aarch64'
qemu-aarch64 -L "$tc/aarch64-none-linux-gnu/libc" "$work/arm-build/sc_plugin_codec" "$work/guest.wasm"
qemu-aarch64 -L "$tc/aarch64-none-linux-gnu/libc" "$work/arm-build/sc_plugin_wamr" "$work/guest.wasm"
printf '{"type":"summary","suite":"Linux plugin interpreter native and arm64 user-mode emulation","result":"passed"}\n'
