#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
g++ -std=c++17 -g -O1 -pthread -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer native/host-linux/src/pi_storage.cpp native/host-linux/tests/pi_storage_test.cpp \
  -o host-output/pi-storage-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/pi-storage-test
printf '{"type":"result","suite":"pi-storage","status":"passed"}\n'
