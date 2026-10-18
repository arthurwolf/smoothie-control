#!/usr/bin/env bash
# Stages, then renders shots on ni-vm as one detached job. Usage: run.sh [kind,kind,...]  (default: every shot file)
# Writes job.pid/job.boot/job.start/job.exit in the scratch folder; docs/ui-manual/tools/shots/probe.sh reports progress.
set -euo pipefail
S=/media/arthur/build/smoothie-control-docshots
bash /home/arthur/dev/smoothieware/smoothie-control/docs/ui-manual/tools/shots/stage.sh
printf "%s" "${1:-}" > $S/stage/shot-kinds.txt
mv $S/out $S/out-old-$(date +%H%M%S) 2>/dev/null || true
mkdir -p $S/out
rm -f $S/job.exit
cat > $S/job.sh <<EOF
#!/bin/bash
echo \$\$ > $S/job.pid; cat /proc/sys/kernel/random/boot_id > $S/job.boot; date +%s > $S/job.start
ni-build arm --root $S/stage $(for i in packages contracts themes icons docs web package.json bun.lock bunfig.toml tsconfig.json shots-remote.sh shot-kinds.txt; do printf -- '--include %s ' $i; done) --out $S/out -- bash shots-remote.sh > $S/job.log 2>&1
echo \$? > $S/job.exit
EOF
chmod +x $S/job.sh
setsid -f $S/job.sh
sleep 2; cat $S/job.pid
