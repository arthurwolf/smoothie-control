#!/usr/bin/env bash
# Native Linux qualification of the same helper and source pin as the Pi image.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
test "$(findmnt -n -o TARGET /data)" = /data
df -h /data >&2
work=$(mktemp -d /data/smoothie-control-pi-plugin-suite-XXXXXXXX)
touch "$work/.scratch-reaper"
export TMPDIR="$work" PYTHONDONTWRITEBYTECODE=1 SC_PI_GUEST_TMP="$work"
printf '{"type":"artifact","workspace":"%s"}\n' "$work"
printf '{"type":"progress","suite":"pi-guest-linux","phase":"prepare-interpreter"}\n'
source distribution/pi-image/plugin_guest.sh
prepare_plugin_guest "$work"
mkdir "$work/wamr"
tar -xzf "$work/wamr.tar.gz" --strip-components=1 -C "$work/wamr"
cmake="$work/cmake-tools/cmake/data/bin/cmake"
build="$work/native-build"
"$cmake" -S native/plugins/test -B "$build" -DCMAKE_BUILD_TYPE=Debug \
  -DWAMR_ROOT="$work/wamr" -DSC_PI_GUEST_RUNNER=ON
"$cmake" --build "$build" --target smoothie-plugin-guest --parallel 4
helper="$build/smoothie-plugin-guest"
printf '{"type":"artifact","name":"smoothie-plugin-guest","architecture":"%s","sha256":"%s"}\n' \
  "$(uname -m)" "$(sha256sum "$helper" | cut -d' ' -f1)"
printf '{"type":"artifact","name":"hello.wasm","sha256":"%s"}\n' \
  "$(sha256sum demos/plugin-hello/plugins/hello.wasm | cut -d' ' -f1)"
# Test stages share only the immutable helper and archive. Preserve every
# outcome in one receipt even when one stage rejects the candidate.
status=0
run_guest_stage() {
  local phase=$1 code=0
  shift
  printf '{"type":"progress","suite":"pi-guest-linux","phase":"%s"}\n' "$phase"
  "$@" || code=$?
  printf '{"type":"result","suite":"pi-guest-linux","phase":"%s","exit_code":%d}\n' "$phase" "$code"
  if (( code && !status )); then status=$code; fi
}
run_guest_stage runner python3 -B native/host-linux/tests/pi_guest_runner_test.py "$helper" -v
run_guest_stage worker bash native/host-linux/tests/run_pi_guest_process.sh "$helper"
run_guest_stage panel bash native/host-linux/tests/run_pi_panel_plugin.sh "$helper"
if (( status )); then
  printf '{"type":"summary","suite":"pi-guest-linux","result":"failed"}\n'
  exit "$status"
fi
printf '{"type":"summary","suite":"pi-guest-linux","result":"passed"}\n'
