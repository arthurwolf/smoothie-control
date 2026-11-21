#!/usr/bin/env bash
# Builds sc-compile (plan Task 3.4) and runs its CLI test against the built binary. Runs only inside an ni-build remote
# job snapshot on ni-vm, from the repository root (needs contracts, native, tools, demos), for example:
#   ni-build arm --root "$PWD" --include contracts --include native --include tools --include demos --out OUT \
#     -- bash tools/screen-compiler/build.sh
# ni-vm has no CMake, so the source lists are read from native/core/CMakeLists.txt (SC_COMPILER_SOURCES and
# SC_GENERATED_REGISTRY_SOURCES), which keeps this build linking exactly the compiler half of the core.
# Output: screen-compiler-output/sc-compile, build.log, test.log. SC_SANITIZE=ON adds ASan/UBSan.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
out=screen-compiler-output
mkdir -p "$out"
list() { sed -n "s/^set($1 \(.*\))\$/\1/p" native/core/CMakeLists.txt | tr ' ' '\n' | sed 's|^|native/core/|'; }
mapfile -t sources < <(list SC_COMPILER_SOURCES; list SC_GENERATED_REGISTRY_SOURCES)
(( ${#sources[@]} > 10 )) || { echo "Could not read the compiler source lists" >&2; exit 1; }
targets=$(grep -E '^[a-z]' tools/screen-compiler/targets.txt | cut -d' ' -f1 | paste -sd,)
flags=(-std=c++17 -O2 -g -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -Icontracts/native/include -Inative/core/include -Inative/core/src)
[[ "${SC_SANITIZE:-OFF}" == ON ]] && flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
g++ --version | head -1 | tee "$out/build.log"
printf 'compiler sources (%d): %s\n' "${#sources[@]}" "${sources[*]}" | tee -a "$out/build.log"
g++ "${flags[@]}" "-DSC_BOARD_TARGETS=\"$targets\"" tools/screen-compiler/main.cpp "${sources[@]}" -o "$out/sc-compile" >> "$out/build.log" 2>&1 \
  || { tail -60 "$out/build.log" >&2; exit 1; }
ls -l "$out/sc-compile"
SC_COMPILE_BIN="$PWD/$out/sc-compile" python3 -B tools/screen-compiler/test_cli.py -v 2>&1 | tee "$out/test.log"
exit "${PIPESTATUS[0]}"
