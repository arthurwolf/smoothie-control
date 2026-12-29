#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
flags=(-std=c++17 -g -O1 -pthread -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined
       -fno-omit-frame-pointer -Icontracts/native/include -Inative/core/include)
g++ "${flags[@]}" native/host-linux/tests/pi_probe_prompt_test.cpp -o host-output/pi-probe-prompt-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/pi-probe-prompt-test
g++ "${flags[@]}" -c native/host-linux/src/pi_probe_preferences.cpp -o host-output/pi-probe-preferences.o
g++ "${flags[@]}" host-output/pi-probe-preferences.o native/host-linux/tests/pi_probe_exit_test.cpp \
  native/host-linux/tests/pi_probe_sync_trace.cpp -Wl,--wrap=fsync \
  -o host-output/pi-probe-exit-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/pi-probe-exit-test
g++ "${flags[@]}" host-output/pi-probe-preferences.o \
  native/host-linux/tests/pi_probe_sync_trace.cpp -Wl,--wrap=fsync \
  native/host-linux/tests/pi_probe_preferences_test.cpp -o host-output/pi-probe-preferences-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/pi-probe-preferences-test
