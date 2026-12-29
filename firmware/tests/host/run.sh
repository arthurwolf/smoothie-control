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
if [[ "${1:-all}" == all || "${1:-all}" == screen-packs || "${1:-all}" == storage || "${1:-all}" == storage-embedded || "${1:-all}" == content-files ]]; then
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -DSC_TEST_RENAME_FAILURES -Wl,--wrap=rename firmware/tests/host/content_files.test.cpp firmware/components/sc_platform/storage/content_files.cpp -lcrypto -o host-output/content-files
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/content-files
    if [[ "${1:-all}" == content-files ]]; then exit; fi
fi
if [[ "${1:-all}" == all || "${1:-all}" == screen-packs || "${1:-all}" == storage || "${1:-all}" == storage-embedded || "${1:-all}" == checked-set ]]; then
    # CheckedSet: verified-source keys per root (plan Task 4.1).
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/checked_set.test.cpp firmware/components/sc_platform/storage/content_files.cpp -lcrypto -o host-output/checked-set
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/checked-set
    if [[ "${1:-all}" == checked-set ]]; then exit; fi
fi
# Build the embedded demo with the pack tests in a full run. Make can then
# share the sanitized core objects while keeping the standalone compiler separate.
build_demo_tests() {
    local zlib_dir
    local -a demo_zlib
    # The remote Ubuntu image may have only the zlib runtime. Extract the pinned
    # development package inside this job without installing anything on the host.
    demo_zlib=(-lz)
    if [[ ! -f /usr/include/zlib.h ]]; then
        zlib_dir=$(mktemp -d "$PWD/../demo-zlib.XXXXXXXX")
        curl -fsSL --retry 2 https://archive.ubuntu.com/ubuntu/pool/main/z/zlib/zlib1g-dev_1.3.dfsg+really1.3.1-1ubuntu3.2_amd64.deb -o "$zlib_dir/dev.deb"
        echo "2e4663ab8d018aff8351ee949e53971911b2aca3491eefde61e82111ee83cbc3  $zlib_dir/dev.deb" | sha256sum -c -
        dpkg-deb -x "$zlib_dir/dev.deb" "$zlib_dir"
        demo_zlib=(-I"$zlib_dir/usr/include" "$zlib_dir/usr/lib/x86_64-linux-gnu/libz.a")
    fi
    make -s -j6 -f firmware/tests/host/screen_packs.mk "DEMO_ZLIB=${demo_zlib[*]}" host-output/builtin-demo "$@"
}
case "${1:-all}" in
    all|storage|storage-embedded|screen-packs|catalogue|compile-service|pack-loader|screen-source|background-checker|storage-benchmark)
        tests=()
        case "${1:-all}" in
            all|storage|storage-embedded|screen-packs)
                tests=(host-output/compile-service host-output/pack-loader host-output/screen-source host-output/background-checker) ;;
            catalogue) ;;
            *) tests=("host-output/$1") ;;
        esac
        case "${1:-all}" in
            all|storage|storage-embedded|catalogue) tests+=(host-output/interface-catalogue host-output/folder-import host-output/preference-targets) ;;
        esac
        if [[ "${1:-all}" == all || "${1:-all}" == storage-embedded ]]; then
            build_demo_tests "${tests[@]}"
            if [[ "${1:-all}" == storage-embedded ]]; then tests+=(host-output/builtin-demo); fi
        else
            make -s -j6 -f firmware/tests/host/screen_packs.mk "${tests[@]}"
        fi
        findmnt --mountpoint /data >/dev/null
        card_tmp=$(mktemp -d /data/smoothie-control-card-tests.XXXXXXXX)
        touch "$card_tmp/.scratch-reaper"
        if [[ "${1:-all}" == storage-embedded ]]; then
            SC_VALIDATION_SCRATCH="$card_tmp" TMPDIR="$card_tmp" python3 -B -m unittest -v \
                firmware.tests.tooling.test_embedded_shared_screens firmware.tests.tooling.test_embedded_console
        fi
        for executable in "${tests[@]}"; do
            if [[ "$executable" == host-output/storage-benchmark ]]; then
                "$executable" --scratch "$card_tmp"
            else
                TMPDIR="$card_tmp" ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$executable"
            fi
        done
        # The temporary test roots should already be gone. An unexpected file
        # keeps the marked directory available for diagnosis.
        if [[ -z $(find "$card_tmp" -mindepth 1 -maxdepth 1 ! -name .scratch-reaper -print -quit) ]]; then
            rm -- "$card_tmp/.scratch-reaper"
            rmdir -- "$card_tmp"
        fi
        # Combined qualification returns the sanitizer results in stdout.
        case "${1:-all}" in
            all|storage|storage-embedded|screen-packs|storage-benchmark) rm -- "${tests[@]}" ;;
        esac
        if [[ "${1:-all}" != all ]]; then exit 0; fi
        ;;
