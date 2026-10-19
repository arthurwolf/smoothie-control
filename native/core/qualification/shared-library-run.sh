#!/usr/bin/env bash
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run through ni-build arm.}"
mkdir shared-native-output
status=0
g++ -std=c++17 -O1 -Wall -Wextra -Wpedantic -ffp-contract=off -Icontracts/native/include -Inative/core/include -Inative/core/src native/core/src/*.cpp native/core/qualification/package_cases.cpp native/core/qualification/shared_library_cases.cpp -o shared-native-output/shared-library-tests > shared-native-output/build.log 2>&1 || status=$?
if test "$status" -eq 0; then shared-native-output/shared-library-tests "$PWD" > shared-native-output/tests.log 2>&1 || status=$?; fi
printf '{"exit":%s}\n' "$status" > shared-native-output/result.json
# Preserve diagnosis artifacts even for a failed regression.
