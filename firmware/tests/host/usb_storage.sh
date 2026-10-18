#!/usr/bin/env bash
set -euo pipefail
# Qualification compilers and executables run only within the remote dispatcher.
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
mkdir -p host-output
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -g -Ifirmware/components/sc_platform/include firmware/tests/host/usb_storage_blocks.test.cpp -o host-output/usb-storage-blocks
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/usb-storage-blocks

python3 firmware/tools/embed_demo.py demos/3d-printer host-output/builtin_demo.generated.hpp
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -g -DSC_EMBEDDED_DEMO=1 -DSC_FLASH_STORAGE_TEST=1 -Ihost-output -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/usb_storage_source.test.cpp firmware/components/sc_platform/storage/revisions.cpp firmware/components/sc_platform/storage/builtin_demo.cpp -lcrypto -o host-output/usb-storage-source
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/usb-storage-source
