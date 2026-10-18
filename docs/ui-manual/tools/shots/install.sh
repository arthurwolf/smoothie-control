#!/usr/bin/env bash
# Copies the pictures of a finished remote job into docs/ui-manual/assets/component-shots (only pictures of shots that still exist).
set -euo pipefail
S=/media/arthur/build/smoothie-control-docshots
D=/home/arthur/dev/smoothieware/smoothie-control/docs/ui-manual/assets/component-shots
test "$(cat $S/job.exit)" = 0 || { echo "job failed: see $S/job.log"; exit 1; }
mkdir -p $D
rsync -a --include='*/' --include='*.png' --exclude='*' $S/out/shots-output/ $D/
echo "installed $(find $D -name '*.png' | wc -l) pictures"
