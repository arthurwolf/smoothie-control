#!/usr/bin/env bash
set -euo pipefail
# Must run inside the installed whole-job remote dispatcher, never locally.
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
/usr/bin/g++ --version | head -1
case "${1:-all}" in all|executor|interactions|transport) ;; *) exit 64 ;; esac
if [[ "${1:-all}" == all ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/platform_primitives.test.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/platform-primitives
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/platform-primitives

# Link the real importer, canonical path parser and manifest decoder.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Wl,--gc-sections -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/content_import.test.cpp firmware/components/sc_platform/update/content.cpp native/core/src/content.cpp native/core/src/content_decode.cpp -lcrypto -o host-output/content-import
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/content-import

# Actual POSIX persistence, corruption recovery and publication commit boundary.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/revision_store.test.cpp firmware/components/sc_platform/storage/revisions.cpp -lcrypto -o host-output/revision-store
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/revision-store host-output/revision-files

# OTA state transitions against an explicit SDK flash double, real SHA256.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/firmware_update.test.cpp firmware/components/sc_platform/update/firmware.cpp -lcrypto -o host-output/firmware-update
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-update
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DCONFIG_SC_FIRMWARE_RECEIVE=0 -DCONFIG_SC_FIRMWARE_ACTIVATE=0 -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/firmware_update.test.cpp firmware/components/sc_platform/update/firmware.cpp -lcrypto -o host-output/firmware-disabled
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-disabled

# Actual publisher-signature verification with ephemeral test-only RSA keys.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/firmware_trust.test.cpp firmware/components/sc_platform/update/trust.cpp -lcrypto -o host-output/firmware-trust
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-trust

/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/authorization.test.cpp -o host-output/authorization
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/authorization

/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/settings.test.cpp firmware/components/sc_platform/storage/settings.cpp -lcrypto -o host-output/settings
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/settings

for profile in UNCONFIGURED ORIGINAL_TOUCH 185B; do
    flags=()
    if [[ "$profile" != UNCONFIGURED ]]; then flags+=("-DCONFIG_SC_BOARD_WS_$profile=1"); fi
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer "${flags[@]}" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/board_profiles.test.cpp firmware/components/sc_platform/board/profiles.cpp -o "host-output/profile-$profile"
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "host-output/profile-$profile"
done

/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/inputs.test.cpp firmware/components/sc_platform/input/inputs.cpp -o host-output/inputs
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/inputs

# Use the actual pinned ESP-IDF URL parser, not a host parser double.
sdk_http_parser=/data/smoothie-control-esp32-validation-deps-20261013/dependencies/esp-idf-v5.5.2/components/http_parser
test -f "$sdk_http_parser/http_parser.c"
/usr/bin/gcc -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -I"$sdk_http_parser" -c "$sdk_http_parser/http_parser.c" -o host-output/http-parser.o
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -I"$sdk_http_parser" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/endpoints.test.cpp firmware/components/sc_platform/transport/endpoint.cpp host-output/http-parser.o -o host-output/endpoints
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/endpoints

/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/network.test.cpp firmware/components/sc_platform/transport/network.cpp -o host-output/network
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/network

fi

if [[ "${1:-all}" == all || "${1:-all}" == executor ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/executor.test.cpp firmware/components/sc_platform/system/executor.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/executor
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/executor

fi
if [[ "${1:-all}" == all || "${1:-all}" == interactions ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Wl,--gc-sections -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/interactions.test.cpp firmware/components/sc_platform/display/editor.cpp firmware/components/sc_platform/display/dialog.cpp -o host-output/interactions
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/interactions
fi
if [[ "${1:-all}" == all || "${1:-all}" == transport ]]; then
sdk_http_parser=/data/smoothie-control-esp32-validation-deps-20261013/dependencies/esp-idf-v5.5.2/components/http_parser
/usr/bin/gcc -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -I"$sdk_http_parser" -c "$sdk_http_parser/http_parser.c" -o host-output/transport-http-parser.o
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DCONFIG_SC_MACHINE_ENABLED=1 -I"$sdk_http_parser" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/transport.test.cpp firmware/components/sc_platform/transport/transport.cpp firmware/components/sc_platform/transport/endpoint.cpp firmware/components/sc_platform/transport/network.cpp firmware/components/sc_platform/system/executor.cpp firmware/components/sc_platform/system/allocation.cpp host-output/transport-http-parser.o -o host-output/transport
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/transport
fi
