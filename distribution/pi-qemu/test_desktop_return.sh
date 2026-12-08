#!/usr/bin/env bash
# Run inside a disposable desktop Pi image guest.
set -euo pipefail
grep -Fqw 'smoothie_control.emulated=1' /proc/cmdline
test "$(id -un)" = smoothie
test -x /usr/bin/labwc

directory=/run/smoothie-display-mode
skip_panel="$directory/test-skip-panel"
cleanup() {
    if [ "$?" -ne 0 ]; then
        printf '{"type":"result","suite":"pi-packaged-desktop-return","status":"failed"}\n'
    fi
    rm -f -- "$skip_panel"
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

printf 'pi-packaged-desktop-return phase: open desktop\n'
smoothie-exit-to-desktop
wait_for_state desktop.service active

printf 'pi-packaged-desktop-return phase: restore desktop after skipped panel start\n'
touch "$skip_panel"
gio launch /usr/share/applications/smoothie-return.desktop
wait_for_state smoothie-return.service failed
systemctl is-active --quiet desktop.service
! systemctl is-active --quiet smoothie-control.service
test "$(cat "$directory/request")" = desktop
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

printf 'pi-packaged-desktop-return phase: retry successfully from desktop launcher\n'
rm -- "$skip_panel"
gio launch /usr/share/applications/smoothie-return.desktop
wait_for_state smoothie-control.service active
wait_for_state smoothie-return.service inactive
wait_for_state smoothie-return-error.service inactive
! systemctl is-active --quiet desktop.service
test "$(cat "$directory/request")" = smoothie-control
printf '{"type":"result","suite":"pi-packaged-desktop-return","status":"passed"}\n'
