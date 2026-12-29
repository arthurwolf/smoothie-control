#!/usr/bin/env bash
# Opens a window running the Smoothie Control Raspberry Pi image under QEMU (arm64, virtual GPU and touch tablet):
# the same aarch64 binary, systemd services, read-only root and data partition as on a Pi; click in the window like a touchscreen.
#
#   run.sh                 download the Pi image on first run, then open the window with saved settings
#   run.sh --ephemeral     start fresh and discard changes when the emulator exits
#   run.sh --bundle DIR    use a collected image with its checked kernel and initrd
#   run.sh --bundle DIR --verify-only   check the bundle and cache without starting a guest
#   run.sh --verbose       show kernel and boot messages in this terminal
#   run.sh --offline       start without a virtual Ethernet adapter
#   run.sh --size 1024x600 window and display size (default 800x480, the official Pi 7" display)
#   run.sh --cpus 2        set virtual CPUs (default 4, or 1 for dispatcher tests)
#   run.sh --usb-disk FILE attach a raw disk image as read-only USB storage
#   run.sh --refresh       download again in a cache without persistent data
#   run.sh --test OUTDIR --ephemeral   choose Printer demo and open Print on a disposable disk
#   run.sh --test OUTDIR --ephemeral --test-controller-port PORT
#                          only network service reachable is the host loopback fixture at 10.0.2.100:PORT
#   run.sh --test OUTDIR --ephemeral --offline --test-controller-usb SOCKET
#                          attach an emulated serial adapter to a disposable controller fixture
# Environment: SC_PI_BASE_VARIANT=desktop selects the desktop archive and its own default cache.
# SC_QEMU_SOURCE=ni-vm (default, ssh host) or a local directory holding the archive, vmlinuz and initrd.img.
# SC_QEMU_DISK_SHA256 pins the raw disk, including on cache hits. Use a fresh SC_QEMU_CACHE for another image.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
cache_name=smoothie-control-qemu-login
archive_name=smoothie-control-pi.img.xz
case "${SC_PI_BASE_VARIANT:-lite}" in
  lite) ;;
  desktop) cache_name=smoothie-control-qemu-desktop; archive_name=smoothie-control-pi-desktop.img.xz ;;
  *) echo 'SC_PI_BASE_VARIANT must be lite or desktop' >&2; exit 2 ;;
esac
CACHE=${SC_QEMU_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/$cache_name}
SRC=${SC_QEMU_SOURCE:-ni-vm}; REMOTE=${SC_PI_ARTIFACT_DIR:-/data/smoothie-control-pi-login}
bundle=; verify_only=0; persist=1; verbose=0; offline=0; size=800x480; cpus=4; cpus_explicit=0; refresh=0; test_dir=; usb_disk=; test_controller_port=; test_controller_usb=
while [ $# -gt 0 ]; do case $1 in
  --persist) persist=1;; --ephemeral) persist=0;; --verbose) verbose=1;; --refresh) refresh=1;; --offline) offline=1;;
  --bundle) bundle=${2:?--bundle requires a directory}; shift;; --verify-only) verify_only=1;;
  --size) size=$2; shift;; --test) test_dir=$2; shift;;
  --cpus) cpus=${2:-}; cpus_explicit=1; shift;;
  --usb-disk) usb_disk=${2:?--usb-disk requires a raw image file}; shift;;
  --test-controller-port) test_controller_port=${2:?--test-controller-port requires a port}; shift;;
  --test-controller-usb) test_controller_usb=${2:?--test-controller-usb requires a socket}; shift;;
  -h|--help) sed -n 2,22p "$0" | sed 's/^# \{0,1\}//'; exit 0;;
  *) echo "unknown option $1 (see --help)" >&2; exit 2;; esac; shift; done
# Avoid scheduling four competing emulation threads on a shared worker.
if [ -n "$test_dir" ] && [ -n "${NI_BUILD_REMOTE_JOB:-}" ] && [ "$cpus_explicit" = 0 ]; then
  cpus=1
fi
[[ "$cpus" =~ ^[1-4]$ ]] || { echo "--cpus requires a number from 1 to 4" >&2; exit 2; }
if [ "$verify_only" = 1 ] && [ -z "$bundle" ]; then
  echo "--verify-only requires --bundle" >&2
  exit 2
