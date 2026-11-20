#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
case "${1:-all}" in all|runtime-only) ;; *) exit 64;; esac
mkdir -p host-output
flags=(-std=c++17 -g -Wall -Wextra -Wno-misleading-indentation -ffp-contract=off -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include -Inative/core/src)
# Fail missing declarations before spending time compiling the real core.
/usr/bin/g++ "${flags[@]}" -fsyntax-only firmware/tests/host/screen_cache_content.test.cpp firmware/tests/host/executor_optional.test.cpp
if [[ "${1:-all}" == all ]]; then
/usr/bin/g++ "${flags[@]}" -O1 firmware/tests/host/executor_optional.test.cpp firmware/components/sc_platform/system/executor.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/executor-optional
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/executor-optional
/usr/bin/g++ "${flags[@]}" -O1 firmware/tests/host/executor.test.cpp firmware/components/sc_platform/system/executor.cpp firmware/components/sc_platform/system/allocation.cpp -o host-output/executor-existing
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/executor-existing
bash firmware/tests/host/run.sh cache-pipeline
fi
# O0 keeps this semantic/failure-safety integration gate bounded; no timing claim.
/usr/bin/g++ "${flags[@]}" -O0 native/core/src/*.cpp firmware/tests/host/screen_cache_content.test.cpp firmware/components/sc_platform/storage/screen_cache_auth.cpp firmware/components/sc_platform/storage/screen_cache_files.cpp firmware/components/sc_platform/system/allocation.cpp -lcrypto -o host-output/cache-content
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 host-output/cache-content "$PWD"
rm -f host-output/cache-content host-output/executor-optional host-output/executor-existing
