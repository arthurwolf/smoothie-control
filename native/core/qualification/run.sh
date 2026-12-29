#!/usr/bin/env bash
# All commands execute inside the ni-build private remote source snapshot.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
root=$(pwd)
if [[ ! -f contracts/fixtures/runtime-v0.1.jsonl || ! -f native/core/CMakeLists.txt ]]; then
  echo 'Qualification must run from its isolated source root' >&2
  exit 2
fi
mkdir qualification-output
build=$(mktemp -d "$root/.core-qualification-build.XXXXXX")
trap 'rm -rf -- "$build" "$root/node_modules"' EXIT
status=0
g++ --version
flags=(-std=c++17 -g -O1 -Wall -Wextra -Wpedantic -ffp-contract=off -Icontracts/native/include -Inative/core/include -Inative/core/src)
if [[ "${SC_SANITIZE:-OFF}" == ON ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
# The VM admits GCC directly; CMake is an optional embedding tool, not a test prerequisite.
# Verify alarm geometry and the shared stripe drawing on both display shapes.
g++ "${flags[@]}" native/core/qualification/alarm_overlay_cases.cpp -o "$build/sc_alarm_overlay_cases"
"$build/sc_alarm_overlay_cases"
# Share identical objects across the conformance, latency and toast executables.
# Keep the allocation-failure fixture separate because it uses section garbage collection.
mkdir "$build/core"
printf '%s\0' native/core/src/*.cpp | xargs -0 -P 4 -I{} bash -c '
  output=$1; source=$2; shift 2
  g++ "$@" -c "$source" -o "$output/${source##*/}.o"
' compile "$build/core" '{}' "${flags[@]}"
g++ "${flags[@]}" "$build"/core/*.o native/core/qualification/conformance.cpp native/core/qualification/runtime_cases.cpp native/core/qualification/limits_cases.cpp native/core/qualification/component_cases.cpp native/core/qualification/trace.cpp native/core/qualification/change_trigger_cases.cpp native/core/qualification/adaptive_variant_cases.cpp native/core/qualification/prefetch_cases.cpp native/core/qualification/scene_cache_cases.cpp native/core/qualification/gesture_cases.cpp native/core/qualification/screen_customization_cases.cpp native/core/qualification/package_metadata_cases.cpp native/core/qualification/frame_cases.cpp native/core/qualification/registry_binary_cases.cpp native/core/qualification/screen_pack_cases.cpp native/core/qualification/screen_compiler_cases.cpp -o "$build/sc_core_conformance"
cp "$build/sc_core_conformance" qualification-output/sc_core_conformance
if qualification-output/sc_core_conformance "$root"; then
  echo 'Native shared-runtime tests passed'
else
  status=$?
fi
g++ "${flags[@]}" "$build"/core/*.o native/core/qualification/latency_probe.cpp -o "$build/sc_latency_probe"
if "$build/sc_latency_probe"; then
  echo 'Native static idle ticks allocate zero times'
else
  status=$?
fi
g++ "${flags[@]}" -ffunction-sections -fdata-sections native/core/src/definition_cache.cpp native/core/qualification/cache_allocation_failure.cpp -Wl,--gc-sections -o "$build/sc_cache_allocation_failure"
if "$build/sc_cache_allocation_failure"; then
  echo 'Decoded screen cache survives injected allocation failures'
else
  status=$?
fi
g++ "${flags[@]}" "$build"/core/*.o native/core/qualification/motion_toast_cases.cpp -o "$build/sc_motion_toast_cases"
if "$build/sc_motion_toast_cases"; then
  echo 'Motion toast checks passed'
else
  status=$?
fi
/home/arthur/.bun/bin/bun --version
if /home/arthur/.bun/bin/bun contracts/types/generate.ts --check; then
  echo 'Generated contract files match contracts/types'
else
  status=$?
fi
# Link only this snapshot's canonical dependency; avoid root workspace installation.
mkdir -p node_modules/@smoothie-control
ln -s ../../packages/contracts node_modules/@smoothie-control/contracts
if SC_NATIVE_TEST="$root/qualification-output/sc_core_conformance" /home/arthur/.bun/bin/bun test packages/core/src/test; then
  echo 'TypeScript shared-runtime tests and cross-language trace passed'
else
  status=$?
fi
exit "$status"
