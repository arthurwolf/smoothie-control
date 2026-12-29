#!/usr/bin/env bash
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?queued only}"
root=$PWD
export PATH="/home/arthur/.bun/bin:$PATH" PLAYWRIGHT_BROWSERS_PATH="$root/iris-playwright-binaries"
test "$(bun --version)" = 1.4.2
for ex in /usr/bin/chromium /usr/bin/chromium-browser /snap/bin/chromium /usr/bin/google-chrome; do if [ -x "$ex" ]; then break; fi; done
test -x "$ex"
mkdir "$root/fit-evidence"
bun compare-fit.ts "$ex" "$root/fit-evidence"
