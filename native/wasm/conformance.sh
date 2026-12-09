#!/usr/bin/env bash
# Compiles the native core conformance harness to WebAssembly and runs it under the emsdk Node runtime.
# Runs only inside an ni-build remote job snapshot (ni-vm); proves the Wasm build of native/core passes
# the same fixtures as the GCC build.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
EMSDK_ROOT=/data/emsdk
source "$EMSDK_ROOT/emsdk_env.sh" >/dev/null 2>&1
em++ --version | head -1
root=$(pwd)
mkdir -p wasm-output
# The repository package.json declares "type": "module"; the Emscripten harness output is CommonJS.
printf '{"type":"commonjs"}\n' > wasm-output/package.json
flags=(-std=c++17 -O2 -Wall -Wextra -ffp-contract=off -fexceptions -Icontracts/native/include -Inative/core/include -Inative/core/src)
link=(-sNODERAWFS=1 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=8388608 -sEXIT_RUNTIME=1 -fexceptions)
cases=(conformance runtime_cases limits_cases component_cases trace change_trigger_cases adaptive_variant_cases prefetch_cases scene_cache_cases gesture_cases screen_customization_cases package_metadata_cases frame_cases registry_binary_cases screen_pack_cases screen_compiler_cases)
sources=(native/core/src/*.cpp)
for c in "${cases[@]}"; do sources+=("native/core/qualification/$c.cpp"); done
em++ "${flags[@]}" "${link[@]}" "${sources[@]}" -o wasm-output/sc_core_conformance.js
ls -l wasm-output
node wasm-output/sc_core_conformance.js "$root"
echo 'Wasm native-core conformance passed'
