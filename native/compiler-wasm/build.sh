#!/usr/bin/env bash
# Builds the device screen compiler module data/system/screen-compiler-v1.wasm (plan Task 6.1): the sc_compiler sources,
# the embedded binary registry and entry.cpp as a WASI reactor, then audits its imports and (mode `all`) checks it
# against sc-compile under the firmware's WAMR interpreter configuration (host_run, CMakeLists.txt here).
#   build.sh [module|all]   build (only inside an ni-build remote job; output compiler-wasm-output/); `all` then runs
#                           parity.sh (kept outside the source hash: it only checks the module)
#   build.sh --source-hash  print the SHA-256 over every module input
#   build.sh --check        compare that hash with native/compiler-wasm/screen-compiler.source-sha256 (no compile)
# Pinned toolchain (ni-vm:/data/smoothie-control-compiled-screens-p6-deps, installed 2026-11-26):
#   wasi-sdk 27.0 (wasi-sdk-27.0-x86_64-linux.tar.gz, sha256 b7d4d944c88503e4f21d84af07ac293e3440b1b6210bfd7fe78e0afd92c23bc2)
#   SC_COMPILER_WASM_DEPS may point to a task-owned directory containing the pinned SDK.
#   CMake 3.31.8 (sha256 630615d8e98ac33eba7fbe472626dff5c899c85af3c024585ae109166a6909d0), WAMR 2.4.4 (the firmware's).
# All modes run from the repository root. The module is committed with its source hash, so firmware builds hash the
# file (compiler_digest.hpp) without needing wasi-sdk; rebuild it whenever --check reports it stale.
set -euo pipefail
source_hash() {
    { LC_ALL=C find contracts/native/include native/core/include native/core/src native/compiler-wasm/include -type f
      printf '%s\n' native/core/CMakeLists.txt native/compiler-wasm/build.sh native/compiler-wasm/entry.cpp native/compiler-wasm/wasi_threads_shim.hpp
    } | LC_ALL=C sort | while read -r file; do printf '%s\n' "$file"; sha256sum < "$file"; done | sha256sum | cut -d' ' -f1
}
committed=native/compiler-wasm/screen-compiler.source-sha256
case "${1:-}" in
    --source-hash) source_hash; exit ;;
    --check)
        current=$(source_hash)
        if [[ -f "$committed" && "$(cat "$committed")" == "$current" && -f data/system/screen-compiler-v1.wasm ]]; then
            echo "screen compiler module is current: $current"; exit 0
        fi
        echo "screen compiler module is stale: rebuild with native/compiler-wasm/build.sh through ni-build (sources $current)" >&2
        exit 1 ;;
esac
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
mode=${1:-all}
deps=${SC_COMPILER_WASM_DEPS:-/data/smoothie-control-compiled-screens-p6-deps}
wasi=$deps/wasi-sdk-27.0-x86_64-linux
out=compiler-wasm-output; objects="$out/objects"; mkdir -p "$objects"
"$wasi/bin/clang++" --version | head -1 | tee "$out/build.log"
list() { sed -n "s/^set($1 \(.*\))\$/\1/p" native/core/CMakeLists.txt | tr ' ' '\n' | sed 's|^|native/core/|'; }
mapfile -t sources < <(list SC_COMPILER_SOURCES; list SC_GENERATED_REGISTRY_SOURCES)
(( ${#sources[@]} > 10 )) || { echo "Could not read the compiler source lists" >&2; exit 1; }
sources+=(native/compiler-wasm/entry.cpp)
# Same numeric rules as the firmware core (no fused multiply-add). MVP plus the features WAMR's classic interpreter
# runs in the firmware configuration (no reference types, multi-value, SIMD, threads or exceptions).
flags=(--target=wasm32-wasip1 -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wno-missing-field-initializers -ffp-contract=off
       -fno-exceptions -fno-rtti -mcpu=mvp -mbulk-memory -msign-ext -mnontrapping-fptoint -mmutable-globals
       "-ffile-prefix-map=$PWD=." -include native/compiler-wasm/wasi_threads_shim.hpp
       -Icontracts/native/include -Inative/core/include -Inative/core/src -Inative/compiler-wasm/include)
link=(-mexec-model=reactor -Wl,-z,stack-size=262144 -Wl,--max-memory=8388608 -Wl,--strip-all -Wl,--compress-relocations)
printf '%s\n' "${sources[@]}" |
  xargs -P "$(nproc)" -I{} sh -c '"$0" "$@" -c "{}" -o "'"$objects"'/$(echo {} | tr / _).o"' "$wasi/bin/clang++" "${flags[@]}" \
  >> "$out/build.log" 2>&1 || { tail -80 "$out/build.log" >&2; exit 1; }
"$wasi/bin/clang++" "${flags[@]}" "${link[@]}" "$objects"/*.o -o "$out/screen-compiler-v1.wasm" >> "$out/build.log" 2>&1 \
  || { tail -60 "$out/build.log" >&2; exit 1; }
rm -rf "$objects"
source_hash > "$out/screen-compiler.source-sha256"
sha256sum "$out/screen-compiler-v1.wasm" | tee -a "$out/build.log"
python3 -B native/compiler-wasm/imports.py "$out/screen-compiler-v1.wasm" --expect native/compiler-wasm/IMPORTS.md | tee "$out/imports.jsonl" || true
size=$(stat -c %s "$out/screen-compiler-v1.wasm")
(( size <= 2097152 )) || { echo "module is $size bytes, over the 2 MiB system_tool limit" >&2; exit 1; }
[[ "$mode" == module ]] && exit 0

exec bash native/compiler-wasm/parity.sh "$out/screen-compiler-v1.wasm"
