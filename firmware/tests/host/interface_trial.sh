#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
mkdir -p host-output
/usr/bin/g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/components/sc_platform/include -Icontracts/native/include firmware/tests/host/interface_trial.test.cpp -o host-output/interface-trial
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/interface-trial
rm -f host-output/interface-trial
