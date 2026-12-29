#!/bin/bash
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?queued only}"
root=$PWD
export PATH="/home/arthur/.bun/bin:$PATH" PLAYWRIGHT_BROWSERS_PATH="$root/iris-playwright-binaries"
for ex in /usr/bin/chromium /usr/bin/chromium-browser /snap/bin/chromium /usr/bin/google-chrome;do if [ -x "$ex" ]; then break; fi; done
[ -x "$ex" ]
mkdir "$root/iris-r26-evidence"
bun web/scripts/iris-r26-stories.ts "$ex" "$root/iris-r26-evidence" > "$root/iris-r26-evidence/runner.log" 2>&1
