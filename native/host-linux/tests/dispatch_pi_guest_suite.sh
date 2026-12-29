#!/usr/bin/env bash
# Submit only the sources required by the guest, worker and operator route.
set -euo pipefail
root=$(cd "$(dirname "$0")/../../.." && pwd)
cd "$root"
test "$#" = 0 || exit 64
test "$(findmnt -n -o TARGET /media/arthur/tmp)" = /media/arthur/tmp
df -h /media/arthur/tmp >&2
out=$(mktemp -d /media/arthur/tmp/smoothie-control-pi-plugin-suite-XXXXXXXX)
touch "$out/.scratch-reaper"
printf '{"type":"artifact","workspace":"%s"}\n' "$out"
inputs=(
    contracts/native/{CMakeLists.txt,include}
    native/core/{CMakeLists.txt,include,src}
    native/plugins/{CMakeLists.txt,include,src}
    native/plugins/test/{CMakeLists.txt,codec.cpp,wamr.cpp}
    native/compiler-wasm/include
    native/host-linux/plugins
    native/host-linux/src/{pi_record_write,pi_screen_check,screen_source_manifest}.hpp
    native/host-linux/tests/{pi_guest_runner_test.py,pi_guest_process_test.cpp,pi_panel_plugin_test.cpp}
    native/host-linux/tests/{run_pi_guest_process,run_pi_panel_plugin,run_pi_guest_suite}.sh
    native/machine/tests/tools/install_cmake.py
    distribution/pi-image/plugin_guest.sh
    demos/plugin-hello/{home.yaml,package.yaml,plugins/hello.wasm}
    themes/light.yaml
)
# A concurrent edit between the dispatcher's hash and transfer steps rejects
# the request. Opt in to a local immutable copy only to recover that failure.
case "${SC_PI_PIN_INPUTS:-0}" in
    0) ;;
    1)
        mkdir "$out/source"
        cp --reflink=auto -a --parents "${inputs[@]}" "$out/source"
        root="$out/source"
        ;;
    *) exit 64 ;;
esac
args=()
for path in "${inputs[@]}"; do args+=(--include "$path"); done
exec ni-build arm --root "$root" "${args[@]}" --out "$out" -- \
    bash native/host-linux/tests/run_pi_guest_suite.sh
