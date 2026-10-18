#!/usr/bin/env bash
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
# Exercise the production translation units with the embedded API's language restrictions.
g++ --version
# Warnings are errors (the firmware build is -Werror): -O0 -c also reports end-of-translation-unit diagnostics such as unused functions that -fsyntax-only skips; optimizer-dependent warnings (libstdc++ maybe-uninitialized false positives in std::map) are deliberately not enabled.
status=0
for source in native/core/src/*.cpp; do
  g++ -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -O0 -c -o /dev/null -Icontracts/native/include -Inative/core/include -Inative/core/src "$source" || status=1
done
exit "$status"
