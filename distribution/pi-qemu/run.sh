#!/usr/bin/env bash
# Opens a window running the Smoothie Control Raspberry Pi image under QEMU (arm64, virtual GPU and touch tablet):
# the same aarch64 binary, systemd services, read-only root and data partition as on a Pi; click in the window like a touchscreen.
#
#   run.sh                 download the Pi image on first run, then open the window with saved settings
#   run.sh --ephemeral     start fresh and discard changes when the emulator exits
#   run.sh --verbose       show kernel and boot messages in this terminal
#   run.sh --offline       start without a virtual Ethernet adapter
#   run.sh --size 1024x600 window and display size (default 800x480, the official Pi 7" display)
#   run.sh --cpus 2        reduce emulated CPU contention on a shared build host (default 4)
#   run.sh --usb-disk FILE attach a raw disk image as read-only USB storage
#   run.sh --refresh       download the image and boot files again
#   run.sh --test OUTDIR   no window: boot headless, save screenshots before and after a click on the Print button
#   run.sh --test OUTDIR --ephemeral --test-controller-port PORT
#                          only network service reachable is the host loopback fixture at 10.0.2.100:PORT
#   run.sh --test OUTDIR --ephemeral --offline --test-controller-usb SOCKET
#                          attach an emulated serial adapter to a disposable controller fixture
# Environment: SC_PI_BASE_VARIANT=desktop selects the desktop archive and its own default cache.
# SC_QEMU_SOURCE=ni-vm (default, ssh host) or a local directory holding the archive, vmlinuz and initrd.img.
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
persist=1; verbose=0; offline=0; size=800x480; cpus=4; refresh=0; test_dir=; usb_disk=; test_controller_port=; test_controller_usb=
while [ $# -gt 0 ]; do case $1 in
  --persist) persist=1;; --ephemeral) persist=0;; --verbose) verbose=1;; --refresh) refresh=1;; --offline) offline=1;;
  --size) size=$2; shift;; --test) test_dir=$2; shift;;
  --cpus) cpus=${2:-}; shift;;
  --usb-disk) usb_disk=${2:?--usb-disk requires a raw image file}; shift;;
  --test-controller-port) test_controller_port=${2:?--test-controller-port requires a port}; shift;;
  --test-controller-usb) test_controller_usb=${2:?--test-controller-usb requires a socket}; shift;;
  -h|--help) sed -n 2,19p "$0" | sed 's/^# \{0,1\}//'; exit 0;;
  *) echo "unknown option $1 (see --help)" >&2; exit 2;; esac; shift; done
[[ "$cpus" =~ ^[1-4]$ ]] || { echo "--cpus requires a number from 1 to 4" >&2; exit 2; }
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
command -v qemu-system-aarch64 >/dev/null || { echo "qemu-system-aarch64 is missing. Install it with: sudo apt install qemu-system-arm qemu-utils" >&2; exit 3; }
scenario=${SC_QEMU_TEST_SCENARIO:-}
if [[ "$scenario" = operator-pause* && -z "$test_controller_usb" ]]; then
  echo "The operator-pause scenario requires an offline USB controller fixture." >&2
  exit 2
fi
if [ -n "$test_dir" ] && [[ "$scenario" = local-program-review* || "$scenario" = operator-pause* || "$scenario" = v2-usb-greeting ]]; then
  if ! command -v tesseract >/dev/null || ! tesseract --list-langs | grep -Fxq eng; then
    echo "The $scenario test requires Tesseract with English language data on the emulator host." >&2
    exit 3
  fi
fi
mkdir -p "$CACHE"
get() (  # get REMOTE_RELATIVE_PATH LOCAL_FILE [xz]
  local rel=$1 dest=$2 dec=${3:-} incoming
  local -a reader
  if [ -s "$dest" ] && [ $refresh = 0 ]; then return; fi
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
    mv -- "$unpacked" "$dest"
  else
    mv -- "$incoming" "$dest"
  fi
)
get "images/$archive_name" "$CACHE/disk.img" xz; get qemu/vmlinuz "$CACHE/vmlinuz"; get qemu/initrd.img "$CACHE/initrd.img"
w=${size%x*}; h=${size#*x}
append="console=ttyAMA0 root=/dev/vda2 ro smoothie_control.emulated=1"; [ $verbose = 1 ] || append="$append quiet loglevel=3"
if [ -n "$usb_disk" ] && [ "${SC_QEMU_TEST_SCENARIO:-}" = program-intake ]; then
  case ${SC_PI_INTAKE_USB_FIXTURE:-1} in
    exfat) append="$append smoothie_control.intake_usb_fixture=exfat" ;;
    *) append="$append smoothie_control.intake_usb_fixture=1" ;;
  esac
fi
disk="file=$CACHE/disk.img,if=none,id=d0,format=raw"
if [ $persist = 1 ]; then
  [ -e "$CACHE/data.qcow2" ] || qemu-img create -q -f qcow2 -b "$CACHE/disk.img" -F raw "$CACHE/data.qcow2"
  disk="file=$CACHE/data.qcow2,if=none,id=d0,format=qcow2"
else disk="$disk,snapshot=on"; fi
args=(-M virt -cpu cortex-a72 -smp "$cpus" -m 1024 -kernel "$CACHE/vmlinuz" -initrd "$CACHE/initrd.img" -append "$append"
  -drive "$disk" -device virtio-blk-pci,drive=d0
  -device "virtio-gpu-pci,edid=on,xres=$w,yres=$h" -device virtio-tablet-pci -device virtio-keyboard-pci)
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
