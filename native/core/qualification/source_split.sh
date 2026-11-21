#!/bin/bash
# Symbol inventory of native/core/src for the compiler/runtime source split (plan Task 3.3 Step 1).
# Compiles every core source separately (no linking) and records, per object, the global symbols it defines and the
# symbols it leaves undefined, so a candidate split can be checked offline: a library is closed when every undefined
# symbol of its objects is defined by one of its objects or by the C/C++ runtime.
# Run from the repository root on ni-vm through ni-build, for example:
#   ni-build arm --root "$PWD" --include contracts --include native --out OUT -- bash native/core/qualification/source_split.sh
# Output: split-output/<source>.defined and <source>.undefined (mangled names, one per line), split-output/build.log.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
out=split-output
mkdir -p "$out"
work=$(mktemp -d /tmp/sc-split.XXXXXX)
trap 'rm -rf -- "$work"' EXIT
flags=(-std=c++17 -O1 -ffp-contract=off -Icontracts/native/include -Inative/core/include -Inative/core/src)
g++ --version | head -1 > "$out/build.log"
for source in native/core/src/*.cpp; do
 name=$(basename "$source" .cpp)
 g++ "${flags[@]}" -c "$source" -o "$work/$name.o" 2>>"$out/build.log"
 nm -g --defined-only "$work/$name.o" | awk '{print $NF}' | sort -u > "$out/$name.defined"
 nm -u "$work/$name.o" | awk '{print $NF}' | sort -u > "$out/$name.undefined"
done
echo "inventoried $(ls native/core/src/*.cpp | wc -l) sources" >> "$out/build.log"
