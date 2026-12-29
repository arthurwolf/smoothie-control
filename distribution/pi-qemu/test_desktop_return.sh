#!/usr/bin/env bash
# Run inside a disposable desktop Pi image guest.
set -euo pipefail
grep -Fqw 'smoothie_control.emulated=1' /proc/cmdline
test "$(id -un)" = smoothie
test -x /usr/bin/labwc

directory=/run/smoothie-display-mode
skip_panel="$directory/test-skip-panel"
skip_desktop="$directory/test-skip-desktop"
cleanup() {
    if [ "$?" -ne 0 ]; then
        printf '{"type":"result","suite":"pi-packaged-desktop-return","status":"failed"}\n'
    fi
    rm -f -- "$skip_panel" "$skip_desktop"
}
trap cleanup EXIT

wait_for_state() {
    local service=$1 state=$2
    for ((attempt=0; attempt<90; attempt++)); do
        if [ "$(systemctl show --property=ActiveState --value "$service")" = "$state" ]; then
            return 0
        fi
        sleep 1
    done
    return 1
}

printf 'pi-packaged-desktop-return phase: wait for panel\n'
wait_for_state smoothie-control.service active
printf 'SC_DESKTOP_PASSED panel-active\n'
printf 'pi-packaged-desktop-return phase: verify next startup without leaving the panel\n'
test "$(smoothie-boot-default --boot-mode)" = smoothie-control
for mode in desktop smoothie-control; do
    smoothie-boot-default "$mode"
    test "$(smoothie-boot-default --boot-mode)" = "$mode"
    /usr/libexec/smoothie-boot-gate "$mode" --boot-default
    systemctl is-active --quiet smoothie-control.service
done
printf 'SC_DESKTOP_PASSED startup-preserved\n'
printf 'pi-packaged-desktop-return phase: restore panel after skipped desktop start\n'
touch "$skip_desktop"
smoothie-exit-to-desktop
wait_for_state smoothie-desktop.service failed
wait_for_state smoothie-control.service active
wait_for_state desktop.service inactive
test "$(cat "$directory/request")" = smoothie-control
rm -- "$skip_desktop"

printf 'SC_DESKTOP_PASSED panel-restored\n'
printf 'pi-packaged-desktop-return phase: open desktop\n'
smoothie-exit-to-desktop
wait_for_state desktop.service active
wait_for_state smoothie-desktop.service inactive
wait_for_state smoothie-control.service inactive

printf 'SC_DESKTOP_PASSED desktop-active\n'
printf 'pi-packaged-desktop-return phase: restore desktop after skipped panel start\n'
touch "$skip_panel"
gio launch /usr/share/applications/smoothie-return.desktop
wait_for_state smoothie-return.service failed
systemctl is-active --quiet desktop.service
wait_for_state smoothie-control.service inactive
test "$(cat "$directory/request")" = desktop
test "$(smoothie-boot-default --boot-mode)" = smoothie-control
wait_for_state smoothie-return-error.service active
dialog_ready=false
for ((attempt=0; attempt<30; attempt++)); do
    if dialog_pid=$(systemctl show --property=MainPID --value smoothie-return-error.service) &&
        [[ "$dialog_pid" =~ ^[1-9][0-9]*$ ]] &&
        [ "$(ps -p "$dialog_pid" -o comm=)" = zenity ]; then
        dialog_ready=true
        break
    fi
    sleep 1
done
if ! "$dialog_ready"; then
    systemctl status --no-pager desktop.service smoothie-return-error.service >&2 || true
    exit 1
fi

printf 'SC_DESKTOP_PASSED desktop-restored\n'
printf 'pi-packaged-desktop-return phase: retry successfully from desktop launcher\n'
rm -- "$skip_panel"
gio launch /usr/share/applications/smoothie-return.desktop
wait_for_state smoothie-control.service active
wait_for_state smoothie-return.service inactive
wait_for_state smoothie-return-error.service inactive
wait_for_state desktop.service inactive
test "$(cat "$directory/request")" = smoothie-control
printf 'SC_DESKTOP_PASSED panel-returned\n'
printf 'pi-packaged-desktop-return phase: refuse exit while a profile is being saved\n'
(
    flock -n -x 8
    smoothie-exit-to-desktop
    wait_for_state smoothie-desktop.service failed
    systemctl is-active --quiet smoothie-control.service
    test "$(cat "$directory/request")" = smoothie-control
) 8</data/state
printf 'SC_DESKTOP_PASSED profile-lock-refused\n'
printf '{"type":"result","suite":"pi-packaged-desktop-return","status":"passed"}\n'
