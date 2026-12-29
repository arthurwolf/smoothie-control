#!/usr/bin/env bash
# Cross-builds the Linux host harness (LVGL + ESP32 renderer + engine) and the display/input/transport tests for aarch64
# with the pinned Arm GNU toolchain on ni-vm. Runs only inside an ni-build remote job; does not execute the result.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
TC=${SC_AARCH64_TOOLCHAIN:-/data/smoothie-control-pi-cache/arm-gnu-toolchain-11.3.rel1-x86_64-aarch64-none-linux-gnu}
test -x $TC/bin/aarch64-none-linux-gnu-g++ || { echo "aarch64 toolchain missing at $TC" >&2; exit 65; }
export CC=$TC/bin/aarch64-none-linux-gnu-gcc CXX=$TC/bin/aarch64-none-linux-gnu-g++ SAN= CROSS=1
bash native/host-linux/build.sh
compiler_flags=()
if [ -n "${SC_PI_COMPILER_EMULATOR:-}" ]; then
  compiler_flags+=(-wrapper "$SC_PI_COMPILER_EMULATOR,-cpu,max")
fi
mkdir -p host-output
favorites_objects=()
for source in native/core/src/*.cpp native/host-linux/src/{pi_favorites,pi_gestures}.cpp \
    firmware/components/sc_platform/storage/{favorite_editor,gesture_editor,preference_targets,interface_folders,content_files}.cpp; do
  favorites_objects+=("host-output/cpp/${source//\//_}.o")
done
"$CXX" "${compiler_flags[@]}" -std=c++17 -O2 -pthread -Inative/host-linux \
  -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include \
  -Icontracts/native/include -Inative/core/include -Inative/core/src \
  native/host-linux/tests/pi_favorites_test.cpp "${favorites_objects[@]}" -o host-output/aarch64-pi_favorites_test
"$CXX" "${compiler_flags[@]}" -std=c++17 -O2 -pthread -Inative/host-linux \
  -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include \
  -Icontracts/native/include -Inative/core/include -Inative/core/src \
  native/host-linux/tests/pi_pack_install_test.cpp host-output/cpp/native_host-linux_src_pi_pack_install.cpp.o \
  "${favorites_objects[@]}" -o host-output/aarch64-pi_pack_install_test
for t in serial_transport_test network_transport_test display_input_test read_only_machine_access_test pi_settings_record_test pi_program_record_test; do
  case $t in serial_transport_test) s="native/host-linux/transport/serial_transport.cpp";; network_transport_test) s="native/host-linux/transport/network_transport.cpp native/host-linux/transport/smoothieware_v2_staging.cpp native/core/src/sha256.cpp -Inative/core/include";;
             read_only_machine_access_test|pi_settings_record_test) s="";;
             pi_program_record_test) s="-DSC_TEST_PROGRAM_SYNC -Wl,--wrap=fsync";;
             display_input_test) s="native/host-linux/display/drm_display.cpp native/host-linux/input/evdev_input.cpp native/host-linux/input/keyboard_input.cpp";; esac
  $CXX "${compiler_flags[@]}" -std=c++17 -O2 -Wall -Wextra -pthread -Icontracts/native/include $s native/host-linux/tests/$t.cpp -o host-output/aarch64-$t
done
for f in host-output/frame_dump host-output/aarch64-*; do
  LC_ALL=C readelf -h "$f" | awk '/Machine:.*AArch64/ { found=1 } END { exit !found }' || exit 1
  file "$f" | cut -c1-140
done | tee host-output/elf.txt
