#!/usr/bin/env bash
# The helper and core archive must come from the same native CMake build.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
test "$#" = 1 && test -x "$1" && test "$EUID" != 0 ||
  { echo 'Expected a native smoothie-plugin-guest executable and non-root account' >&2; exit 64; }
helper=$(realpath -- "$1")
core=$(dirname "$helper")/core/libsc_core.a
test -f "$core" || { echo 'Missing matching native core archive' >&2; exit 65; }
out=${SC_PI_GUEST_TMP:-}
if [[ -z "$out" ]]; then
  test "$(findmnt -n -o TARGET /data)" = /data
  df -h /data >&2
  out=$(mktemp -d /data/smoothie-control-pi-panel-plugin-XXXXXXXX)
  touch "$out/.scratch-reaper"
fi
test -f "$out/.scratch-reaper"
work=$(mktemp -d "$out/pi-panel-plugin.XXXXXXXX")
base=data/screens/src/plugin-hello
for target in valid changed symlink module broader; do
  mkdir -p "$work/$target/$base/plugins"
  cp demos/plugin-hello/{package,home}.yaml "$work/$target/$base/"
  if [[ "$target" != symlink ]]; then
    cp demos/plugin-hello/plugins/hello.wasm "$work/$target/$base/plugins/"
  fi
done
printf '\n# Unreviewed fixture edit\n' >> "$work/changed/$base/home.yaml"
printf 'X' >> "$work/module/$base/plugins/hello.wasm"
sed 's/permissions: \[scene\]/permissions: [scene, sound]/' demos/plugin-hello/package.yaml > "$work/broader/$base/package.yaml"
ln -s "$work/valid/$base/plugins/hello.wasm" "$work/symlink/$base/plugins/hello.wasm"
(cd "$work/valid" && sha256sum "$base/package.yaml" "$base/home.yaml" "$base/plugins/hello.wasm") > "$work/sources"
(cd "$work/broader" && sha256sum "$base/package.yaml" "$base/home.yaml" "$base/plugins/hello.wasm") > "$work/broader-sources"
g++ -std=c++17 -g -O1 -pthread -ffp-contract=off -ffunction-sections -fdata-sections -Wl,--gc-sections \
  -DSC_PI_PLUGIN_RUNNER=1 -DSC_PI_PLUGIN_TEST=1 -DSC_PLUGINS_SYSTEM_TOOL=0 \
  -fsanitize=address,undefined -fno-omit-frame-pointer -Icontracts/native/include \
  -Inative/core/include -Inative/core/src -Inative/plugins/include -Inative/host-linux \
  native/plugins/src/{service,abi_codec,module_inspector,capability_policy,scene_bridge}.cpp \
  native/host-linux/plugins/{panel_plugin,guest_process}.cpp native/host-linux/tests/pi_panel_plugin_test.cpp \
  "$core" -o "$work/pi-panel-plugin-test"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  timeout 45s "$work/pi-panel-plugin-test" "$helper" "$work"
