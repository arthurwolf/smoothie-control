#!/usr/bin/env bash
# The offline test supplies its own freshly formatted partition. Only the
# dispatcher downloads the pinned tooling and installs the sample program.
assemble_intake_usb() (
    set -euo pipefail
    local work=$1 filesystem=$2 type partition="$1/partition.img" disk="$1/assembled.img"
    test -f "$work/.scratch-reaper" && test -f "$partition" && test ! -L "$partition" || exit 64
    test ! -e "$disk" && test ! -L "$disk" || exit 65
    case "$filesystem" in
        exfat) type=7 ;;
        vfat) type=c ;;
        *) exit 64 ;;
    esac
    test "$(stat -c %s "$partition")" = 66060288
    test "$(blkid -p -s TYPE -o value "$partition")" = "$filesystem"
    truncate -s 64M "$disk"
    printf 'label: dos\nunit: sectors\n\nstart=2048, size=129024, type=%s\n' "$type" | sfdisk -q "$disk"
    dd if="$partition" of="$disk" bs=1M seek=1 conv=sparse,notrunc status=none
    # Verify the finished partition, not just the formatter's input file.
    sfdisk --json "$disk" | python3 -B -c '
import json, sys
table = json.load(sys.stdin)["partitiontable"]
part, = table["partitions"]
if (table["label"], table["unit"], table["sectorsize"], part["start"], part["size"],
        part["type"]) != ("dos", "sectors", 512, 2048, 129024, sys.argv[1]):
    raise SystemExit("Incorrect intake partition geometry")
' "$type"
    test "$(stat -c %s "$disk")" = 67108864
    cmp --ignore-initial=0:1048576 "$partition" "$disk"
)
if [[ "${BASH_SOURCE[0]}" != "$0" ]]; then return 0; fi

set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
export PATH="$PATH:/usr/sbin:/sbin"
destination=${1:?marked guest directory required}
test -d "$destination" && test ! -L "$destination" && test -f "$destination/.scratch-reaper" || exit 64
exec 9<"$destination"
flock -n 9 || { echo "USB fixture directory already in use" >&2; exit 75; }
test ! -e "$destination/usb-disk.img" && test ! -L "$destination/usb-disk.img" || exit 65
case "${SC_PI_INTAKE_USB_FIXTURE:-}" in
    exfat) filesystem=exfat ;;
    1) filesystem=vfat ;;
    *) exit 64 ;;
esac
umask 077
work=$(mktemp -d "$destination/usb-intake-XXXXXXXX")
touch "$work/.scratch-reaper"
printf 'G21\nG90\nG0 X1\n' > "$work/usbtest.nc"
partition="$work/partition.img"
truncate -s 63M "$partition"
if [ "$filesystem" = exfat ]; then
    mkfs.exfat -L SCINTAKE "$partition"
    (
        cd "$work"
        curl -fsSL --retry 3 --max-time 120 'https://files.pythonhosted.org/packages/21/87/cf1a983e08f6ba817318432ae2a5a76da0e028a632393280899bba661667/fattools-1.1.23-py3-none-any.whl' -o fattools.whl
        curl -fsSL --retry 3 --max-time 120 'https://files.pythonhosted.org/packages/55/b3/279b1d57fa3681725d0db8820405cdcb4e62a9239c205e4ceac4391c78e4/hexdump-3.3.zip' -o hexdump.zip
        printf '%s\n' 'b5622b49db170b00b71abe8ace25783799fe47baa52a307ec8f3d5fdc103354e  fattools.whl' \
            'd781a43b0c16ace3f9366aade73e8ad3a7bd5137d58f0b45ab2d3f54876f20db  hexdump.zip' | sha256sum -c -
        export PYTHONPATH="$PWD/fattools.whl:$PWD/hexdump.zip:$PWD/hexdump.zip/hexdump-3.3"
        python3 -B - <<'PY'
from pathlib import Path
from FATtools.Volume import vopen, vclose
data = Path("usbtest.nc").read_bytes()
volume = vopen("partition.img", "r+b")
program = volume.create("usbtest.nc")
program.write(data)
program.close()
vclose(volume)
volume = vopen("partition.img", "rb")
program = volume.open("usbtest.nc")
if program.read() != data:
    raise SystemExit("Incorrect exFAT program readback")
program.close()
vclose(volume)
PY
    )
    fsck.exfat -n "$partition"
else
    mtools_bin=${SC_MTOOLS_BIN:-/usr/bin}
    "$mtools_bin/mformat" -i "$partition" -F ::
    "$mtools_bin/mcopy" -i "$partition" "$work/usbtest.nc" ::usbtest.nc
    "$mtools_bin/mtype" -i "$partition" ::usbtest.nc | cmp "$work/usbtest.nc" -
fi
assemble_intake_usb "$work" "$filesystem"
ln -T "$work/assembled.img" "$destination/usb-disk.img"
unlink "$work/assembled.img"
unlink "$partition"
