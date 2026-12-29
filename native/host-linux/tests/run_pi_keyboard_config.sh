#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
${CXX:-g++} -std=c++17 -O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer -Icontracts/native/include native/host-linux/src/pi_keyboard_config.cpp \
  native/host-linux/tests/pi_keyboard_config_test.cpp -o host-output/pi-keyboard-config-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/pi-keyboard-config-test
