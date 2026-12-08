#!/usr/bin/env bash
# Add the intake fixture to a disposable copy of a Raspberry Pi disk image.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
export PATH=$PATH:/usr/sbin:/sbin
here=$(cd "$(dirname "$0")" && pwd)
source_image=${1:?source disk image required}
work=${2:?new marked scratch directory required}
test -f "$work/.scratch-reaper"
disk="$work/disk.img"
test ! -e "$disk" && test ! -L "$disk"
cp --reflink=auto --sparse=always -- "$source_image" "$disk"
usb_fixture=${SC_PI_INTAKE_USB_FIXTURE:-0}
if [ "$usb_fixture" = exfat ]; then
    usb_disk="$work/usb-disk.img"
    partition="$work/usb-exfat.partition"
    test ! -e "$usb_disk" && test ! -L "$usb_disk"
    test ! -e "$partition" && test ! -L "$partition"
    truncate -s 64M "$usb_disk"
    printf 'label: dos\nunit: sectors\n\nstart=2048, type=7\n' | sfdisk -q "$usb_disk"
    truncate -s 63M "$partition"
    mkfs.exfat -L SCINTAKE "$partition"
    dd if="$partition" of="$usb_disk" bs=1M seek=1 conv=notrunc status=none
elif [ "$usb_fixture" = 1 ]; then
    usb_disk="$work/usb-disk.img"
    test ! -e "$usb_disk" && test ! -L "$usb_disk"
    truncate -s 64M "$usb_disk"
    printf 'label: dos\nunit: sectors\n\nstart=2048, type=c\n' | sfdisk -q "$usb_disk"
    mtools_bin=${SC_MTOOLS_BIN:-/usr/bin}
    "$mtools_bin/mformat" -i "$usb_disk@@1048576" -F ::
    printf 'G21\nG90\nG0 X1\n' > "$work/usbtest.nc"
    "$mtools_bin/mcopy" -i "$usb_disk@@1048576" "$work/usbtest.nc" ::usbtest.nc
    "$mtools_bin/mtype" -i "$usb_disk@@1048576" ::usbtest.nc | cmp "$work/usbtest.nc" -
fi
read -r sector_size root_start root_size < <(
    sfdisk --json "$disk" | python3 -c '
import json, sys
table = json.load(sys.stdin)["partitiontable"]
assert table["label"] == "dos" and table["unit"] == "sectors"
boot, root, data = table["partitions"]
assert root["type"] == data["type"] == "83"
print(table["sectorsize"], root["start"], root["size"])
')
root_offset=$((root_start * sector_size))
dd if="$disk" of="$work/root.ext4" bs=4M iflag=skip_bytes,count_bytes \
    skip="$root_offset" count="$((root_size * sector_size))" conv=sparse status=none
cat > "$work/smoothie-program-intake-test.service" <<'EOF'
[Unit]
Description=Smoothie Control packaged intake qualification
After=local-fs.target
RequiresMountsFor=/data /boot/firmware
ConditionKernelCommandLine=smoothie_control.emulated=1

[Service]
Type=oneshot
User=smoothie
TemporaryFileSystem=/run/smoothie-media/intake-fixture:mode=1777,size=2M
ExecStart=/bin/bash /usr/libexec/smoothie-program-intake-test
StandardOutput=journal+console
StandardError=journal+console

[Install]
WantedBy=multi-user.target
EOF
# The image still has to mount the boot partition. Give software emulation
# more time to do so on a shared host without changing the release image.
printf '[Mount]\nTimeoutSec=180s\n' > "$work/intake-mount-timeout.conf"
# The test has its own replay process. Keep the separate kiosk process from
# consuming CPU and invoking network helpers during this offline scenario.
printf '[Unit]\nConditionPathExists=/run/smoothie-intake-start-kiosk\n' > "$work/intake-kiosk.conf"
guest_test="$here/test_program_intake.sh"
if [ "${SC_QEMU_TEST_SCENARIO:-}" = desktop-return ]; then
    guest_test="$here/test_desktop_return.sh"
    printf '[Unit]\nConditionPathExists=!/run/smoothie-display-mode/test-skip-panel\n' > "$work/intake-kiosk.conf"
    # The disposable guest has no usable seat VT. Give labwc a Wayland
    # output so the packaged dialog can connect after desktop rollback.
    printf '[Service]\nEnvironment=WLR_BACKENDS=headless\nEnvironment=WLR_RENDERER=pixman\n' > "$work/desktop-headless.conf"
    debugfs -w -f /dev/stdin "$work/root.ext4" <<EOF
mkdir /etc/systemd/system/desktop.service.d
write "$work/desktop-headless.conf" /etc/systemd/system/desktop.service.d/qualification.conf
EOF
    debugfs -R "dump /etc/systemd/system/desktop.service.d/qualification.conf $work/desktop-headless.readback" "$work/root.ext4"
    cmp "$work/desktop-headless.conf" "$work/desktop-headless.readback"
fi
debugfs -w -f /dev/stdin "$work/root.ext4" <<EOF
write "$guest_test" /usr/libexec/smoothie-program-intake-test
write "$work/smoothie-program-intake-test.service" /etc/systemd/system/smoothie-program-intake-test.service
symlink /etc/systemd/system/multi-user.target.wants/smoothie-program-intake-test.service ../smoothie-program-intake-test.service
mkdir /etc/systemd/system/boot-firmware.mount.d
write "$work/intake-mount-timeout.conf" /etc/systemd/system/boot-firmware.mount.d/intake-mount-timeout.conf
mkdir /etc/systemd/system/smoothie-control.service.d
write "$work/intake-kiosk.conf" /etc/systemd/system/smoothie-control.service.d/intake-kiosk.conf
EOF
debugfs -R "dump /usr/libexec/smoothie-program-intake-test $work/script.readback" "$work/root.ext4"
debugfs -R "dump /etc/systemd/system/smoothie-program-intake-test.service $work/unit.readback" "$work/root.ext4"
cmp "$guest_test" "$work/script.readback"
cmp "$work/smoothie-program-intake-test.service" "$work/unit.readback"
debugfs -R "dump /etc/systemd/system/boot-firmware.mount.d/intake-mount-timeout.conf $work/timeout.readback" "$work/root.ext4"
cmp "$work/intake-mount-timeout.conf" "$work/timeout.readback"
debugfs -R "dump /etc/systemd/system/smoothie-control.service.d/intake-kiosk.conf $work/kiosk.readback" "$work/root.ext4"
cmp "$work/intake-kiosk.conf" "$work/kiosk.readback"
debugfs -R 'stat /etc/systemd/system/multi-user.target.wants/smoothie-program-intake-test.service' "$work/root.ext4" |
    grep -Fq 'Fast link dest: "../smoothie-program-intake-test.service"'
e2fsck -fn "$work/root.ext4"
dd if="$work/root.ext4" of="$disk" bs=4M oflag=seek_bytes seek="$root_offset" conv=notrunc status=none