fi
expected_kernel=; expected_initrd=
if [ -n "$bundle" ]; then
  SRC=$(cd -- "$bundle" && pwd -P)
  if [[ ! -f "$SRC/qemu.sha256" || -L "$SRC/qemu.sha256" ]]; then
    echo "Missing emulator checksums" >&2; exit 2
  fi
  mapfile -t hashes < "$SRC/qemu.sha256"
  names=(disk.img vmlinuz initrd.img)
  [ "${#hashes[@]}" = 3 ] || { echo "Invalid emulator checksums" >&2; exit 2; }
  for i in 0 1 2; do
    digest=${hashes[$i]%% *}
    if [[ ! "$digest" =~ ^[0-9a-f]{64}$ || "${hashes[$i]}" != "$digest  ${names[$i]}" ]]; then
      echo "Invalid emulator checksums" >&2; exit 2
    fi
  done
  if [[ -n "${SC_QEMU_DISK_SHA256:-}" && "$SC_QEMU_DISK_SHA256" != "${hashes[0]%% *}" ]]; then
    echo "Bundle differs from the requested disk" >&2; exit 2
  fi
  SC_QEMU_DISK_SHA256=${hashes[0]%% *}
  expected_kernel=${hashes[1]%% *}
  expected_initrd=${hashes[2]%% *}
  if [[ -f "$SRC/smoothie-control-pi-desktop.img.xz" && ! -e "$SRC/smoothie-control-pi.img.xz" ]]; then
    archive_name=smoothie-control-pi-desktop.img.xz
  elif [[ -f "$SRC/smoothie-control-pi.img.xz" && ! -e "$SRC/smoothie-control-pi-desktop.img.xz" ]]; then
    archive_name=smoothie-control-pi.img.xz
  else
    echo "Expected exactly one collected image" >&2; exit 2
  fi
  CACHE=${SC_QEMU_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/smoothie-control-qemu-$SC_QEMU_DISK_SHA256}
fi
if [ -n "$usb_disk" ]; then
  [ -f "$usb_disk" ] && [ -r "$usb_disk" ] || { echo "USB disk image is not a readable file" >&2; exit 2; }
fi
if [ -n "$test_controller_port" ]; then
  if [[ ! "$test_controller_port" =~ ^[1-9][0-9]{0,4}$ ]] || [ "$test_controller_port" -gt 65535 ]; then
    echo "--test-controller-port requires a decimal port from 1 to 65535." >&2
    exit 2
  fi
  if [ -z "$test_dir" ] || [ "$persist" = 1 ] || [ "$offline" = 1 ]; then
    echo "--test-controller-port requires --test and --ephemeral with networking enabled." >&2
    exit 2
  fi
  command -v socat >/dev/null || { echo "The test controller forward requires socat on the emulator host." >&2; exit 3; }
fi
if [ -n "$test_controller_usb" ]; then
  if [ -z "$test_dir" ] || [ "$persist" = 1 ] || [ "$offline" = 0 ] || [ -n "$test_controller_port" ]; then
    echo "--test-controller-usb requires --test, --ephemeral and --offline." >&2
    exit 2
  fi
  if [[ ! "$test_controller_usb" =~ ^/[a-zA-Z0-9_./-]+$ ]] || [ ! -S "$test_controller_usb" ]; then
    echo "--test-controller-usb requires an existing absolute Unix socket path." >&2
    exit 2
  fi
fi
if [ "$verify_only" = 0 ] && ! command -v qemu-system-aarch64 >/dev/null; then
  echo "qemu-system-aarch64 is missing. Install it with: sudo apt install qemu-system-arm qemu-utils" >&2
  exit 3
