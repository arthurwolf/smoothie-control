#!/bin/sh
set -eu
cd /media/arthur/tmp/iris-control-r26-local-lane1-s7-20261226
python3 -B verify-frozen-progress.py
export PLAYWRIGHT_BROWSERS_PATH="$PWD/iris-playwright-binaries"
exec /home/arthur/.bun/bin/bun web/scripts/iris-r26-local-story.ts /opt/google/chrome/chrome evidence
