#!/usr/bin/env bash
# Only installed in a disposable offline guest. Never invoke controller hardware.
set -euo pipefail
trap 'if [ "$?" -ne 0 ]; then printf "%s\n" "{\"type\":\"result\",\"suite\":\"pi-packaged-arm-checks\",\"status\":\"failed\"}"; fi' EXIT
grep -Fqw 'smoothie_control.emulated=1' /proc/cmdline
test "$(id -un)" = smoothie
test "$(uname -m)" = aarch64
work=$(mktemp -d /data/home/arm-checks-XXXXXXXX)
cd "$work"
mkdir host-output
for name in read_only_machine_access_test display_input_test serial_transport_test network_transport_test pi_favorites_test pi_pack_install_test pi_settings_record_test pi_program_record_test pi_settings_persistence_replay pi_recovery_setup_replay pi_catalogue_replay pi_probe_panel_replay program_intake packaged_audio; do
    printf 'pi-packaged-arm-checks phase: %s\n' "$name"
    case "$name" in
        pi_pack_install_test) "/usr/libexec/sc-test-$name" "$work/staging" ;;
        pi_settings_persistence_replay|pi_recovery_setup_replay|pi_catalogue_replay|pi_probe_panel_replay)
            args=(--app /usr/bin/smoothie-control --theme /usr/share/smoothie-control/themes/material-dark.yaml
                  --workspace "$work/$name")
            if [ "$name" = pi_recovery_setup_replay ]; then
                args+=(--screens /data/sd/data/screens/src/shared/device-v1/responsive)
            elif [ "$name" = pi_catalogue_replay ]; then
                args+=(--shared /data/sd/data/screens/src/shared)
            fi
            /usr/bin/python3 -B "/usr/libexec/$name.py" "${args[@]}"
            ;;
        program_intake|packaged_audio) /bin/bash "/usr/libexec/sc-test-$name" ;;
        *) "/usr/libexec/sc-test-$name" ;;
    esac
    printf 'SC_ARM_PASSED %s\n' "$name"
done
printf '{"type":"result","suite":"pi-packaged-arm-checks","status":"passed"}\n'