fi
scenario=${SC_QEMU_TEST_SCENARIO:-}
if [[ "$scenario" == pi-plugin-guest || "$scenario" == pi-install-pack ]]; then
    factory_digest=${SC_PI_PLUGIN_FACTORY_SHA256:-}
    if [[ "$scenario" == pi-install-pack ]]; then
        factory_digest=${SC_PI_PACK_FACTORY_SHA256:-}
        if [[ ! "${SC_PI_PACK_SHA256:-}" =~ ^[0-9a-f]{64}$ ]]; then
            echo "Interface installation requires a staged pack digest." >&2
            exit 2
        fi
    fi
    if [[ "$size" != 800x480 || ! "$factory_digest" =~ ^[0-9a-f]{64}$ ||
          ! "${SC_QEMU_DISK_SHA256:-}" =~ ^[0-9a-f]{64}$ ||
          "${SC_QEMU_DISK_SHA256:-}" == "$factory_digest" ]]; then
        echo "Replay requires the factory and disposable disk digests and an 800x480 display." >&2
        exit 2
    fi
fi
if [[ "$scenario" == operator-v2-discovery && ( -z "$test_controller_usb" || "$size" != 800x480 ) ]]; then
  echo "Controller discovery requires an offline USB peer and an 800x480 display." >&2
  exit 2
fi
if [[ "$scenario" == local-program-review-printer-transfer && ( -z "$test_controller_port" || "$size" != 800x480 ) ]]; then
  echo "Printer file handoff requires an isolated test controller port and an 800x480 display." >&2
  exit 2
fi
if [[ "$scenario" = pi-first-* || "$scenario" = pi-program-recovery || "$scenario" = pi-install-pack || "$scenario" = pi-damaged-chooser || "$scenario" = pi-plugin-guest ]] && { [ -z "$test_dir" ] || [ "$persist" = 1 ] || [ "$offline" = 0 ] ||
    [ -n "$test_controller_usb" ] || [ -n "$usb_disk" ] || [ -n "$test_controller_port" ]; }; then
    echo "This scenario requires an offline disposable guest without external devices." >&2
    exit 2
fi
if [[ "$scenario" = arm-checks ]] && { [ -z "$test_dir" ] || [ "$persist" = 1 ] || [ "$offline" = 0 ] ||
    [ -n "$test_controller_usb" ] || [ -n "$usb_disk" ] || [ -n "$test_controller_port" ]; }; then
    echo "Arm checks require an offline disposable guest without external devices." >&2
    exit 2
fi
if [[ "$scenario" = pi-disconnected-setup || "$scenario" = pi-profile-editor || "$scenario" = pi-login-editor || "$scenario" = pi-wifi-toggle || "$scenario" = pi-wifi-forget || "$scenario" = pi-input-loss || "$scenario" = pi-touch-setup || "$scenario" = pi-storage-unavailable || "$scenario" = pi-data-storage || "$scenario" = pi-data-storage-readonly || "$scenario" = pi-travel || "$scenario" = pi-zone || "$scenario" = pi-hostname || "$scenario" = audio ]] && { [ -z "$test_dir" ] || [ "$persist" = 1 ]; }; then
  echo "This Pi test scenario requires --test and --ephemeral." >&2
  exit 2
fi
if [[ ( "$scenario" = operator-cancel-unverified || "$scenario" = operator-pause* || "$scenario" = operator-software-stop* ) && -z "$test_controller_usb" ]]; then
  echo "This operator scenario requires an offline USB controller fixture." >&2
  exit 2
fi
if [ -n "$test_dir" ] && [ "$persist" = 1 ]; then
  echo "Automated input requires --ephemeral to preserve saved panel settings." >&2
  exit 2
fi
if [ -n "$test_dir" ] && [[ "$scenario" = local-program-review* || "$scenario" = operator-software-stop* || "$scenario" = operator-cancel-unverified || "$scenario" = operator-pause* || "$scenario" = v2-usb-greeting || "$scenario" = pi-disconnected-setup || "$scenario" = pi-profile-editor || "$scenario" = pi-login-editor || "$scenario" = pi-wifi-toggle || "$scenario" = pi-wifi-forget || "$scenario" = pi-touch-setup || "$scenario" = pi-hostname ]]; then
  if ! command -v tesseract >/dev/null || ! tesseract --list-langs | grep -Fxq eng; then
    echo "The $scenario test requires Tesseract with English language data on the emulator host." >&2
    exit 3
  fi
