#!/usr/bin/env bash
# Run from the repository root with the native, unsanitized interpreter helper.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
test "$#" = 1 && test -x "$1" && test "$EUID" != 0 ||
  { echo 'Expected a native smoothie-plugin-guest executable and non-root account' >&2; exit 64; }
helper=$(realpath -- "$1")
out=${SC_PI_GUEST_TMP:-}
if [[ -z "$out" ]]; then
  test "$(findmnt -n -o TARGET /data)" = /data
  df -h /data >&2
  out=$(mktemp -d /data/smoothie-control-pi-guest-process-XXXXXXXX)
  touch "$out/.scratch-reaper"
fi
test -f "$out/.scratch-reaper"
work=$(mktemp -d "$out/pi-guest-process.XXXXXXXX")
g++ -std=c++17 -g -O1 -pthread -Wall -Wextra -Wpedantic -fsanitize=address,undefined \
  -fno-omit-frame-pointer -Icontracts/native/include -Inative/plugins/include \
  native/plugins/src/{abi_codec,capability_policy}.cpp native/host-linux/plugins/guest_process.cpp \
  native/host-linux/tests/pi_guest_process_test.cpp -o "$work/pi-guest-process-test"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  timeout 30s "$work/pi-guest-process-test" "$helper" demos/plugin-hello/plugins/hello.wasm
