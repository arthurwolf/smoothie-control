#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
bash firmware/tests/host/diagnostic_usb_recovery.sh
mkdir -p host-output
trap 'rm -rf host-output' EXIT
flags=(-std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Ifirmware/recovery/include -Icontracts/native/include)
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1
/usr/bin/g++ "${flags[@]}" firmware/tests/host/recovery_counter.test.cpp -o host-output/recovery-counter
host-output/recovery-counter
for mode in full local; do
  local_flags=(); if [[ "$mode" == local ]]; then local_flags=(-DCONFIG_SC_S3_USB_LOCAL_ONLY=1); fi
  /usr/bin/g++ "${flags[@]}" "${local_flags[@]}" firmware/tests/host/firmware_update.test.cpp firmware/components/sc_platform/update/firmware.cpp -lcrypto -o "host-output/firmware-health-$mode"
  "host-output/firmware-health-$mode"
  /usr/bin/g++ "${flags[@]}" "${local_flags[@]}" firmware/tests/host/authorization.test.cpp -o "host-output/machine-health-$mode"
  "host-output/machine-health-$mode"
done
# Existing production settings codec and configuration decoder, including the
# explicit missing-only immutable local config; all other records fail closed.
/usr/bin/g++ "${flags[@]}" -Inative/core/include -Inative/core/src -ffunction-sections -fdata-sections -Wl,--gc-sections firmware/tests/host/settings.test.cpp firmware/components/sc_platform/storage/settings.cpp firmware/components/sc_platform/storage/gesture_preferences.cpp firmware/components/sc_platform/storage/favorite_editor.cpp firmware/components/sc_platform/storage/gesture_editor.cpp firmware/components/sc_platform/system/wifi_preferences.cpp firmware/components/sc_platform/system/configuration.cpp native/core/src/content.cpp native/core/src/gesture_configuration.cpp -lcrypto -o host-output/local-configuration
host-output/local-configuration

/usr/bin/g++ "${flags[@]}" firmware/tests/host/debug_maintenance.test.cpp -o host-output/debug-maintenance
host-output/debug-maintenance
