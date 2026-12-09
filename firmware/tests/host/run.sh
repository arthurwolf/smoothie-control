#!/usr/bin/env bash
set -euo pipefail
# Must run inside the installed whole-job remote dispatcher, never locally.
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
if [[ "${1:-all}" == recovery ]]; then exec bash firmware/tests/host/recovery_health.sh; fi
if [[ "${1:-all}" == rescue-client ]]; then exec python3 -B -m unittest firmware.tests.tooling.test_rescue_client; fi
if [[ "${1:-all}" == targets ]]; then exec python3 -B -m unittest firmware.tests.tooling.test_targets firmware.tests.tooling.test_dependency_check firmware.tests.tooling.test_list_targets; fi
if [[ "${1:-all}" == all || "${1:-all}" == sd-select ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/sd_select.test.cpp firmware/components/sc_platform/storage/sd_select.cpp -o host-output/sd-select
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/sd-select
    if [[ "${1:-all}" == sd-select ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == content-files ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/content_files.test.cpp firmware/components/sc_platform/storage/content_files.cpp -o host-output/content-files
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/content-files
    if [[ "${1:-all}" == content-files ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == checked-set ]]; then
    # CheckedSet: verified-source keys per root (plan Task 4.1).
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/checked_set.test.cpp firmware/components/sc_platform/storage/content_files.cpp -lcrypto -o host-output/checked-set
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/checked-set
    if [[ "${1:-all}" == checked-set ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == compile-service ]]; then
    # CompileService + NativeCompilerBackend (plan Task 4.2).
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/compile_service.test.cpp firmware/components/sc_platform/storage/compile_service.cpp firmware/components/sc_platform/storage/native_compiler_backend.cpp firmware/components/sc_platform/storage/content_files.cpp native/core/src/*.cpp -lcrypto -o host-output/compile-service
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/compile-service
    if [[ "${1:-all}" == compile-service ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == pack-loader ]]; then
    # PackLoader: the open-a-screen ladder (plan Task 4.3).
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/pack_loader.test.cpp firmware/components/sc_platform/storage/pack_loader.cpp firmware/components/sc_platform/storage/pack_read_ahead.cpp firmware/components/sc_platform/storage/compile_service.cpp firmware/components/sc_platform/storage/native_compiler_backend.cpp firmware/components/sc_platform/storage/content_files.cpp native/core/src/*.cpp -lcrypto -o host-output/pack-loader
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/pack-loader
    if [[ "${1:-all}" == pack-loader ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == screen-source ]]; then
    # ScreenSource: the runtime opening screens through packs, placeholder/error screens, live reload (plan Task 4.6).
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/screen_source.test.cpp firmware/components/sc_platform/storage/screen_source.cpp firmware/components/sc_platform/storage/pack_loader.cpp firmware/components/sc_platform/storage/pack_read_ahead.cpp firmware/components/sc_platform/storage/compile_service.cpp firmware/components/sc_platform/storage/native_compiler_backend.cpp firmware/components/sc_platform/storage/content_files.cpp native/core/src/*.cpp -lcrypto -o host-output/screen-source
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/screen-source
    if [[ "${1:-all}" == screen-source ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == background-checker ]]; then
    # BackgroundChecker: idle quick/deep passes and sweeping (plan Task 4.5).
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/background_checker.test.cpp firmware/components/sc_platform/storage/background_checker.cpp firmware/components/sc_platform/storage/compile_service.cpp firmware/components/sc_platform/storage/native_compiler_backend.cpp firmware/components/sc_platform/storage/content_files.cpp native/core/src/*.cpp -lcrypto -o host-output/background-checker
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/background-checker
    if [[ "${1:-all}" == background-checker ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == mtp ]]; then
    # MTP responder over ContentFiles (plan Task 7.2).
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/mtp_responder.test.cpp firmware/components/sc_platform/storage/mtp_responder.cpp firmware/components/sc_platform/storage/content_files.cpp -o host-output/mtp
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/mtp
    if [[ "${1:-all}" == mtp ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == catalogue ]]; then
    # Interfaces as plain folders + v2 selection (plan Task 1.4).
    mkdir -p host-output
    findmnt --mountpoint /data >/dev/null
    catalogue_tmp=$(mktemp -d /data/smoothie-control-interface-catalogue.XXXXXXXX)
    touch "$catalogue_tmp/.scratch-reaper"
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/interface_catalogue.test.cpp firmware/components/sc_platform/storage/interface_folders.cpp firmware/components/sc_platform/storage/screen_edit.cpp firmware/components/sc_platform/storage/content_files.cpp native/core/src/*.cpp -o host-output/interface-catalogue
    TMPDIR="$catalogue_tmp" ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/interface-catalogue
    # Interfaces uploaded as plain folders over the serial sd-import protocol (plan Task 1.7).
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/folder_import.test.cpp firmware/components/sc_platform/update/content.cpp firmware/components/sc_platform/storage/interface_folders.cpp firmware/components/sc_platform/storage/content_files.cpp native/core/src/*.cpp -o host-output/folder-import
    TMPDIR="$catalogue_tmp" ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/folder-import
    if [[ "${1:-all}" == catalogue ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == sd-writes ]]; then
    # Single-writer guard: only ContentFiles may write SD / interface flash (plan section 3.3).
    python3 -B -m unittest firmware.tests.tooling.test_check_sd_writes
    if [[ "${1:-all}" == sd-writes ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == volume ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_INTERFACE_CATALOGUE_TESTS -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/volume.test.cpp firmware/components/sc_platform/storage/volume.cpp firmware/components/sc_platform/storage/content_files.cpp firmware/components/sc_platform/storage/builtin_demo.cpp firmware/components/sc_platform/storage/screen_edit.cpp native/core/src/*.cpp -lcrypto -o host-output/volume
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/volume
    if [[ "${1:-all}" == volume ]]; then exit; fi
fi
if [[ "${1:-all}" == target-job ]]; then
    mkdir -p host-output
    TMPDIR="$PWD/host-output" python3 -B -m unittest firmware.tests.tooling.test_target_job
    exit
fi
if [[ "${1:-all}" == folder-import-client || "${1:-all}" == folder-import-command ]]; then
    mkdir -p host-output
    touch host-output/.scratch-reaper
    test_module=firmware.tests.tooling.test_sd_import_client
    if [[ "$1" == folder-import-command ]]; then test_module+=.ImportCommandTest; fi
    SC_VALIDATION_SCRATCH="$PWD/host-output" python3 -B -m unittest "$test_module"
    exit
fi
if [[ "${1:-all}" == emulated-sd ]]; then
    mkdir -p host-output
    touch host-output/.scratch-reaper
    SC_VALIDATION_SCRATCH="$PWD/host-output" python3 -B -m unittest firmware.tests.tooling.test_emulated_sd_host
    exit
fi
if [[ "${1:-all}" == import-worker-syntax ]]; then
    mkdir -p host-output
    touch host-output/.scratch-reaper
    /usr/bin/g++ -std=c++17 -fsyntax-only -Wall -Wextra -Wno-misleading-indentation -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/folder_import.test.cpp
    exit
fi
if [[ "${1:-all}" == font-import ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/sd_font_import.test.cpp -o host-output/sd-font-import
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/sd-font-import
    exit
fi
if [[ "${1:-all}" == font-files ]]; then
    mkdir -p host-output/fonts host-output/font-card
    font_source=$(find /data/smoothie-control-esp32-validation-deps-20261013/managed-components-cache -path '*/lvgl__lvgl_*/src/font' -type d -print -quit)
    test -n "$font_source"
    python3 firmware/tools/generate_sd_fonts.py --lvgl-fonts "$font_source" --symbol-font /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf --out host-output/fonts
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/sd_font_files.test.cpp firmware/components/sc_platform/storage/sd_font_files.cpp firmware/components/sc_platform/storage/content_files.cpp -lcrypto -o host-output/sd-font-files
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/sd-font-files host-output/font-card host-output/fonts
    exit
fi
if [[ "${1:-all}" == browser-catalogue ]]; then
    test ! -e node_modules
    mkdir -p node_modules/@smoothie-control
    ln -s ../../packages/contracts node_modules/@smoothie-control/contracts
    ln -s ../../packages/core node_modules/@smoothie-control/core
    trap 'rm -f node_modules/@smoothie-control/contracts node_modules/@smoothie-control/core; rmdir node_modules/@smoothie-control node_modules' EXIT
    /home/arthur/.bun/bin/bun test packages/browser-platform/src/test/186-sd-interface-catalogue-unit.test.ts
    /home/arthur/.bun/bin/bun /home/arthur/.bun/install/cache/typescript@6.0.3@@@1/bin/tsc --noEmit --ignoreConfig --target ES2022 --module ESNext --moduleResolution Bundler --strict --noUncheckedIndexedAccess --isolatedModules --verbatimModuleSyntax --allowImportingTsExtensions --lib ES2022,DOM,DOM.Iterable packages/browser-platform/src/content/interface_catalogue.ts
    exit
fi
if [[ "${1:-all}" == font-validation ]]; then
    mkdir -p host-output/fonts
    font_source=$(find /data/smoothie-control-esp32-validation-deps-20261013/managed-components-cache -path '*/lvgl__lvgl_*/src/font' -type d -print -quit)
    test -n "$font_source"
    python3 firmware/tools/generate_sd_fonts.py --lvgl-fonts "$font_source" --symbol-font /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf --out host-output/fonts
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/sd_font_validation.test.cpp -o host-output/sd-font-validation
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/sd-font-validation host-output/fonts
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/font_decoder_fakes -Ifirmware/components/sc_platform/display -Ifirmware/components/sc_platform/include firmware/tests/host/sd_font_decoder.test.cpp -o host-output/sd-font-decoder
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/sd-font-decoder host-output/fonts
    exit
fi
if [[ "${1:-all}" == font-staging ]]; then
    mkdir -p host-output
    touch host-output/.scratch-reaper
    SC_VALIDATION_SCRATCH="$PWD/host-output" python3 -B -m unittest firmware.tests.tooling.test_shared_screen_staging firmware.tests.tooling.test_audit_sd_links
    exit
fi
if [[ "${1:-all}" == all || "${1:-all}" == import-controller ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/import_controller.test.cpp -lcrypto -o host-output/import-controller
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/import-controller
    if [[ "${1:-all}" == import-controller ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == http-file ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/http_file.test.cpp -o host-output/http-file
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/http-file
    if [[ "${1:-all}" == http-file ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == sd-shell ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/sd_shell.test.cpp firmware/components/sc_platform/storage/content_files.cpp -o host-output/sd-shell
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/sd-shell
    if [[ "${1:-all}" == sd-shell ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == import-wire ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/import_wire.test.cpp -o host-output/import-wire
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/import-wire
    if [[ "${1:-all}" == import-wire ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == import-fingerprint ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/import_fingerprint.test.cpp -lcrypto -o host-output/import-fingerprint
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/import-fingerprint
    if [[ "${1:-all}" == import-fingerprint ]]; then exit; fi
fi
run_settings_core() {
    python3 -B -m unittest firmware.tests.tooling.test_diagnostic_configuration
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src -ffunction-sections -fdata-sections -Wl,--gc-sections firmware/tests/host/settings.test.cpp firmware/components/sc_platform/storage/settings.cpp firmware/components/sc_platform/system/wifi_preferences.cpp firmware/components/sc_platform/storage/gesture_preferences.cpp firmware/components/sc_platform/system/configuration.cpp native/core/src/content.cpp native/core/src/gesture_configuration.cpp -lcrypto -o host-output/settings
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/settings
}
if [[ "${1:-all}" == settings-core ]]; then
    mkdir -p host-output
    run_settings_core
    exit
fi
if [[ "${1:-all}" == debug ]]; then exec bash firmware/tests/host/debug.sh; fi
run_boot_trace() {
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -DESP_PLATFORM -DCONFIG_SC_DEBUG_USB=1 -DCONFIG_SC_BOARD_EMULATED=0 -DCONFIG_SC_DIAG_ROUND_STORAGE_STACK=1 -DCONFIG_IDF_TARGET_ARCH_XTENSA=0 -Ifirmware/tests/host/boot_trace_fakes -Ifirmware/components/sc_platform/include firmware/tests/host/boot_trace.test.cpp firmware/components/sc_platform/system/boot_trace.cpp -o host-output/boot-trace
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/boot-trace
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/boot-trace open
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/boot-trace commit
}
if [[ "${1:-all}" == boot-trace ]]; then
mkdir -p host-output
run_boot_trace
exit
fi
mkdir -p host-output
python3 firmware/tests/host/crowpanel_memory_budget.test.py
# The sanitizer test programs are large and only their logs matter; the dispatcher caps what a job may return.
trap 'rm -rf host-output' EXIT
/usr/bin/g++ --version | head -1
case "${1:-all}" in all|profiles|executor|interactions|transport|display|inputs|entry|settings|online|latency|interfaces|themeprobe|builtin-demo) ;; *) exit 64 ;; esac
if [[ "${1:-all}" == all || "${1:-all}" == transport ]]; then
python3 firmware/tools/prepare_host_sdk.py
fi
if [[ "${1:-all}" == all ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/platform_primitives.test.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/platform-primitives
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/platform-primitives

# Scan-out arithmetic and interrupt-side counters of the CrowPanel RGB panel.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/rgb_scanout.test.cpp -o host-output/rgb-scanout
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/rgb-scanout
fi


if [[ "${1:-all}" == all || "${1:-all}" == builtin-demo ]]; then
# Same immutable demo bytes used by the firmware and web host, no mounted SD, plus the round-360 packs of every demo
# screen and the system screens (plan Task 4.4), compiled by sc-compile exactly as the firmware's CMake does.
mkdir -p host-output
sc_compiler_sources=$(sed -n 's/^set(SC_COMPILER_SOURCES \(.*\))$/\1/p;s/^set(SC_GENERATED_REGISTRY_SOURCES \(.*\))$/\1/p' native/core/CMakeLists.txt | tr ' ' '\n' | sed 's|^|native/core/|')
# shellcheck disable=SC2086 # one source path per word
/usr/bin/g++ -std=c++17 -O1 -ffp-contract=off -Icontracts/native/include -Inative/core/include -Inative/core/src '-DSC_BOARD_TARGETS="round-360"' tools/screen-compiler/main.cpp $sc_compiler_sources -o host-output/sc-compile
python3 firmware/tools/embed_demo.py demos/3d-printer host-output/builtin_demo.generated.hpp --compiler host-output/sc-compile --target round-360
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DSC_EMBEDDED_DEMO=1 -Ihost-output -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/builtin_demo.test.cpp firmware/components/sc_platform/storage/volume.cpp firmware/components/sc_platform/storage/content_files.cpp firmware/components/sc_platform/storage/builtin_demo.cpp firmware/components/sc_platform/storage/builtin_content.cpp native/core/src/*.cpp -lcrypto -o host-output/builtin-demo
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/builtin-demo
if [[ "${1:-all}" == builtin-demo ]]; then exit; fi

# The complete host suite includes the same storage gate as the debug suite.
bash firmware/tests/host/interface_flash.sh

# Existing canonical conformance and activation/rollback/cancellation cases.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Wpedantic -Wno-misleading-indentation -fsanitize=address,undefined -fno-omit-frame-pointer -Icontracts/native/include -Inative/core/include -Inative/core/src native/core/src/*.cpp native/core/qualification/conformance.cpp native/core/qualification/runtime_cases.cpp native/core/qualification/limits_cases.cpp native/core/qualification/component_cases.cpp native/core/qualification/trace.cpp native/core/qualification/change_trigger_cases.cpp native/core/qualification/adaptive_variant_cases.cpp native/core/qualification/prefetch_cases.cpp native/core/qualification/scene_cache_cases.cpp native/core/qualification/gesture_cases.cpp native/core/qualification/screen_customization_cases.cpp native/core/qualification/package_metadata_cases.cpp native/core/qualification/frame_cases.cpp native/core/qualification/registry_binary_cases.cpp native/core/qualification/screen_pack_cases.cpp native/core/qualification/screen_compiler_cases.cpp -o host-output/core-conformance
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/core-conformance "$PWD"

# OTA state transitions against an explicit SDK flash double, real SHA256.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Ifirmware/recovery/include -Icontracts/native/include firmware/tests/host/firmware_update.test.cpp firmware/components/sc_platform/update/firmware.cpp firmware/components/sc_platform/update/system_files.cpp firmware/components/sc_platform/storage/content_files.cpp -lcrypto -o host-output/firmware-update
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-update
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -DCONFIG_SC_FIRMWARE_RECEIVE=0 -DCONFIG_SC_FIRMWARE_ACTIVATE=0 -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Ifirmware/recovery/include -Icontracts/native/include firmware/tests/host/firmware_update.test.cpp firmware/components/sc_platform/update/firmware.cpp firmware/components/sc_platform/update/system_files.cpp firmware/components/sc_platform/storage/content_files.cpp -lcrypto -o host-output/firmware-disabled
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-disabled

# Actual publisher-signature verification with ephemeral test-only RSA keys.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/firmware_trust.test.cpp firmware/components/sc_platform/update/trust.cpp -lcrypto -o host-output/firmware-trust
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/firmware-trust

/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/authorization.test.cpp -o host-output/authorization
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/authorization

# Header-only screen-change latency units: theme read ledger, the screen-change
# trace and the console input origin list.



# Use the actual pinned ESP-IDF URL parser, not a host parser double.
sdk_http_parser=/data/smoothie-control-esp32-validation-deps-20261013/dependencies/esp-idf-v5.5.2/components/http_parser
test -f "$sdk_http_parser/http_parser.c"
/usr/bin/gcc -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -I"$sdk_http_parser" -c "$sdk_http_parser/http_parser.c" -o host-output/http-parser.o
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -I"$sdk_http_parser" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/endpoints.test.cpp firmware/components/sc_platform/transport/endpoint.cpp host-output/http-parser.o -o host-output/endpoints
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/endpoints



fi

if [[ "${1:-all}" == all || "${1:-all}" == profiles ]]; then
for profile in UNCONFIGURED ORIGINAL_TOUCH 185B CROWPANEL_ADVANCE_50 349_BAR 241_AMOLED; do
    flags=()
    if [[ "$profile" == CROWPANEL_ADVANCE_50 ]]; then
        flags+=("-DCONFIG_SC_BOARD_CROWPANEL_ADVANCE_50=1")
    elif [[ "$profile" != UNCONFIGURED ]]; then
        flags+=("-DCONFIG_SC_BOARD_WS_$profile=1")
    fi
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
# Diagnostic catalogue trace, using bounded NVS doubles and the production code.
if [[ "${1:-all}" == all ]]; then
run_boot_trace
fi
# Wi-Fi settings, network and online services (independent of the native core link set).
if [[ "${1:-all}" == all || "${1:-all}" == settings ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/wifi_startup_retry.test.cpp -o host-output/wifi-startup-retry
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/wifi-startup-retry
run_settings_core
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/network.test.cpp firmware/components/sc_platform/transport/network.cpp -o host-output/network
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 timeout --kill-after=5s 60s host-output/network
# Wi-Fi settings store, bounded HTTP GET, internet probe and live-data poller.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/settings_store.test.cpp firmware/components/sc_platform/system/settings_store.cpp -o host-output/settings-store
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/settings-store
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/wifi_preferences.test.cpp firmware/components/sc_platform/system/wifi_preferences.cpp -o host-output/wifi-preferences
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/wifi-preferences
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/network_time.test.cpp firmware/components/sc_platform/transport/network_time.cpp -o host-output/network-time
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/network-time
fi
if [[ "${1:-all}" == all || "${1:-all}" == settings || "${1:-all}" == online ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/online.test.cpp firmware/components/sc_platform/transport/online.cpp firmware/components/sc_platform/transport/http_get.cpp firmware/components/sc_platform/transport/network.cpp -o host-output/online
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/online
fi
if [[ "${1:-all}" == all || "${1:-all}" == display ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Wl,--gc-sections -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/display.test.cpp firmware/components/sc_platform/display/panel.cpp firmware/components/sc_platform/display/present.cpp firmware/components/sc_platform/display/editor.cpp firmware/components/sc_platform/display/dialog.cpp firmware/components/sc_platform/display/entry_model.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/display
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/display
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -fno-access-control -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Wl,--gc-sections -DSC_TEST_DIRECT_CAPTURE=1 -DCONFIG_SC_DEBUG_USB=1 -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/display.test.cpp firmware/components/sc_platform/display/panel.cpp firmware/components/sc_platform/display/present.cpp firmware/components/sc_platform/display/editor.cpp firmware/components/sc_platform/display/dialog.cpp firmware/components/sc_platform/display/entry_model.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/display-direct-capture
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/display-direct-capture
# Text breaking, theme palette and canvas geometry shared by the LVGL painter (header-only, no LVGL needed).
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/render_pure.test.cpp -o host-output/render-pure
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/render-pure
fi

if [[ "${1:-all}" == all || "${1:-all}" == inputs ]]; then
control_profile_objects=()
for board in round bar small large; do
    case "$board" in
        round) profile=SC_BOARD_WS_ORIGINAL_TOUCH ;;
        bar) profile=SC_BOARD_WS_349_BAR ;;
        small) profile=SC_BOARD_WS_241_AMOLED ;;
        large) profile=SC_BOARD_CROWPANEL_ADVANCE_50 ;;
    esac
    output="host-output/control-profile-$board.o"
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include "-DCONFIG_$profile=1" "-Dselected_profile=stock_$board" "-Dvalidate_profile=validate_stock_$board" -c firmware/components/sc_platform/board/profiles.cpp -o "$output"
    control_profile_objects+=("$output")
done
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include firmware/tests/host/inputs.test.cpp firmware/components/sc_platform/input/inputs.cpp firmware/components/sc_platform/input/button_edges.cpp -Inative/core/src -ffunction-sections -fdata-sections -Wl,--gc-sections firmware/components/sc_platform/system/configuration.cpp native/core/src/content.cpp native/core/src/gesture_configuration.cpp "${control_profile_objects[@]}" -o host-output/inputs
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
    for latency_unit in theme_read_ledger screen_change_trace console_input_origins memory_placement wake_schedule axs15231b_report; do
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
bash firmware/tests/host/interface_trial.sh
fi

if [[ "${1:-all}" == themeprobe ]]; then
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Wno-misleading-indentation -Icontracts/native/include -Inative/core/include -Inative/core/src firmware/tests/host/theme_decode_peak.test.cpp native/core/src/*.cpp -o host-output/theme-decode-peak
    host-output/theme-decode-peak
fi
