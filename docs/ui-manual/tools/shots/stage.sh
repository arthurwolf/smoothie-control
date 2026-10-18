#!/usr/bin/env bash
# Local, no compilation: copies the inputs of the remote shot job into the scratch stage. Usage: stage.sh
set -euo pipefail
R=/home/arthur/dev/smoothieware/smoothie-control
S=/media/arthur/build/smoothie-control-docshots
ST=$S/stage
mkdir -p $S && touch $S/.scratch-reaper
[ -d $ST ] && mv $ST $S/stage-old-$(date +%H%M%S) || true
mkdir -p $ST/docs/ui-manual $ST/contracts/components $ST/web/src $ST/themes $ST/icons
rsync -a --exclude node_modules --exclude dist --exclude fixtures $R/packages $ST/
rsync -a --exclude node_modules --exclude fixtures --exclude native --exclude components $R/contracts $ST/
rsync -a $R/contracts/components/lib $ST/contracts/components/
rsync -a $R/web/src/styles $ST/web/src/
cp $R/web/package.json $R/web/tsconfig.json $ST/web/
cp $R/themes/*.yaml $ST/themes/
rsync -a $R/docs/ui-manual/tools $R/docs/ui-manual/shots $ST/docs/ui-manual/
cp $R/docs/ui-manual/assets/icons/*.png $ST/icons/
cp -n $R/demos/3d-printer/icons/*.png $ST/icons/ || true
cp $R/package.json $R/bun.lock $R/bunfig.toml $R/tsconfig.json $ST/
cp $R/docs/ui-manual/tools/shots/remote.sh $ST/shots-remote.sh
