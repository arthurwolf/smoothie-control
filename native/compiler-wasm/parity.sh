#!/usr/bin/env bash
# Checks a built screen compiler module (plan Tasks 6.1-6.3) inside an ni-build remote job, from the repository root:
# host parity with sc-compile under the firmware's WAMR interpreter configuration (host_run), the system_tool cases and
# the firmware CompileService with WasmCompilerBackend. Usage: parity.sh [--cases-only] MODULE (normally run by build.sh
# all); --cases-only skips the corpus parity (about an hour under the interpreter).
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
deps=/data/smoothie-control-compiled-screens-p6-deps
out=compiler-wasm-output; mkdir -p "$out"
cases_only=0; if [[ "${1:-}" == --cases-only ]]; then cases_only=1; shift; fi
module="$(realpath "$1")"
# Host parity: sc-compile (native) and host_run (the same CLI through the module under WAMR) over every demo.
cmake=$deps/cmake-3.31.8-linux-x86_64/bin/cmake
"$cmake" -S native/compiler-wasm -B "$out/host" -DCMAKE_BUILD_TYPE=Release -DWAMR_ROOT="$deps/wasm-micro-runtime-WAMR-2.4.4" \
  > "$out/host-build.log" 2>&1 && "$cmake" --build "$out/host" --parallel 32 >> "$out/host-build.log" 2>&1 \
  || { tail -80 "$out/host-build.log" >&2; exit 1; }
status=0
if (( ! cases_only )); then
# The corpus of tools/screen-compiler/parity_job.sh: the demo, every interface set, the shared screens and one broken
# screen, each in its own interface folder below src/.
tree="$out/parity"; mkdir -p "$tree/src"
cp -r demos/3d-printer "$tree/src/demo"
for family in examples/interface-sets/*/; do
    if [[ -f "$family/interface.yaml" ]]; then cp -r "$family" "$tree/src/$(basename "$family")"; fi
done
cp -r examples/shared-screens "$tree/src/shared"
mkdir -p "$tree/src/zz-broken"; printf 'schema_version: "0.1"\nid: "broken"\nroot: [\n' > "$tree/src/zz-broken/broken.yaml"
find "$tree/src" -type f -exec touch -d @1700000000 {} +
native_exit=0; wasm_exit=0
"$out/host/sc-compile" --src "$tree" --out "$tree/native" --all-board-targets --jsonl > "$out/native.jsonl" || native_exit=$?
SC_COMPILER_WASM="$module" SC_HOST_RUN_STATS="$out/stats.jsonl" \
  "$out/host/host_run" --src "$tree" --out "$tree/wasm" --all-board-targets --jsonl > "$out/wasm.jsonl" 2> "$out/host-run.stderr" || wasm_exit=$?
packs=$(find "$tree/wasm/compiled" -name '*.scpk' 2>/dev/null | wc -l)
if (( packs > 0 )) && [[ $native_exit == "$wasm_exit" ]] && diff -r "$tree/native/compiled" "$tree/wasm/compiled" > "$out/parity-diff.txt" \
   && diff "$out/native.jsonl" "$out/wasm.jsonl" >> "$out/parity-diff.txt"; then
    printf '{"type":"result","packs":%d,"identical":true,"exit":%d}\n' "$packs" "$wasm_exit"
else
    status=1; printf '{"type":"error","packs":%d,"identical":false,"native_exit":%d,"wasm_exit":%d,"diff":"%s"}\n' "$packs" "$native_exit" "$wasm_exit" "$(head -c 600 "$out/parity-diff.txt" 2>/dev/null | tr '\n"' ' _')"
fi | tee "$out/parity.jsonl"
grep -q '"identical":false' "$out/parity.jsonl" && status=1
grep -q "differs from the native compiler" "$out/host-run.stderr" && { status=1; echo "{\"type\":\"error\",\"message\":\"host_run saw per-job differences\"}"; }
tail -1 "$out/native.jsonl"; head -c 400 "$out/host-run.stderr"
python3 - "$out/stats.jsonl" <<'PY' || true
import json, sys
rows = [json.loads(l) for l in open(sys.argv[1]) if l.strip()]
top = sorted(rows, key=lambda r: -r.get("ms", 0))[:5]
print(json.dumps({"type": "stats", "jobs": len(rows), "wasm_ms": sum(r.get("ms", 0) for r in rows), "native_ms": sum(r.get("native_ms", 0) for r in rows),
                  "max_pages": max((r.get("pages", 0) for r in rows), default=0), "slowest": top}))
PY
fi
"$out/host/sc_compiler_module_cases" "$module" "$PWD" | tee "$out/module-cases.log" || status=1
SC_TEST_COMPILER_WASM="$module" "$out/host/compile_service_wasm" > "$out/compile-service-wasm.log" 2>&1 || status=1
tail -15 "$out/compile-service-wasm.log"
exit $status
