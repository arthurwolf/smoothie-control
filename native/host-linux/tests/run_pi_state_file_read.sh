#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
g++ -std=c++17 -O1 -g -ffunction-sections -fdata-sections -pthread \
  -Icontracts/native/include -Inative/core/include -Inative/core/src \
  -Inative/host-linux -Inative/machine/include -Ifirmware/components/sc_platform/include \
  -Ifirmware/tests/host/include native/host-linux/tests/pi_state_file_read_test.cpp \
  -Wl,--gc-sections -o host-output/pi-state-file-read-test
host-output/pi-state-file-read-test
