#!/usr/bin/env bash
# Cross-builds the Linux host harness (LVGL + ESP32 renderer + engine) and the display/input/transport tests for aarch64
# with the pinned Arm GNU toolchain on ni-vm. Runs only inside an ni-build remote job; does not execute the result.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
TC=${SC_AARCH64_TOOLCHAIN:-/data/smoothie-control-pi-cache/arm-gnu-toolchain-11.3.rel1-x86_64-aarch64-none-linux-gnu}
test -x $TC/bin/aarch64-none-linux-gnu-g++ || { echo "aarch64 toolchain missing at $TC" >&2; exit 65; }
export CC=$TC/bin/aarch64-none-linux-gnu-gcc CXX=$TC/bin/aarch64-none-linux-gnu-g++ SAN= CROSS=1
bash native/host-linux/build.sh
mkdir -p host-output
for t in serial_transport_test network_transport_test display_input_test; do
  case $t in serial_transport_test) s="native/host-linux/transport/serial_transport.cpp";; network_transport_test) s="native/host-linux/transport/network_transport.cpp native/host-linux/transport/smoothieware_v2_staging.cpp native/core/src/sha256.cpp -Inative/core/include";;
             *) s="native/host-linux/display/drm_display.cpp native/host-linux/input/evdev_input.cpp native/host-linux/input/keyboard_input.cpp";; esac
  $CXX -std=c++17 -O2 -Wall -Wextra -pthread -Icontracts/native/include $s native/host-linux/tests/$t.cpp -o host-output/aarch64-$t
done
for f in host-output/frame_dump host-output/aarch64-*; do file "$f" | cut -c1-140; done | tee host-output/elf.txt
! grep -v 'ARM aarch64' host-output/elf.txt | grep -q ELF