fi
# Keep the cache stable between the overlay check and QEMU opening the
# backing files. Independent emulators can use separate cache directories.
mkdir -p "$CACHE"
CACHE=$(cd -- "$CACHE" && pwd -P)
exec 9<"$CACHE"
flock -n 9 || { echo "Emulator cache in use. Choose another SC_QEMU_CACHE." >&2; exit 2; }
for member in disk.img vmlinuz initrd.img data.qcow2; do
  if [[ -L "$CACHE/$member" || ( -e "$CACHE/$member" && ! -f "$CACHE/$member" ) ]]; then
    echo "Expected a regular emulator cache file: $member" >&2
    exit 2
  fi
done
# A persistent overlay refers to sectors in this exact backing image. Changing
# its base in place can silently combine two unrelated installations.
if [[ -e "$CACHE/data.qcow2" || -L "$CACHE/data.qcow2" ]] && [[ "$refresh" = 1 || ! -s "$CACHE/disk.img" ]]; then
  echo "This cache contains persistent panel data. Choose a fresh SC_QEMU_CACHE to load a different image." >&2
  exit 2
fi
expected_disk=${SC_QEMU_DISK_SHA256:-}
if [[ -n "$expected_disk" && ! "$expected_disk" =~ ^[0-9a-f]{64}$ ]]; then
  echo "SC_QEMU_DISK_SHA256 must be the 64 lowercase hexadecimal digits for the raw disk." >&2
  exit 2
fi
verify_disk() {
  [ -n "$expected_disk" ] || return 0
  local actual
  actual=$(sha256sum < "$1") || return 1
  if [ "${actual%% *}" != "$expected_disk" ]; then
    echo "The raw disk does not match SC_QEMU_DISK_SHA256. Check the image and cache directory." >&2
    return 1
  fi
}
verify_boot_file() {
  [ -n "$2" ] || return 0
  local actual
  actual=$(sha256sum < "$1") || return 1
  if [ "${actual%% *}" != "$2" ]; then
    echo "Emulator boot file checksum mismatch for $3" >&2
    return 1
  fi
}
get() (  # get REMOTE_RELATIVE_PATH LOCAL_FILE [xz] [expected digest]
  local rel=$1 dest=$2 dec=${3:-} incoming
  local -a reader
  if [ -s "$dest" ] && [ $refresh = 0 ]; then
    if [ "$dec" = xz ]; then verify_disk "$dest" || return 1
    else verify_boot_file "$dest" "${4:-}" "$rel" || return 1; fi
    return 0
  fi
  echo "fetching $rel ..." >&2
  if [ "$SRC" = ni-vm ]; then
    [[ "$REMOTE" =~ ^/data/[a-zA-Z0-9_/-]+$ ]] || { echo "Invalid remote artifact directory" >&2; return 2; }
    reader=(ssh ni-vm "cat -- $REMOTE/$rel")
  else reader=(cat "$SRC/$(basename "$rel")"); fi
  incoming=$(mktemp "$dest.download.XXXXXX")
  trap 'rm -f -- "$incoming"' EXIT
  if ! "${reader[@]}" > "$incoming" || [ ! -s "$incoming" ]; then
    echo "Could not download the Raspberry Pi emulator file $rel." >&2
    return 1
  fi
  if [ "$dec" = xz ]; then
    local unpacked
    unpacked=$(mktemp "$dest.unpack.XXXXXX")
    trap 'rm -f -- "$incoming" "$unpacked"' EXIT
    xz -dc -- "$incoming" | dd of="$unpacked" bs=4M conv=sparse status=none
    test -s "$unpacked"
    verify_disk "$unpacked" || return 1
    mv -- "$unpacked" "$dest"
  else
    verify_boot_file "$incoming" "${4:-}" "$rel" || return 1
    mv -- "$incoming" "$dest"
  fi
)
if [ -n "$bundle" ]; then
  for file in "$archive_name" "$archive_name.sha256" vmlinuz initrd.img; do
    [[ -f "$SRC/$file" && ! -L "$SRC/$file" ]] || { echo "Missing or linked bundle file: $file" >&2; exit 2; }
  done
