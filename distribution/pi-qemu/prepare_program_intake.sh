#!/usr/bin/env bash
# Add the intake fixture to a disposable copy of a Raspberry Pi disk image.
# Tests source the partition helpers with synthetic offline files only.
intake_root_extent() {
    test -f "$1" && test ! -L "$1" || return 64
    sfdisk --json "$1" | python3 -B -c '
import json, os, sys
table = json.load(sys.stdin)["partitiontable"]
if (table["label"], table["unit"], table["sectorsize"]) != ("dos", "sectors", 512):
    raise SystemExit("Expected a Raspberry Pi DOS partition table")
boot, root, data = table["partitions"]
end = 8192
for entry, kind in zip((boot, root, data), ("c", "83", "83")):
    if entry["type"] != kind or entry["start"] != end or entry["size"] <= 0:
        raise SystemExit("Unexpected Raspberry Pi partition extent")
    end += entry["size"]
if (end + 2048) * 512 != os.stat(sys.argv[1]).st_size:
    raise SystemExit("Incorrect Raspberry Pi factory disk size")
print(root["start"] * 512, root["size"] * 512)
' "$1"
}

write_intake_root() (
    set -euo pipefail
    local work=$1 disk="$1/disk.img" partition="$1/root.ext4" offset length
    test -f "$work/.scratch-reaper" && test -f "$partition" && test ! -L "$partition" || exit 64
    read -r offset length < <(intake_root_extent "$disk")
    test "$(stat -c %s "$partition")" = "$length"
    dd if="$partition" of="$disk" bs=4M oflag=seek_bytes seek="$offset" conv=notrunc status=none
    cmp --bytes="$length" --ignore-initial="0:$offset" "$partition" "$disk"
    test "$(intake_root_extent "$disk")" = "$offset $length"
)

