#!/usr/bin/env bash
# Compiles and runs the generated host-capability header test. Runs only inside an ni-build remote job on ni-vm:
#   ni-build arm --root "$PWD" --include contracts/native --include tools/targets/tests --out OUT -- bash tools/targets/tests/run.sh
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
g++ -std=c++17 -g -O1 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Icontracts/native/include tools/targets/tests/host_capabilities_test.cpp -o host-output/host-capabilities
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/host-capabilities
