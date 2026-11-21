#!/usr/bin/env bash
# Linux transport contract tests with sanitizers. Runs only inside an ni-build remote job:
#   ni-build arm --root "$PWD" --include contracts/native --include native/host-linux --out OUT -- bash native/host-linux/tests/run_transports.sh
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
g++ -std=c++17 -g -O1 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Icontracts/native/include \
  native/host-linux/transport/serial_transport.cpp native/host-linux/tests/serial_transport_test.cpp -o host-output/serial-transport-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/serial-transport-test
g++ -std=c++17 -g -O1 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -pthread -Icontracts/native/include \
  native/host-linux/transport/network_transport.cpp native/host-linux/tests/network_transport_test.cpp -o host-output/network-transport-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/network-transport-test
core=(native/core/src/*.cpp)
g++ -std=c++17 -g -O1 -fno-rtti -fsanitize=address,undefined -fno-omit-frame-pointer -pthread -Icontracts/native/include -Inative/machine/include -Inative/machine/src -Inative/core/include -Inative/core/src \
  native/machine/src/*.cpp native/machine/src/protocol/*.cpp "${core[@]}" native/host-linux/transport/serial_transport.cpp native/host-linux/tests/machine_replay_test.cpp -o host-output/machine-replay-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/machine-replay-test
