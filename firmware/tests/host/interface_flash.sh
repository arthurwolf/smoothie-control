#!/usr/bin/env bash
set -euo pipefail
# Qualification compilers and executables run only within the remote dispatcher.
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
mkdir -p host-output
# Interface flash: pristine-only format policy, plain-folder reads through ContentFiles, unmount guard.
python3 firmware/tools/embed_demo.py demos/3d-printer host-output/builtin_demo.generated.hpp
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -g -DSC_EMBEDDED_DEMO=1 -DSC_FLASH_STORAGE_TEST=1 -Ihost-output -Ifirmware/tests/host/interface_flash_fakes -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/interface_flash.test.cpp firmware/components/sc_platform/storage/interface_flash.cpp firmware/components/sc_platform/storage/volume.cpp firmware/components/sc_platform/storage/content_files.cpp firmware/components/sc_platform/storage/screen_cache_files.cpp firmware/components/sc_platform/storage/builtin_demo.cpp -lcrypto -o host-output/interface-flash
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/interface-flash
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -g -DSC_EMBEDDED_DEMO=1 -DSC_FLASH_STORAGE_TEST=1 -DCONFIG_SC_DIAG_USB_SD_ONLY=1 -Ihost-output -Ifirmware/tests/host/interface_flash_fakes -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/interface_flash.test.cpp firmware/components/sc_platform/storage/interface_flash.cpp firmware/components/sc_platform/storage/volume.cpp firmware/components/sc_platform/storage/content_files.cpp firmware/components/sc_platform/storage/screen_cache_files.cpp firmware/components/sc_platform/storage/builtin_demo.cpp -lcrypto -o host-output/interface-flash-sd-only
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/interface-flash-sd-only
