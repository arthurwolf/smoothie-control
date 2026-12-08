#!/usr/bin/env bash
# Builds the screen compiler module for the browser and `bun run screens:compile` (plan Task 5.1): the sc_compiler
# sources plus the embedded binary registry, as screen_compiler.mjs + screen_compiler.wasm. Kept beside build.sh rather
# than inside it so the engine module's source hash does not change with this build.
#   build_screen_compiler.sh [emsdk root]   build (only inside an ni-build remote job; output screen-compiler-wasm-output/)
#   build_screen_compiler.sh --source-hash  print the SHA-256 over every build input
#   build_screen_compiler.sh --check        compare that hash with the committed packages/core/generated copy (no compile)
# All modes run from the repository root.
set -euo pipefail
source_hash() {
    { LC_ALL=C find contracts/native/include native/core/include native/core/src native/wasm/compiler -type f
      printf '%s\n' native/core/CMakeLists.txt native/wasm/build_screen_compiler.sh tools/screen-compiler/cli_support.hpp tools/screen-compiler/targets.txt
    } | LC_ALL=C sort | while read -r file; do printf '%s\n' "$file"; sha256sum < "$file"; done | sha256sum | cut -d' ' -f1
}
case "${1:-}" in
    --source-hash) source_hash; exit ;;
    --check)
        committed=packages/core/generated/screen_compiler.source-sha256
        current=$(source_hash)
        if [[ -f "$committed" && "$(cat "$committed")" == "$current" ]]; then echo "screen compiler module is current: $current"; exit 0; fi
        echo "screen compiler module is stale: rebuild with native/wasm/build_screen_compiler.sh through ni-build (sources $current)" >&2
        exit 1 ;;
esac
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
source "${1:-/data/emsdk}/emsdk_env.sh" >/dev/null
em++ --version | head -1
out=screen-compiler-wasm-output; objects="$out/objects"; mkdir -p "$objects"
list() { sed -n "s/^set($1 \(.*\))\$/\1/p" native/core/CMakeLists.txt | tr ' ' '\n' | sed 's|^|native/core/|'; }
mapfile -t sources < <(list SC_COMPILER_SOURCES; list SC_GENERATED_REGISTRY_SOURCES)
(( ${#sources[@]} > 10 )) || { echo "Could not read the compiler source lists" >&2; exit 1; }
sources+=(native/wasm/compiler/screen_compiler_api.cpp)
targets=$(grep -E '^[a-z]' tools/screen-compiler/targets.txt | cut -d' ' -f1 | paste -sd,)
# Same numeric rules as the firmware core (no fused multiply-add); -O2 because staging compiles thousands of screens.
flags=(-std=c++17 -O2 -flto -Wall -Wextra -Wno-missing-field-initializers -ffp-contract=off -fno-exceptions -fno-rtti
       -Icontracts/native/include -Inative/core/include -Inative/core/src -Itools/screen-compiler "-DSC_BOARD_TARGETS=\"$targets\"")
link=(-sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=create_screen_compiler_module -sENVIRONMENT=web,worker,node
      -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=4194304 -sFILESYSTEM=0 -sMALLOC=emmalloc -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPF64,UTF8ToString)
printf '%s\n' "${sources[@]}" |
  xargs -P "$(nproc)" -I{} sh -c 'em++ "$@" -c "{}" -o "'"$objects"'/$(echo {} | tr / _).o"' sh "${flags[@]}"
em++ "${flags[@]}" "${link[@]}" "$objects"/*.o -o "$out/screen_compiler.mjs"
rm -rf "$objects"
source_hash > "$out/screen_compiler.source-sha256"
ls -l "$out"
