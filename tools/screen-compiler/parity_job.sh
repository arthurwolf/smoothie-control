#!/usr/bin/env bash
# Builds sc-compile and the Emscripten screen compiler in one ni-build job, writes the golden pack of
# packages/screen-compiler's test with sc-compile, and compares both compilers byte for byte over every demo and
# example screen for all board targets. From the repository root:
#   ni-build arm --root "$PWD" --include contracts --include native --include tools --include demos --include examples \
#     --include packages/screen-compiler --include packages/core/generated --out OUT -- bash tools/screen-compiler/parity_job.sh
# Optional argument: the Emscripten root, /data/emsdk when left out.
# Output: screen-compiler-wasm-output/ (module and source hash), screen-compiler-output/ (CLI, logs),
# parity-output/ (golden pack, both JSONL logs).
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
root=$PWD; out=$root/parity-output; mkdir -p "$out"
# The last test reads the new compiler module and golden pack at their committed paths. ni-build refuses a job that leaves
# its sources changed, so the originals come back on exit; the new files are in the output folders.
replaced=(packages/core/generated/screen_compiler.mjs packages/core/generated/screen_compiler.wasm
          packages/screen-compiler/src/test/golden/home.round-360.scpk)
originals=$(mktemp -d)
cp --parents -p "${replaced[@]}" "$originals/"
trap 'rm -rf "$root"/parity-tree.* "$out/golden-tree"; cp -rp "$originals/." "$root/"; rm -rf "$originals"' EXIT
# ni-build redirects HOME into the job folder, so ni-vm's user-installed Bun needs its absolute path.
bun=${BUN:-$(command -v bun || echo /home/arthur/.bun/bin/bun)}
[[ -x $bun ]] || { echo "Bun not found: $bun" >&2; exit 2; }
bash tools/screen-compiler/build.sh
bash native/wasm/build_screen_compiler.sh "${1:-/data/emsdk}"
cp screen-compiler-wasm-output/screen_compiler.{mjs,wasm} packages/core/generated/
cli=$root/screen-compiler-output/sc-compile

golden=$out/golden-tree; mkdir -p "$golden"
cp -r packages/screen-compiler/src/test/golden/src "$golden/src"
find "$golden/src" -type f -exec touch -d @1700000000 {} +
"$cli" --src "$golden" --out "$golden" --target round-360 --only 3d-printer/home.yaml --jsonl
cp "$golden/compiled/round-360/3d-printer/home.scpk" "$out/home.round-360.scpk"
cp "$out/home.round-360.scpk" packages/screen-compiler/src/test/golden/

tree=$(mktemp -d "$root/parity-tree.XXXXXX"); mkdir -p "$tree/src"
cp -r demos/3d-printer "$tree/src/demo"
for family in examples/interface-sets/*/; do
    if [[ -f "$family/interface.yaml" ]]; then cp -r "$family" "$tree/src/$(basename "$family")"; fi
done
cp -r examples/shared-screens "$tree/src/shared"
mkdir -p "$tree/src/zz-broken"; printf 'schema_version: "0.1"\nid: "broken"\nroot: [\n' > "$tree/src/zz-broken/broken.yaml"
status_native=0; status_wasm=0
/usr/bin/time -f 'sc-compile %es' "$cli" --src "$tree" --out "$tree/native" --all-board-targets --target adaptive --jsonl > "$out/native.jsonl" || status_native=$?
/usr/bin/time -f 'screens:compile %es' "$bun" tools/screens-compile.ts --src "$tree" --out "$tree/wasm" --all-board-targets --target adaptive --jsonl > "$out/wasm.jsonl" || status_wasm=$?
tail -1 "$out/native.jsonl"; tail -1 "$out/wasm.jsonl"
echo "exit native=$status_native wasm=$status_wasm"
[[ $status_native == "$status_wasm" ]]
cmp "$out/native.jsonl" "$out/wasm.jsonl"
diff -r "$tree/native" "$tree/wasm"
echo "parity passed: $(find "$tree/wasm" -name '*.scpk' | wc -l) identical packs"
PATH="$(dirname "$bun"):$PATH" "$bun" test packages/screen-compiler
rm -rf "$tree" "$golden"
