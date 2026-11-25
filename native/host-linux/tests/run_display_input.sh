#!/usr/bin/env bash
# DRM pixel/mode helpers and evdev translator unit tests (hardware paths are not exercisable on ni-vm).
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
CXX=${CXX:-g++}
$CXX -std=c++17 -g -O1 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer \
  native/host-linux/display/drm_display.cpp native/host-linux/input/evdev_input.cpp native/host-linux/input/keyboard_input.cpp -Icontracts/native/include native/host-linux/tests/display_input_test.cpp -o host-output/display-input-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/display-input-test
