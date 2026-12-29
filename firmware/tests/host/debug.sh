#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
mkdir -p host-output
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -g -Ifirmware/components/sc_platform/include firmware/tests/host/debug_protocol.test.cpp -o host-output/debug-protocol
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 host-output/debug-protocol

/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -g -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_SC_USB_COMPOSITE=1 -Ifirmware/tests/host/debug_restart_fakes -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/debug_restart.test.cpp firmware/components/sc_platform/system/debug.cpp -o host-output/debug-restart
for scenario in storage normal normal-error maintenance-on maintenance-off rescue download maintenance-error download-error partial disconnected disconnected-complete missed-disconnect partial-missed-disconnect zero-missed-disconnect completed-missed-disconnect; do
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 host-output/debug-restart "$scenario"
done

/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -g -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_SC_DEBUG_TRACE=1 -DCONFIG_SC_BOARD_WS_349_BAR=1 -Ifirmware/tests/host/debug_trace_include -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/debug_usb.test.cpp firmware/components/sc_platform/system/debug.cpp -o host-output/debug-usb
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 host-output/debug-usb
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -g -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_SC_DEBUG_UART=1 -DCONFIG_SC_BOARD_CROWPANEL_ADVANCE_50=1 -Ifirmware/tests/host/debug_uart_include -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/debug_crow_uart.test.cpp firmware/components/sc_platform/system/debug.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/debug-crow-uart
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 host-output/debug-crow-uart
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -g -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_SC_DEBUG_UART=1 -DCONFIG_SC_BOARD_CROWPANEL_ADVANCE_50=1 -pthread -DCONFIG_SC_WEB_CONSOLE=1 -DCONFIG_SC_DEBUG_UART_BAUD_RATE=460800 -DEXPECTED_DEBUG_UART_BAUD=460800 -Ifirmware/tests/host/debug_uart_include -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/debug_crow_uart.test.cpp firmware/components/sc_platform/system/debug.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/debug-crow-uart-fast
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 host-output/debug-crow-uart-fast
/usr/bin/g++ -std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -g -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_SC_DEBUG_UART=1 -DCONFIG_SC_BOARD_EMULATED=1 -Ifirmware/tests/host/debug_uart_include -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/debug_emulated_uart.test.cpp firmware/components/sc_platform/system/debug.cpp -o host-output/debug-emulated-uart
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 host-output/debug-emulated-uart
PYTHONDONTWRITEBYTECODE=1 python3 firmware/tests/host/debug_client_test.py

# Interface flash mount policy and flash folder reads share the debug USB gate.
bash firmware/tests/host/interface_flash.sh
