#!/usr/bin/env bash
# Run with the isolated disconnected-controller fixture prepared by qualify_travel.sh.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
test "$(findmnt -n -o TARGET /data)" = /data
source_dir=${SC_QEMU_CACHE:?Missing guest fixture}
test -f "$source_dir/.scratch-reaper"
test -n "${SC_QEMU_DISK_SHA256:-}"
work=$(mktemp -d /data/smoothie-control-pi-storage-XXXXXXXX)
touch "$work/.scratch-reaper"
export TMPDIR="$work"
run_case() {
    local scenario=$1
    SC_QEMU_TEST_SCENARIO="$scenario" bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/$scenario" || {
        printf '{"type":"error","message":"Storage replay failed","scenario":"%s","evidence":"%s/%s"}\n' \
            "$scenario" "$work" "$scenario" >&2
        exit 1
    }
    cp "$work/$scenario/$scenario.png" "$work/$scenario/$scenario-diagnostics.png" host-output/
}
run_case pi-data-storage

# Modify only the disposable guest. The release image and first fixture stay unchanged.
mkdir "$work/cache"
cp --reflink=auto --sparse=always "$source_dir/disk.img" "$work/cache/disk.img"
cp "$source_dir/vmlinuz" "$source_dir/initrd.img" "$work/cache/"
printf '%s  %s\n' "$SC_QEMU_DISK_SHA256" "$work/cache/disk.img" | sha256sum --check -
read -r root_start root_count < <(sfdisk --json "$work/cache/disk.img" | python3 -c 'import json,sys; t=json.load(sys.stdin)["partitiontable"]; assert t["sectorsize"]==512; p=t["partitions"][1]; print(p["start"],p["size"])')
dd if="$work/cache/disk.img" of="$work/root.ext4" bs=4M iflag=skip_bytes,count_bytes skip="$((root_start*512))" count="$((root_count*512))" conv=sparse status=none
debugfs -R "dump /etc/fstab $work/fstab" "$work/root.ext4"
python3 - "$work/fstab" <<'PY'
from pathlib import Path
import sys
path = Path(sys.argv[1])
source = path.read_text()
old = 'LABEL=scdata    /data           ext4    defaults,noatime,commit=1,errors=remount-ro,nofail 0 2'
new = 'LABEL=scdata    /data           ext4    defaults,noatime,ro,nofail 0 2'
assert source.count(old) == 1
path.write_text(source.replace(old, new))
PY
debugfs -w -R 'rm /etc/fstab' "$work/root.ext4"
debugfs -w -R "write $work/fstab /etc/fstab" "$work/root.ext4"
debugfs -w -R 'set_inode_field /etc/fstab mode 0100644' "$work/root.ext4"
debugfs -R "dump /etc/fstab $work/fstab-readback" "$work/root.ext4"
cmp "$work/fstab" "$work/fstab-readback"
e2fsck -fn "$work/root.ext4"
dd if="$work/root.ext4" of="$work/cache/disk.img" bs=4M oflag=seek_bytes seek="$((root_start*512))" conv=notrunc status=none
sha256sum "$work/cache/disk.img" > host-output/storage-readonly-fixture.sha256
read -r SC_QEMU_DISK_SHA256 _ < host-output/storage-readonly-fixture.sha256
export SC_QEMU_CACHE="$work/cache" SC_QEMU_SOURCE="$work/cache" SC_QEMU_DISK_SHA256
run_case pi-data-storage-readonly
