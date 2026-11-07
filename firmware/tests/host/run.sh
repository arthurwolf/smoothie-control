#!/usr/bin/env bash
set -euo pipefail
# Must run inside the installed whole-job remote dispatcher, never locally.
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
if [[ "${1:-all}" == recovery ]]; then exec bash firmware/tests/host/recovery_health.sh; fi
if [[ "${1:-all}" == debug ]]; then exec bash firmware/tests/host/debug.sh; fi
mkdir -p host-output
python3 firmware/tests/host/crowpanel_memory_budget.test.py
# The sanitizer test programs are large and only their logs matter; the dispatcher caps what a job may return.
trap 'rm -rf host-output' EXIT
/usr/bin/g++ --version | head -1
if [[ "${1:-all}" == background ]]; then
    python3 firmware/tools/embed_demo.py demos/3d-printer host-output/builtin_demo.generated.hpp
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_EMBEDDED_DEMO=1 -Ihost-output -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/background_content_work.test.cpp firmware/components/sc_platform/storage/builtin_demo.cpp native/core/src/*.cpp -o host-output/background-content-work
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/background-content-work
    exit
fi
case "${1:-all}" in all|profiles|executor|interactions|transport|display|inputs|entry|settings|latency|interfaces|themeprobe) ;; *) exit 64 ;; esac
if [[ "${1:-all}" == all || "${1:-all}" == transport ]]; then
python3 firmware/tools/prepare_host_sdk.py
fi
if [[ "${1:-all}" == all ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/platform_primitives.test.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/platform-primitives
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/platform-primitives

# Scan-out arithmetic and interrupt-side counters of the CrowPanel RGB panel.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/rgb_scanout.test.cpp -o host-output/rgb-scanout
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/rgb-scanout

# Link the real importer, canonical path parser and manifest decoder.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Wl,--gc-sections -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/content_import.test.cpp firmware/components/sc_platform/update/content.cpp native/core/src/*.cpp -lcrypto -o host-output/content-import
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/content-import

# Actual POSIX persistence, corruption recovery and publication commit boundary.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_INTERFACE_CATALOGUE_TESTS -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/revision_store.test.cpp firmware/components/sc_platform/storage/revisions.cpp firmware/components/sc_platform/storage/builtin_demo.cpp firmware/components/sc_platform/storage/screen_edit.cpp firmware/components/sc_platform/storage/interface_catalogue.cpp native/core/src/*.cpp -lcrypto -o host-output/revision-store
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/revision-store host-output/revision-files

# Same immutable demo bytes used by the firmware and web host, no mounted SD.
python3 firmware/tools/embed_demo.py demos/3d-printer host-output/builtin_demo.generated.hpp
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_EMBEDDED_DEMO=1 -Ihost-output -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/builtin_demo.test.cpp firmware/components/sc_platform/storage/revisions.cpp firmware/components/sc_platform/storage/builtin_demo.cpp -lcrypto -o host-output/builtin-demo
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/builtin-demo

# The complete host suite includes the same storage gate as the debug suite.
bash firmware/tests/host/usb_storage.sh

# Canonical reference validation of the complete demo under an8MiB live allocation ceiling.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_EMBEDDED_DEMO=1 -Ihost-output -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/demo_admission.test.cpp firmware/components/sc_platform/storage/builtin_demo.cpp native/core/src/*.cpp -o host-output/demo-admission
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/demo-admission

# Background validation of a recovered package, against the embedded demo.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_EMBEDDED_DEMO=1 -Ihost-output -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/deferred_package_validation.test.cpp firmware/components/sc_platform/storage/builtin_demo.cpp native/core/src/*.cpp -o host-output/deferred-package-validation
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/deferred-package-validation
# Scheduler-side glue of background reads: one read at a time, cancellation, prefetch before validation.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_EMBEDDED_DEMO=1 -Ihost-output -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/background_content_work.test.cpp firmware/components/sc_platform/storage/builtin_demo.cpp native/core/src/*.cpp -o host-output/background-content-work
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/background-content-work

# Existing canonical conformance and activation/rollback/cancellation cases.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Wpedantic -Wno-misleading-indentation -fsanitize=address,undefined -fno-omit-frame-pointer -Icontracts/native/include -Inative/core/include -Inative/core/src native/core/src/*.cpp native/core/qualification/conformance.cpp native/core/qualification/runtime_cases.cpp native/core/qualification/package_cases.cpp native/core/qualification/limits_cases.cpp native/core/qualification/component_cases.cpp native/core/qualification/trace.cpp native/core/qualification/change_trigger_cases.cpp native/core/qualification/adaptive_variant_cases.cpp native/core/qualification/prefetch_cases.cpp native/core/qualification/scene_cache_cases.cpp native/core/qualification/gesture_cases.cpp native/core/qualification/screen_customization_cases.cpp native/core/qualification/manifest_encode_cases.cpp -o host-output/core-conformance
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/core-conformance "$PWD"

# OTA state transitions against an explicit SDK flash double, real SHA256.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Ifirmware/recovery/include -Icontracts/native/include firmware/tests/host/firmware_update.test.cpp firmware/components/sc_platform/update/firmware.cpp -lcrypto -o host-output/firmware-update
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-update
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DCONFIG_SC_FIRMWARE_RECEIVE=0 -DCONFIG_SC_FIRMWARE_ACTIVATE=0 -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Ifirmware/recovery/include -Icontracts/native/include firmware/tests/host/firmware_update.test.cpp firmware/components/sc_platform/update/firmware.cpp -lcrypto -o host-output/firmware-disabled
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-disabled

# Actual publisher-signature verification with ephemeral test-only RSA keys.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/firmware_trust.test.cpp firmware/components/sc_platform/update/trust.cpp -lcrypto -o host-output/firmware-trust
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-trust

/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/authorization.test.cpp -o host-output/authorization
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/authorization

# Header-only screen-change latency units: theme read ledger, content bytes
# cache, idle content prefetcher, the screen-change trace and the console input origin list.



# Use the actual pinned ESP-IDF URL parser, not a host parser double.
sdk_http_parser=/data/smoothie-control-esp32-validation-deps-20261013/dependencies/esp-idf-v5.5.2/components/http_parser
test -f "$sdk_http_parser/http_parser.c"
/usr/bin/gcc -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -I"$sdk_http_parser" -c "$sdk_http_parser/http_parser.c" -o host-output/http-parser.o
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -I"$sdk_http_parser" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/endpoints.test.cpp firmware/components/sc_platform/transport/endpoint.cpp host-output/http-parser.o -o host-output/endpoints
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/endpoints



fi

if [[ "${1:-all}" == all || "${1:-all}" == profiles ]]; then
for profile in UNCONFIGURED ORIGINAL_TOUCH 185B 349_BAR 241_AMOLED; do
    flags=()
    if [[ "$profile" != UNCONFIGURED ]]; then flags+=("-DCONFIG_SC_BOARD_WS_$profile=1"); fi
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer "${flags[@]}" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/board_profiles.test.cpp firmware/components/sc_platform/board/profiles.cpp -o "host-output/profile-$profile"
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "host-output/profile-$profile"
done

fi

if [[ "${1:-all}" == all || "${1:-all}" == executor ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/executor.test.cpp firmware/components/sc_platform/system/executor.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/executor
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/executor

fi
if [[ "${1:-all}" == all || "${1:-all}" == interactions ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Wl,--gc-sections -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/interactions.test.cpp firmware/components/sc_platform/display/editor.cpp firmware/components/sc_platform/display/dialog.cpp firmware/components/sc_platform/display/entry_model.cpp -o host-output/interactions
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/interactions
fi
if [[ "${1:-all}" == all || "${1:-all}" == transport ]]; then
sdk_http_parser=/data/smoothie-control-esp32-validation-deps-20261013/dependencies/esp-idf-v5.5.2/components/http_parser
/usr/bin/gcc -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -I"$sdk_http_parser" -c "$sdk_http_parser/http_parser.c" -o host-output/transport-http-parser.o
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DCONFIG_SC_MACHINE_ENABLED=1 -I"$sdk_http_parser" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/transport.test.cpp firmware/components/sc_platform/transport/transport.cpp firmware/components/sc_platform/transport/endpoint.cpp firmware/components/sc_platform/transport/network.cpp firmware/components/sc_platform/system/executor.cpp firmware/components/sc_platform/system/allocation.cpp host-output/transport-http-parser.o -o host-output/transport
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/transport
fi
# Wi-Fi settings, network and online services (independent of the native core link set).
if [[ "${1:-all}" == all || "${1:-all}" == settings ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src -ffunction-sections -fdata-sections -Wl,--gc-sections firmware/tests/host/settings.test.cpp firmware/components/sc_platform/storage/settings.cpp firmware/components/sc_platform/storage/gesture_preferences.cpp firmware/components/sc_platform/system/configuration.cpp native/core/src/content.cpp native/core/src/gesture_configuration.cpp -lcrypto -o host-output/settings
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/settings
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/network.test.cpp firmware/components/sc_platform/transport/network.cpp -o host-output/network
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/network
# Wi-Fi settings store, bounded HTTP GET, internet probe and live-data poller.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/settings_store.test.cpp firmware/components/sc_platform/system/settings_store.cpp -o host-output/settings-store
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/settings-store
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/online.test.cpp firmware/components/sc_platform/transport/online.cpp firmware/components/sc_platform/transport/http_get.cpp firmware/components/sc_platform/transport/network.cpp -o host-output/online
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/online
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_INTERFACE_CATALOGUE_TESTS -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/revision_store.test.cpp firmware/components/sc_platform/storage/revisions.cpp firmware/components/sc_platform/storage/builtin_demo.cpp firmware/components/sc_platform/storage/screen_edit.cpp firmware/components/sc_platform/storage/interface_catalogue.cpp native/core/src/*.cpp -lcrypto -o host-output/revision-store
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/revision-store host-output/revision-files
fi
if [[ "${1:-all}" == all || "${1:-all}" == display ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Wl,--gc-sections -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/display.test.cpp firmware/components/sc_platform/display/panel.cpp firmware/components/sc_platform/display/present.cpp firmware/components/sc_platform/display/editor.cpp firmware/components/sc_platform/display/dialog.cpp firmware/components/sc_platform/display/entry_model.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/display
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/display
# Text breaking, theme palette and canvas geometry shared by the LVGL painter (header-only, no LVGL needed).
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/render_pure.test.cpp -o host-output/render-pure
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/render-pure
fi

if [[ "${1:-all}" == all || "${1:-all}" == inputs ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include firmware/tests/host/inputs.test.cpp firmware/components/sc_platform/input/inputs.cpp firmware/components/sc_platform/input/button_edges.cpp -o host-output/inputs
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/inputs
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/button_gesture.test.cpp firmware/components/sc_platform/input/button_edges.cpp -o host-output/button_gesture
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/button_gesture
fi

if [[ "${1:-all}" == all || "${1:-all}" == entry ]]; then
# Text entry screen state machine (grid and scan modes) replaying the fixture shared with the TypeScript twin.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/entry.test.cpp firmware/components/sc_platform/display/entry_model.cpp native/core/src/json_text.cpp -o host-output/entry
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/entry contracts/fixtures/entry-screen-v0.1.jsonl
fi

if [[ "${1:-all}" == all || "${1:-all}" == latency ]]; then
    mkdir -p host-output
    for latency_unit in theme_read_ledger content_bytes_cache content_prefetcher screen_change_trace console_input_origins memory_placement wake_schedule axs15231b_report; do
        /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include "firmware/tests/host/$latency_unit.test.cpp" -o "host-output/$latency_unit"
        ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "host-output/$latency_unit"
        # Sanitizer builds are large; the dispatcher caps what a job may return.
        rm -f "host-output/$latency_unit"
    done
fi


# Real pre-start core renders must preserve the host recovery shell.
if [[ "${1:-all}" == all || "${1:-all}" == interfaces ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-missing-field-initializers -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/recovery_frame_owner.test.cpp native/core/src/*.cpp -o host-output/recovery-frame-owner
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/recovery-frame-owner
rm -f host-output/recovery-frame-owner
fi

# Interface transaction tests exercise the production injected coordinator.
if [[ "${1:-all}" == all || "${1:-all}" == interfaces ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/interface_trial.test.cpp -o host-output/interface-trial
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/interface-trial
fi

# Discovered SD interfaces: production storage, restricted YAML and package decoder.
if [[ "${1:-all}" == all || "${1:-all}" == interfaces ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Wl,--gc-sections -DSC_INTERFACE_CATALOGUE_TESTS -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/revision_store.test.cpp firmware/components/sc_platform/storage/revisions.cpp firmware/components/sc_platform/storage/screen_edit.cpp firmware/components/sc_platform/storage/interface_catalogue.cpp firmware/components/sc_platform/storage/builtin_demo.cpp native/core/src/*.cpp -lcrypto -o host-output/interface-catalogue
python3 firmware/tests/host/stage_interface_fixture.py host-output/first-party-sd
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/interface-catalogue host-output/interface-files host-output/first-party-sd
python3 firmware/tests/host/stage_interface_fixture.py host-output/first-party-sd --cleanup
fi

if [[ "${1:-all}" == themeprobe ]]; then
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Wno-misleading-indentation -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/theme_decode_peak.test.cpp native/core/src/*.cpp -o host-output/theme-decode-peak
    host-output/theme-decode-peak
fi