fi
if [ "$verify_only" = 1 ]; then
  mapfile -t archive_lines < "$SRC/$archive_name.sha256"
  archive_hash=${archive_lines[0]:-}
  archive_hash=${archive_hash%% *}
  if [[ ${#archive_lines[@]} != 1 || ! "$archive_hash" =~ ^[0-9a-f]{64}$ ||
        "${archive_lines[0]}" != "$archive_hash  $archive_name" ]]; then
    echo "Invalid bundle archive checksum" >&2
    exit 2
  fi
  actual_archive=$(sha256sum < "$SRC/$archive_name")
  [[ "${actual_archive%% *}" = "$archive_hash" ]] || { echo "Bundle archive checksum mismatch" >&2; exit 1; }
  if [[ -s "$CACHE/disk.img" && "$refresh" = 0 ]]; then
    unpacked_hash=$(xz -dc -- "$SRC/$archive_name" | sha256sum)
    [[ "${unpacked_hash%% *}" = "$expected_disk" ]] || { echo "Bundle contains a different raw disk" >&2; exit 1; }
  fi
  verify_boot_file "$SRC/vmlinuz" "$expected_kernel" vmlinuz
  verify_boot_file "$SRC/initrd.img" "$expected_initrd" initrd.img
fi
get "images/$archive_name" "$CACHE/disk.img" xz
get qemu/vmlinuz "$CACHE/vmlinuz" "" "$expected_kernel"
get qemu/initrd.img "$CACHE/initrd.img" "" "$expected_initrd"
if [ "$persist" = 1 ] && [ -e "$CACHE/data.qcow2" ]; then
  # A copied overlay can still name the original cache's absolute backing
  # path. Never let it silently bypass this cache's verified raw disk.
  qemu-img info -f qcow2 --output=json "$CACHE/data.qcow2" | python3 -I -c '
import json, os, sys
info = json.load(sys.stdin)
disk = sys.argv[1]
if (info.get("backing-filename-format") != "raw" or
        info.get("full-backing-filename") != disk or
        info.get("virtual-size") != os.stat(disk).st_size):
    sys.exit("Saved panel changes belong to a different backing disk. Use their original cache.")
' "$CACHE/disk.img"
fi
if [ "$verify_only" = 1 ]; then
  printf '{"type":"result","status":"passed","disk_sha256":"%s"}\n' "$expected_disk"
  exit 0
fi
w=${size%x*}; h=${size#*x}
append="console=ttyAMA0 root=/dev/vda2 ro smoothie_control.emulated=1"; [ $verbose = 1 ] || append="$append quiet loglevel=3"
if [[ "$scenario" = pi-first-* || "$scenario" = pi-program-recovery || "$scenario" = pi-install-pack || "$scenario" = pi-damaged-chooser || "$scenario" = pi-plugin-guest || "$scenario" = local-program* || "$scenario" = settings || "$scenario" = keyboard || -z "$scenario" ]] && [ -n "$test_dir" ] && [ "$persist" = 0 ]; then
  append="$append smoothie_control.test_semantics=1"
  export SC_QEMU_DISPOSABLE_SELECTION=1
else
  unset SC_QEMU_DISPOSABLE_SELECTION
fi
if [[ "$scenario" = pi-disconnected-setup || "$scenario" = pi-profile-editor || "$scenario" = pi-login-editor || "$scenario" = pi-wifi-toggle || "$scenario" = pi-wifi-forget || "$scenario" = pi-input-loss || "$scenario" = pi-touch-setup || "$scenario" = pi-storage-unavailable || "$scenario" = pi-data-storage || "$scenario" = pi-data-storage-readonly || "$scenario" = pi-travel || "$scenario" = pi-zone || "$scenario" = pi-hostname || "$scenario" = operator-software-stop* || "$scenario" = operator-cancel-unverified || "$scenario" = operator-pause* || "$scenario" = operator-v2-discovery ]] && [ -n "$test_dir" ] && [ "$persist" = 0 ]; then
  append="$append smoothie_control.test_semantics=1"
fi
if [ -n "$usb_disk" ] && [ "${SC_QEMU_TEST_SCENARIO:-}" = program-intake ]; then
  case ${SC_PI_INTAKE_USB_FIXTURE:-1} in
    exfat) append="$append smoothie_control.intake_usb_fixture=exfat" ;;
    *) append="$append smoothie_control.intake_usb_fixture=1" ;;
  esac
