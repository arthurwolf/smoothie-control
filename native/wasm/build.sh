#!/usr/bin/env bash
# Builds the browser engine module: native/core plus the wire boundary (native/wasm/src) compiled to one
# ES module with the WebAssembly embedded (SINGLE_FILE), so Vite, Bun tests and the desktop shell load it
# without asset routing. Runs only inside an ni-build remote job snapshot on ni-vm (Emscripten 7.0.0 at
# /data/emsdk). Output: engine-output/engine.mjs and engine-output/engine.source-sha256.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
source "${1:-/data/emsdk}/emsdk_env.sh" >/dev/null
em++ --version | head -1
mkdir -p engine-output
# Same numeric rules as the firmware core: no fused multiply-add. No exceptions or RTTI, like check_native.sh.
# Optimized for size (-Oz with link-time optimization): the module is downloaded by every browser session.
flags=(-std=c++17 -Oz -flto -Wall -Wextra -Wno-missing-field-initializers -ffp-contract=off -fno-exceptions -fno-rtti
       -Icontracts/native/include -Inative/core/include -Inative/core/src -Inative/machine/include -Inative/machine/src)
link=(-sMODULARIZE=1 -sEXPORT_ES6=1 -sSINGLE_FILE=1 -sEXPORT_NAME=create_engine_module -sENVIRONMENT=web,node
      -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=2097152 -sFILESYSTEM=0 -sMALLOC=emmalloc
      -sEXPORTED_FUNCTIONS=_sc_alloc,_sc_free,_sc_invoke,_sc_reply_length -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPF64,UTF8ToString)
# Compile in parallel, boundary sources first so their errors surface before the long core compile; then link.
objects=engine-output/objects; mkdir -p "$objects"
# generated_registry.cpp (the embedded component library) is firmware-only; the browser registers its own copy.
printf '%s\n' native/wasm/src/*.cpp native/core/src/*.cpp native/machine/src/*.cpp native/machine/src/protocol/*.cpp | grep -v '^native/core/src/generated_registry.cpp$' |
  xargs -P "$(nproc)" -I{} sh -c 'em++ "$@" -c "{}" -o "'"$objects"'/$(echo {} | tr / _).o"' sh "${flags[@]}"
em++ "${flags[@]}" "${link[@]}" "$objects"/*.o -o engine-output/engine.mjs
# Same link without SINGLE_FILE, only to report the plain WebAssembly size (task 9 of the engine plan).
mkdir -p engine-output/size
em++ "${flags[@]}" "${link[@]/-sSINGLE_FILE=1/-sSINGLE_FILE=0}" --profiling-funcs "$objects"/*.o -o engine-output/size/engine.mjs
# The size link keeps function names for attribution; native/wasm/wasm_size.py reports sizes without the name section.
python3 native/wasm/wasm_size.py engine-output/size/engine.wasm engine-output/engine.mjs | tee engine-output/size.json
rm -f engine-output/size/engine.mjs
rm -rf "$objects"
bash native/wasm/source_hash.sh > engine-output/engine.source-sha256
ls -l engine-output
