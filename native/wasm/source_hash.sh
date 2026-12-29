#!/usr/bin/env bash
# Prints one SHA-256 over every input of the browser engine module (sorted path + content), so a committed
# engine.mjs can be checked for staleness without compiling. Run from the repository root.
set -euo pipefail
LC_ALL=C find contracts/native/include native/core/include native/core/src native/machine/include native/machine/src native/wasm/src native/wasm/build.sh -type f | LC_ALL=C sort \
    | while read -r file; do printf '%s\n' "$file"; sha256sum < "$file"; done | sha256sum | cut -d' ' -f1