fi
drive_cache=${CACHE//,/,,}
disk="file=$drive_cache/disk.img,if=none,id=d0,format=raw"
if [ $persist = 1 ]; then
  [ -e "$CACHE/data.qcow2" ] || qemu-img create -q -f qcow2 -b "$CACHE/disk.img" -F raw "$CACHE/data.qcow2"
  disk="file=$drive_cache/data.qcow2,if=none,id=d0,format=qcow2"
else disk="$disk,snapshot=on"; fi
args=(-M virt -cpu cortex-a72 -smp "$cpus" -m 1024 -kernel "$CACHE/vmlinuz" -initrd "$CACHE/initrd.img" -append "$append"
  -drive "$disk" -device virtio-blk-pci,drive=d0
  -device "virtio-gpu-pci,edid=on,xres=$w,yres=$h")
if [ "$scenario" = pi-touch-setup ]; then
  # Give the emulated tablet a serial for the guest's identity check.
  args+=(-device qemu-xhci,id=sc_touch_usb
         -device usb-tablet,id=sc_tablet,bus=sc_touch_usb.0,serial=sc-pi-test-tablet
         -device virtio-keyboard-pci,id=sc_keyboard)
elif [ "$scenario" = pi-input-loss ]; then
  # The virt machine's root bus cannot hot-unplug PCI devices. Give each test
  # input its own hotplug-capable slot, including the keyboard's replacement.
  args+=(-device pcie-root-port,id=sc_tablet_port,chassis=1
         -device pcie-root-port,id=sc_keyboard_port,chassis=2
         -device virtio-tablet-pci,id=sc_tablet,bus=sc_tablet_port
         -device virtio-keyboard-pci,id=sc_keyboard,bus=sc_keyboard_port)
else
  args+=(-device virtio-tablet-pci,id=sc_tablet -device virtio-keyboard-pci,id=sc_keyboard)
fi
if [ -n "$usb_disk" ] || [ -n "$test_controller_usb" ]; then
  args+=(-device qemu-xhci,id=sc_usb)
fi
if [ -n "$usb_disk" ]; then
  usb_file=${usb_disk//,/,,}
  args+=(-blockdev "driver=raw,node-name=sc_usb_disk,read-only=on,file.driver=file,file.filename=$usb_file,file.read-only=on"
         -device usb-storage,id=sc_usb_media,bus=sc_usb.0,drive=sc_usb_disk)
fi
if [ -n "$test_controller_usb" ]; then
  args+=(-chardev "socket,id=sc_controller,path=$test_controller_usb"
         -device usb-serial,bus=sc_usb.0,chardev=sc_controller,serial=sc-pi-test-controller)
fi
if [ "$offline" = 1 ]; then
  args+=(-nic none)
else
  network=user,id=sc_ethernet
  if [ -n "$test_controller_port" ]; then
    network+=",restrict=on,guestfwd=tcp:10.0.2.100:${test_controller_port}-cmd:socat STDIO TCP:127.0.0.1:${test_controller_port}"
  fi
  args+=(-netdev "$network" -device virtio-net-pci,netdev=sc_ethernet,id=sc_ethernet_device)
fi
if [ -n "$test_dir" ]; then
  args=("${args[@]/$append/$append systemd.journald.forward_to_console=1 systemd.show_status=0}")
  mkdir -p "$test_dir"; socket_dir=$(mktemp -d "${TMPDIR:-/tmp}/sc-qmp.XXXXXX"); sock=$socket_dir/socket
  qemu-system-aarch64 "${args[@]}" -display none -serial "file:$test_dir/console.log" -qmp "unix:$sock,server=on,wait=off" &
  qpid=$!; trap 'kill "$qpid" 2>/dev/null || true; wait "$qpid" 2>/dev/null || true; rm -f "$sock"; rmdir "$socket_dir"' EXIT
  python3 "$HERE/qmp_drive.py" "$sock" "$test_dir" "$w" "$h"; rc=$?; exit $rc
fi
echo "Starting Smoothie Control in QEMU. Close the window or press Ctrl-C here to stop." >&2
exec qemu-system-aarch64 "${args[@]}" -display gtk,zoom-to-fit=off,show-cursor=on -serial mon:stdio