esac

if [[ "${1:-all}" == all || "${1:-all}" == mtp ]]; then
    # MTP responder over ContentFiles (plan Task 7.2).
    mkdir -p host-output
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/mtp_responder.test.cpp firmware/components/sc_platform/storage/mtp_responder.cpp firmware/components/sc_platform/storage/content_files.cpp -lcrypto -o host-output/mtp
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/mtp
    if [[ "${1:-all}" == mtp ]]; then exit; fi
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
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/emulated_overlay.test.cpp -o host-output/emulated-overlay
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/emulated-overlay
    SC_VALIDATION_SCRATCH="$PWD/host-output" python3 -B -m unittest firmware.tests.tooling.test_emulated_sd_host firmware.tests.tooling.test_pack_emulated_content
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
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/sd_shell.test.cpp firmware/components/sc_platform/storage/content_files.cpp -lcrypto -o host-output/sd-shell
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/sd-shell
    SC_VALIDATION_SCRATCH="$PWD/host-output" python3 -B -m unittest firmware.tests.tooling.test_sd_shell_status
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
run_settings_store() {
    mkdir -p host-output
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/settings_store.test.cpp firmware/components/sc_platform/system/settings_store.cpp -o host-output/settings-store
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/settings-store
}
if [[ "${1:-all}" == settings-store ]]; then
    run_settings_store
    exit
fi
run_settings_core() {
    python3 -B -m unittest firmware.tests.tooling.test_diagnostic_configuration
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src -ffunction-sections -fdata-sections -Wl,--gc-sections firmware/tests/host/settings.test.cpp firmware/components/sc_platform/storage/settings.cpp firmware/components/sc_platform/system/wifi_preferences.cpp firmware/components/sc_platform/storage/gesture_preferences.cpp firmware/components/sc_platform/storage/favorite_editor.cpp firmware/components/sc_platform/storage/gesture_editor.cpp firmware/components/sc_platform/system/configuration.cpp native/core/src/content.cpp native/core/src/gesture_configuration.cpp -lcrypto -o host-output/settings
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
case "${1:-all}" in all|profiles|executor|executor-stress|interactions|transport|display|inputs|entry|settings|online|latency|interfaces|themeprobe|builtin-demo) ;; *) exit 64 ;; esac
if [[ "${1:-all}" == all || "${1:-all}" == transport ]]; then
python3 firmware/tools/prepare_host_sdk.py
fi
if [[ "${1:-all}" == all || "${1:-all}" == executor || "${1:-all}" == executor-stress ]]; then
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/platform_primitives.test.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/platform-primitives
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/platform-primitives

fi
if [[ "${1:-all}" == all ]]; then
# Scan-out arithmetic and interrupt-side counters of the CrowPanel RGB panel.
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include firmware/tests/host/rgb_scanout.test.cpp -o host-output/rgb-scanout
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/rgb-scanout
fi


if [[ "${1:-all}" == all || "${1:-all}" == builtin-demo ]]; then
if [[ "${1:-all}" == builtin-demo ]]; then build_demo_tests; fi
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
for profile in UNCONFIGURED ORIGINAL_TOUCH 185B CROWPANEL_ADVANCE_50 349_BAR 349_BAR_V2 241_AMOLED; do
    flags=()
    if [[ "$profile" == CROWPANEL_ADVANCE_50 ]]; then
        flags+=("-DCONFIG_SC_BOARD_CROWPANEL_ADVANCE_50=1")
    elif [[ "$profile" == 349_BAR_V2 ]]; then
        flags+=("-DCONFIG_SC_BOARD_WS_349_BAR=1" "-DCONFIG_SC_BAR_REVISION_2=1")
    elif [[ "$profile" != UNCONFIGURED ]]; then
        flags+=("-DCONFIG_SC_BOARD_WS_$profile=1")
    fi
    /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread -fsanitize=address,undefined -fno-omit-frame-pointer "${flags[@]}" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/board_profiles.test.cpp firmware/components/sc_platform/board/profiles.cpp -o "host-output/profile-$profile"
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "host-output/profile-$profile"
done

fi

if [[ "${1:-all}" == all || "${1:-all}" == executor || "${1:-all}" == executor-stress ]]; then
    for suite in executor executor_optional; do
        /usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread \
            -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -DCONFIG_SC_EXTERNAL_WORKER_STACKS=1 \
            -Ifirmware/components/sc_platform/include -Icontracts/native/include "firmware/tests/host/$suite.test.cpp" \
            firmware/components/sc_platform/system/executor.cpp firmware/components/sc_platform/system/allocation.cpp \
            -o "host-output/$suite"
        args=()
        if [[ "${1:-all}" == executor-stress && "$suite" == executor ]]; then args=(--idle-stress); fi
        ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "host-output/$suite" "${args[@]}"
    done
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
run_settings_store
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
