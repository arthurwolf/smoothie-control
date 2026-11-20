#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
trap 'rm -rf host-output' EXIT
flags=(-std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/recovery_boot_fakes -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Ifirmware/recovery/include)
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1
for diagnostic in 0 1; do
  /usr/bin/g++ "${flags[@]}" -DCONFIG_SC_DIAG_USB_SD_ONLY="$diagnostic" -DCONFIG_IDF_TARGET_ESP32S3=1 -DCONFIG_SC_BOARD_WS_349_BAR=1 -DCONFIG_SC_PROFILE_CONFIRMED=1 -DCONFIG_SC_USB_COMPOSITE=1 -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_ESP_SYSTEM_PANIC_PRINT_REBOOT=1 -DCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=1 firmware/tests/host/recovery_boot.test.cpp firmware/components/sc_platform/system/recovery_boot.cpp -o "host-output/diagnostic-recovery-$diagnostic"
  "host-output/diagnostic-recovery-$diagnostic"
done
if /usr/bin/g++ "${flags[@]}" -DCONFIG_SC_DIAG_USB_SD_ONLY=1 -DCONFIG_IDF_TARGET_ESP32S3=1 -DCONFIG_SC_BOARD_WS_241_AMOLED=1 -DCONFIG_SC_PROFILE_CONFIRMED=1 -DCONFIG_SC_USB_COMPOSITE=1 -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_ESP_SYSTEM_PANIC_PRINT_HALT=1 -DCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=1 -c firmware/components/sc_platform/system/recovery_boot.cpp -o host-output/unsafe-panic.o >host-output/unsafe-panic.log 2>&1; then
  echo 'Unsafe halt-on-panic diagnostic unexpectedly compiled' >&2; exit 1
fi
grep -q 'requires a rebooting panic policy' host-output/unsafe-panic.log
if /usr/bin/g++ "${flags[@]}" -DCONFIG_SC_DIAG_USB_SD_ONLY=1 -DCONFIG_IDF_TARGET_ESP32S3=1 -DCONFIG_SC_BOARD_WS_241_AMOLED=1 -DCONFIG_SC_PROFILE_CONFIRMED=1 -DCONFIG_SC_USB_COMPOSITE=1 -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_ESP_SYSTEM_PANIC_PRINT_REBOOT=1 -DCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=0 -c firmware/components/sc_platform/system/recovery_boot.cpp -o host-output/unsafe-rollback.o >host-output/unsafe-rollback.log 2>&1; then
  echo 'Diagnostic without SDK rollback unexpectedly compiled' >&2; exit 1
fi
grep -q 'requires SDK application rollback' host-output/unsafe-rollback.log
