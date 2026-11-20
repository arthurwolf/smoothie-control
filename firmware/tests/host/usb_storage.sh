#!/usr/bin/env bash
set -euo pipefail
# Qualification compilers and executables run only within the remote dispatcher.
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
mkdir -p host-output
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -g -Ifirmware/components/sc_platform/include firmware/tests/host/usb_storage_blocks.test.cpp -o host-output/usb-storage-blocks
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/usb-storage-blocks

# Exercise the production USB backend against simulated FAT and disk drivers.
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -g -Ifirmware/tests/host/usb_storage_backend_fakes -Ifirmware/components/sc_platform/include firmware/tests/host/usb_storage_backend.test.cpp -o host-output/usb-storage-backend
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/usb-storage-backend
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -g -DCONFIG_SC_DIAG_USB_SD_ONLY=1 -DCONFIG_IDF_TARGET_ESP32S3=1 -DCONFIG_SC_PROFILE_CONFIRMED=1 -DCONFIG_SC_BOARD_WS_241_AMOLED=1 -DCONFIG_SC_USB_COMPOSITE=1 -DCONFIG_SC_DEBUG_USB=1 -Ifirmware/tests/host/usb_storage_backend_fakes -Ifirmware/components/sc_platform/include firmware/tests/host/usb_storage_backend.test.cpp -o host-output/usb-storage-sd-only
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/usb-storage-sd-only

python3 firmware/tools/embed_demo.py demos/3d-printer host-output/builtin_demo.generated.hpp
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -g -DSC_EMBEDDED_DEMO=1 -DSC_FLASH_STORAGE_TEST=1 -Ihost-output -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/usb_storage_source.test.cpp firmware/components/sc_platform/storage/volume.cpp firmware/components/sc_platform/storage/content_files.cpp firmware/components/sc_platform/storage/screen_cache_files.cpp firmware/components/sc_platform/storage/builtin_demo.cpp -lcrypto -o host-output/usb-storage-source
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/usb-storage-source
