#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
mkdir -p host-output
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -g -Ifirmware/components/sc_platform/include firmware/tests/host/debug_protocol.test.cpp -o host-output/debug-protocol
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 host-output/debug-protocol

/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -g -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_SC_DEBUG_TRACE=1 -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/debug_usb.test.cpp firmware/components/sc_platform/system/debug.cpp -o host-output/debug-usb
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 host-output/debug-usb
PYTHONDONTWRITEBYTECODE=1 python3 firmware/tests/host/debug_client_test.py

# Storage bounds and flash/embedded source isolation share the debug USB gate.
bash firmware/tests/host/usb_storage.sh