prepare_intake_root() (
    set -euo pipefail
    local work=$1 here=$2
    test -f "$work/.scratch-reaper" && test -f "$work/root.ext4" && test ! -L "$work/root.ext4" || exit 64
    test "$(blkid -p -s LABEL -o value "$work/root.ext4")" = rootfs
    LC_ALL=C python3 -B - "$work" "$here" <<'PY'
from pathlib import Path
import os
import shutil
import stat
import subprocess
import sys

work, here = map(Path, sys.argv[1:])
scenario = os.environ.get("SC_QEMU_TEST_SCENARIO") or "program-intake"
scripts = {"arm-checks": "test_arm_checks.sh", "desktop-return": "test_desktop_return.sh",
           "audio": "test_packaged_audio.sh", "program-intake": "test_program_intake.sh"}
if scenario not in scripts:
    raise SystemExit("Unexpected intake scenario")
system = Path("/etc/systemd/system")
libexec = Path("/usr/libexec")
unit = "smoothie-program-intake-test.service"
link = system / "multi-user.target.wants" / unit
source = work / "inputs"
source.mkdir()
edited = {}
inputs = {}
commands = []
listing = {}

def debugfs(*args, commands=None):
    return subprocess.run(["debugfs", *args, "root.ext4"], cwd=work, check=True,
                          input=commands, stdout=subprocess.PIPE).stdout

def directory(path):
    if path not in listing:
        rows = debugfs("-R", f"ls -p {path}").splitlines()
        members = {}
        for row in rows:
            if not row:
                continue
            fields = row.split(b"/")
            if len(fields) < 7:
                raise SystemExit(f"Unreadable directory entry under {path}")
            members[os.fsdecode(fields[5])] = (int(fields[2], 8), int(fields[3]), int(fields[4]))
        if "." not in members:
            raise SystemExit(f"Missing guest directory {path}")
        listing[path] = members
    return listing[path]

def reserve(path, mode):
    if path.name in directory(path.parent) or path in edited:
        raise SystemExit(f"Refusing to overwrite an existing guest path: {path}")
    edited[path] = (mode, 0, 0)
    commands.extend((f"set_inode_field {path} uid 0", f"set_inode_field {path} gid 0",
                     f"set_inode_field {path} mode 0{mode:o}"))

def dropin(name):
    folder = system / name
    stored = directory(system).get(name)
    if stored is None:
        commands.append(f"mkdir {folder}")
        reserve(folder, 0o40755)
        listing[folder] = {}
    elif stored != (0o40755, 0, 0):
        raise SystemExit(f"Unsafe systemd drop-in directory: {folder}")
    return folder

def add(path, content, executable=False):
    # debugfs sees generated names, never a build path or a command supplied
    # by an environment variable. Keep the paired build unchanged.
    item = f"inputs/file{len(inputs)}"
    staged = work / item
    if isinstance(content, Path):
        if not stat.S_ISREG(content.lstat().st_mode) or not content.stat().st_size:
            raise SystemExit(f"Expected a nonempty regular file: {content}")
        if executable and not os.access(content, os.X_OK):
            raise SystemExit(f"Expected an executable Arm check: {content}")
        shutil.copyfile(content, staged)
    else:
        staged.write_text(content)
    commands.append(f"write {item} {path}")
    reserve(path, 0o100755 if executable else 0o100644)
    inputs[path] = staged

add(libexec / "smoothie-program-intake-test", here / scripts[scenario])
add(system / unit, """[Unit]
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
""")
commands.append(f"symlink {link} ../{unit}")
reserve(link, 0o120777)
add(dropin("boot-firmware.mount.d") / "intake-mount-timeout.conf", "[Mount]\nTimeoutSec=180s\n")
condition = "/run/smoothie-intake-start-kiosk"
if scenario == "desktop-return":
    condition = "!/run/smoothie-display-mode/test-skip-panel"
    add(dropin("desktop.service.d") / "qualification.conf",
        "[Unit]\nConditionPathExists=!/run/smoothie-display-mode/test-skip-desktop\n"
        "[Service]\nEnvironment=WLR_BACKENDS=headless\nEnvironment=WLR_RENDERER=pixman\n")
add(dropin("smoothie-control.service.d") / "intake-kiosk.conf", f"[Unit]\nConditionPathExists={condition}\n")
if scenario == "arm-checks":
    if not os.environ.get("SC_PI_TEST_BINARIES"):
        raise SystemExit("Missing paired Arm build")
    binaries = Path(os.environ["SC_PI_TEST_BINARIES"])
    for name in ("read_only_machine_access_test", "display_input_test", "serial_transport_test",
                 "network_transport_test", "pi_favorites_test", "pi_pack_install_test",
                 "pi_settings_record_test", "pi_program_record_test"):
        add(libexec / f"sc-test-{name}", binaries / f"aarch64-{name}", executable=True)
    for name in ("pi_settings_persistence_replay", "pi_recovery_setup_replay", "pi_catalogue_replay", "pi_probe_panel_replay", "app_machine_replay"):
        add(libexec / f"{name}.py", here.parents[1] / "native/host-linux/tests" / f"{name}.py")
    for name in ("program_intake", "packaged_audio"):
        add(libexec / f"sc-test-{name}", here / f"test_{name}.sh")

# debugfs can return zero after an individual command fails. Reopen read-only
# to check ownership, permissions, service enablement and every staged byte.
debugfs("-w", "-f", "-", commands=("\n".join(commands) + "\n").encode())
listing.clear()
for path, expected in edited.items():
    if directory(path.parent).get(path.name) != expected:
        raise SystemExit(f"Incorrect fixture owner, permissions or type: {path}")
if f'Fast link dest: "../{unit}"'.encode() not in debugfs("-R", f"stat {link}").splitlines():
    raise SystemExit("Incorrect intake service enablement")
for path, staged in inputs.items():
    if debugfs("-R", f"cat {path}") != staged.read_bytes():
        raise SystemExit(f"Incorrect fixture readback: {path}")
PY
)
if [[ "${BASH_SOURCE[0]}" != "$0" ]]; then return 0; fi

set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
export PATH=$PATH:/usr/sbin:/sbin
here=$(cd "$(dirname "$0")" && pwd)
source_image=${1:?source disk image required}
destination=${2:?new marked scratch directory required}
test -d "$destination" && test ! -L "$destination" && test -f "$destination/.scratch-reaper" || exit 64
exec 9<"$destination"
flock -n 9 || { echo "Guest intake directory already in use" >&2; exit 75; }
for name in disk.img usb-disk.img; do
    test ! -e "$destination/$name" && test ! -L "$destination/$name" || exit 65
done
read -r root_offset root_bytes < <(intake_root_extent "$source_image")
umask 077
work=$(mktemp -d "$destination/program-intake-XXXXXXXX")
touch "$work/.scratch-reaper"
disk="$work/disk.img"
cp --reflink=auto --sparse=always -- "$source_image" "$disk"
dd if="$disk" of="$work/root.ext4" bs=4M iflag=skip_bytes,count_bytes \
    skip="$root_offset" count="$root_bytes" conv=sparse status=none
test "$(stat -c %s "$work/root.ext4")" = "$root_bytes"
prepare_intake_root "$work" "$here"
e2fsck -fn "$work/root.ext4"
write_intake_root "$work"
unlink "$work/root.ext4"
if [ "${SC_PI_INTAKE_USB_FIXTURE:-0}" != 0 ]; then
    bash "$here/prepare_intake_usb.sh" "$work"
    ln -T "$work/usb-disk.img" "$destination/usb-disk.img"
    unlink "$work/usb-disk.img"
fi
ln -T "$disk" "$destination/disk.img"
unlink "$disk"
