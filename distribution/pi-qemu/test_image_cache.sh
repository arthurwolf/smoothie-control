#!/usr/bin/env bash
# Check the actual launcher with an isolated fake disk. No virtual machine
# should start for any of the rejected requests.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
here=$(cd "$(dirname "$0")" && pwd)
test "$(findmnt -n -o TARGET /data)" = /data
work=$(mktemp -d /data/smoothie-control-pi-cache-test-XXXXXXXX)
touch "$work/.scratch-reaper"
export SC_QEMU_CACHE="$work/cache" SC_QEMU_SOURCE="$work/source" SC_PI_BASE_VARIANT=lite
unset SC_QEMU_TEST_SCENARIO
mkdir "$SC_QEMU_CACHE" "$SC_QEMU_SOURCE"
printf 'preserve this backing disk' > "$SC_QEMU_CACHE/disk.img"
printf 'preserve these operator changes' > "$SC_QEMU_CACHE/data.qcow2"
printf 'different disk' | xz -c > "$SC_QEMU_SOURCE/smoothie-control-pi.img.xz"
(cd "$SC_QEMU_CACHE" && sha256sum disk.img data.qcow2) > "$work/initial"
reject() {
    local reason=$1 status=0
    shift
    bash "$here/run.sh" --offline --ephemeral "$@" > "$work/stdout" 2> "$work/stderr" || status=$?
    if [ "$status" = 0 ] || ! grep -Fq "$reason" "$work/stderr"; then
        cat "$work/stderr" >&2
        exit 1
    fi
}
(
    exec 8<"$SC_QEMU_CACHE"
    flock -n 8
    reject "Emulator cache in use" --refresh
)
SC_QEMU_TEST_SCENARIO=arm-checks reject "offline disposable guest" --test "$work/arm" --persist
SC_QEMU_TEST_SCENARIO=pi-damaged-chooser reject "offline disposable guest" --test "$work/damaged" --persist
SC_QEMU_TEST_SCENARIO=pi-first-demo reject "offline disposable guest" --test "$work/first" --persist
SC_QEMU_TEST_SCENARIO=pi-first-printer reject "offline disposable guest" --test "$work/first" --usb-disk "$SC_QEMU_CACHE/disk.img"
SC_QEMU_TEST_SCENARIO=arm-checks reject "offline disposable guest" --test "$work/arm" --usb-disk "$SC_QEMU_CACHE/disk.img"
(
    export SC_QEMU_TEST_SCENARIO=pi-plugin-guest
    unset SC_PI_PLUGIN_FACTORY_SHA256 SC_QEMU_DISK_SHA256
    reject "factory and disposable disk digests" --test "$work/plugin"
    read -r SC_QEMU_DISK_SHA256 _ < "$work/initial"
    export SC_QEMU_DISK_SHA256 SC_PI_PLUGIN_FACTORY_SHA256="$SC_QEMU_DISK_SHA256"
    reject "factory and disposable disk digests" --test "$work/plugin"
    SC_PI_PLUGIN_FACTORY_SHA256=$(printf 'factory' | sha256sum | cut -d' ' -f1)
    reject "offline disposable guest" --test "$work/plugin" --persist
    reject "offline disposable guest" --test "$work/plugin" --usb-disk "$SC_QEMU_CACHE/disk.img"
)
(
    export SC_QEMU_TEST_SCENARIO=pi-install-pack
    unset SC_PI_PACK_SHA256 SC_PI_PACK_FACTORY_SHA256 SC_QEMU_DISK_SHA256
    reject "staged pack digest" --test "$work/pack"
    SC_PI_PACK_SHA256=invalid reject "staged pack digest" --test "$work/pack"
    export SC_PI_PACK_SHA256
    SC_PI_PACK_SHA256=$(printf 'pack' | sha256sum | cut -d' ' -f1)
    reject "factory and disposable disk digests" --test "$work/pack"
    read -r SC_QEMU_DISK_SHA256 _ < "$work/initial"
    export SC_QEMU_DISK_SHA256 SC_PI_PACK_FACTORY_SHA256="$SC_QEMU_DISK_SHA256"
    reject "factory and disposable disk digests" --test "$work/pack"
    SC_PI_PACK_FACTORY_SHA256=$(printf 'factory' | sha256sum | cut -d' ' -f1)
    reject "800x480 display" --test "$work/pack" --size 1024x600
    reject "offline disposable guest" --test "$work/pack" --persist
    reject "offline disposable guest" --test "$work/pack" --usb-disk "$SC_QEMU_CACHE/disk.img"
    SC_QEMU_DISK_SHA256=$SC_PI_PACK_SHA256 reject "raw disk does not match" --test "$work/pack"
)
for action in operator-cancel-unverified operator-pause operator-pause-disabled operator-pause-lost-ack operator-pause-wrong-usb \
              operator-software-stop operator-software-stop-lost-ack operator-software-stop-disabled; do
    SC_QEMU_TEST_SCENARIO="$action" reject "offline USB controller fixture" --test "$work/$action"
done
reject "Automated input requires --ephemeral" --test "$work/automatic" --persist
SC_QEMU_TEST_SCENARIO=keyboard reject "Automated input requires --ephemeral" --test "$work/keys" --persist
reject "persistent panel data" --refresh
(
    export SC_QEMU_CACHE="$work/unsafe"
    mkdir "$SC_QEMU_CACHE"
    for member in disk.img vmlinuz initrd.img data.qcow2; do
        ln -s "$work/cache/disk.img" "$SC_QEMU_CACHE/$member"
        reject "regular emulator cache file: $member"
        unlink "$SC_QEMU_CACHE/$member"
        mkfifo "$SC_QEMU_CACHE/$member"
        reject "regular emulator cache file: $member" --refresh
        unlink "$SC_QEMU_CACHE/$member"
    done
)
(cd "$SC_QEMU_CACHE" && sha256sum --check "$work/initial")
export SC_QEMU_DISK_SHA256=invalid
reject "64 lowercase hexadecimal digits"
SC_QEMU_DISK_SHA256=$(printf 'wrong disk' | sha256sum | cut -d' ' -f1)
reject "raw disk does not match"
(cd "$SC_QEMU_CACHE" && sha256sum --check "$work/initial")
export SC_QEMU_CACHE="$work/fresh"
reject "raw disk does not match"
test ! -e "$SC_QEMU_CACHE/disk.img"
printf '{"type":"result","suite":"pi-image-cache","status":"passed"}\n'
