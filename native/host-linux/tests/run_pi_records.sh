#!/usr/bin/env bash
# Focused preflight for the Linux image. The complete transport suite runs separately.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
out=${1:?isolated output directory required}
test -f "$out/.scratch-reaper"
mkdir -p "$out/host-output"
flags=(-std=c++17 -O0 -pthread -ffunction-sections -fdata-sections
       -Icontracts/native/include -Inative/core/include -Inative/core/src
       -Inative/machine/include -Inative/machine/src)
objects=()
for input in keyboard touch; do
    dependencies=()
    if [[ $input == touch ]]; then dependencies+=(native/host-linux/input/evdev_input.cpp); fi
    g++ "${flags[@]}" -Wall -Wextra -Wpedantic -Werror "${dependencies[@]}" \
        "native/host-linux/src/pi_${input}_config.cpp" "native/host-linux/tests/pi_${input}_config_test.cpp" \
        -o "$out/$input-config"
    (cd "$out" && "./$input-config")
    printf '{"type":"result","suite":"pi-%s-config","status":"passed"}\n' "$input"
done
g++ "${flags[@]}" -Wall -Wextra -Wpedantic -Werror native/host-linux/src/pi_probe_preferences.cpp \
    native/host-linux/tests/pi_probe_sync_trace.cpp -Wl,--wrap=fsync \
    native/host-linux/tests/pi_probe_preferences_test.cpp -o "$out/probe-preferences"
(cd "$out" && ./probe-preferences)
printf '%s\n' '{"type":"result","suite":"pi-probe-preferences","status":"passed"}'
g++ "${flags[@]}" -Wall -Wextra -Wpedantic -Werror native/host-linux/tests/read_only_machine_access_test.cpp -o "$out/permissions"
"$out/permissions"
printf '{"type":"result","suite":"pi-operator-permissions","status":"passed"}\n'
g++ "${flags[@]}" -Wall -Wextra -Wpedantic -Werror -DSC_TEST_PROGRAM_SYNC -Wl,--wrap=fsync \
    native/host-linux/tests/pi_program_record_test.cpp -o "$out/record-test"
(cd "$out" && ./record-test)
printf '%s\n' '{"type":"result","suite":"pi-program-record","status":"passed"}'
g++ "${flags[@]}" -Wall -Wextra -Wpedantic -Werror native/host-linux/tests/pi_audio_output_test.cpp -o "$out/audio-output"
(cd "$out" && ./audio-output)
printf '{"type":"result","suite":"pi-audio-output","status":"passed"}\n'
for source in native/core/src/{content,sha256}.cpp native/host-linux/transport/{serial,network}_transport.cpp native/host-linux/src/machine_profile.cpp; do
    object="$out/${source##*/}.o"
    g++ "${flags[@]}" -c "$source" -o "$object"
    objects+=("$object")
done
for test in pi_settings_record pi_profile_store machine_profile_stop; do
    g++ "${flags[@]}" -Wl,--gc-sections "${objects[@]}" "native/host-linux/tests/${test}_test.cpp" -o "$out/$test"
    (cd "$out" && "./$test")
    printf '{"type":"result","suite":"%s","status":"passed"}\n' "$test"
done
for test in pi_login_observation pi_network_initial_snapshot; do
    g++ "${flags[@]}" -Wl,--gc-sections native/core/src/json_text.cpp native/host-linux/src/pi_network.cpp \
        "native/host-linux/tests/${test}_test.cpp" -o "$out/$test"
    "$out/$test"
    printf '{"type":"result","suite":"%s","status":"passed"}\n' "$test"
done
g++ "${flags[@]}" native/host-linux/src/pi_hostname.cpp native/host-linux/tests/pi_hostname_worker_test.cpp -o "$out/settings"
"$out/settings"
printf '{"type":"result","suite":"pi-system-settings","status":"passed"}\n'
