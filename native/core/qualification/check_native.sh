#!/usr/bin/env bash
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
# Exercise the production translation units with the embedded API's language restrictions.
g++ --version
g++ -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -fsyntax-only -Icontracts/native/include -Inative/core/include -Inative/core/src native/core/src/*.cpp
