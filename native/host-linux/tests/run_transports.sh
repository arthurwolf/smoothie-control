#!/usr/bin/env bash
# Linux transport contract tests with sanitizers. Runs only inside an ni-build remote job:
#   ni-build arm --root "$PWD" --include contracts/native --include native/host-linux --include native/core --include native/machine --out OUT -- bash native/host-linux/tests/run_transports.sh
set -euo pipefail
if (( $# != 0 )) && { (( $# != 2 )) || [[ -n "${SC_TEST_V2_FIRMWARE_PORT:-}" ]]; }; then
  echo 'Use either run_transports.sh SUPERVISOR V2_FIRMWARE for disposable storage or SC_TEST_V2_FIRMWARE_PORT for port-only tests.' >&2
  exit 64
fi
if (( $# == 2 )); then
  for program in "$@"; do
    [[ -f "$program" && -x "$program" ]] || { echo "Missing fixture executable: $program" >&2; exit 64; }
  done
fi
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
mkdir -p host-output
TMPDIR="$PWD/host-output" python3 -B native/host-linux/tests/test_v2_panel_publication.py
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -Icontracts/native/include \
  native/host-linux/tests/read_only_machine_access_test.cpp -o host-output/read-only-machine-access-test
host-output/read-only-machine-access-test
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -Icontracts/native/include \
  native/host-linux/tests/reviewed_program_file_test.cpp -o host-output/reviewed-program-file-test
host-output/reviewed-program-file-test
g++ -std=c++17 -g -O1 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Icontracts/native/include \
  native/host-linux/transport/serial_transport.cpp native/host-linux/tests/serial_transport_test.cpp -o host-output/serial-transport-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/serial-transport-test
g++ -std=c++17 -g -O1 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -pthread -Icontracts/native/include \
  native/host-linux/transport/network_transport.cpp native/host-linux/transport/smoothieware_v2_staging.cpp -Inative/core/include native/core/src/sha256.cpp native/host-linux/tests/network_transport_test.cpp -o host-output/network-transport-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/network-transport-test
if (( $# == 2 )) || [[ -n "${SC_TEST_V2_FIRMWARE_PORT:-}" ]]; then
  g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread -Icontracts/native/include -Inative/machine/include -Inative/machine/src -Inative/core/include \
    native/machine/src/*.cpp native/machine/src/protocol/*.cpp native/host-linux/transport/*.cpp native/host-linux/src/machine_session.cpp native/host-linux/src/machine_worker.cpp native/core/src/sha256.cpp \
    native/host-linux/tests/v2_firmware_staging_test.cpp -o host-output/v2-firmware-staging-test
  if (( $# == 2 )); then
    python3 -B native/host-linux/tests/run_v2_firmware_staging.py "$1" "$2" \
      host-output/v2-firmware-staging-test host-output
  else
    host-output/v2-firmware-staging-test "$SC_TEST_V2_FIRMWARE_PORT"
  fi
else
  g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread -Icontracts/native/include \
    -Inative/machine/include -Inative/machine/src -Inative/core/include -fsyntax-only \
    native/host-linux/tests/v2_firmware_staging_test.cpp
fi
g++ -std=c++17 -g -O1 -fno-rtti -fsanitize=address,undefined -fno-omit-frame-pointer -pthread -Icontracts/native/include -Inative/machine/include -Inative/machine/src -Inative/core/include \
  native/machine/src/*.cpp native/machine/src/protocol/*.cpp native/host-linux/transport/*.cpp native/host-linux/src/machine_session.cpp native/host-linux/src/machine_worker.cpp native/core/src/sha256.cpp native/host-linux/tests/machine_replay_test.cpp -o host-output/machine-replay-test
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/machine-replay-test
