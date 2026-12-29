#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -pthread \
  -Icontracts/native/include -Inative/core/include -Inative/core/src -Inative/machine/include -Inative/machine/src \
  native/core/src/*.cpp native/machine/src/*.cpp native/machine/src/protocol/*.cpp native/host-linux/transport/serial_transport.cpp \
  native/host-linux/transport/network_transport.cpp native/host-linux/src/machine_profile.cpp \
  native/host-linux/tests/machine_profile_stop_test.cpp -o host-output/machine-profile-stop-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/machine-profile-stop-test
