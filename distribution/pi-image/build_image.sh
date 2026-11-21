#!/usr/bin/env bash
# Assembles the Smoothie Control Raspberry Pi image without root, loop devices or mounts (runs only inside an ni-build job on ni-vm):
#   base Raspberry Pi OS Lite arm64 (cached download) -> rootfs extracted with debugfs under fakeroot -> overlay + binary + user + services
#   -> ext4 rebuilt with mkfs.ext4 -d -> three partitions: bootfs (FAT), rootfs (ext4, mounted read-only), scdata (ext4, writable) -> .img.xz
# Prerequisite: the aarch64 binary at host-output/frame_dump (native/host-linux/build_aarch64.sh). Output: host-output/smoothie-control-pi.img.xz
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
HERE=distribution/pi-image; BIN=host-output/frame_dump; test -x "$BIN" || test -f "$BIN" || { echo "missing $BIN" >&2; exit 65; }
export PATH=$PATH:/usr/sbin:/sbin
T=/data/smoothie-control-targets; CACHE=$T/base; MT=$T/mtools-root/usr/bin
BASE_URL=https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2026-10-06/2026-10-06-raspios-trixie-arm64-lite.img.xz
W=/data/smoothie-control-pi-image-work-$$; mkdir -p "$CACHE" "$W"; trap 'rm -rf "$W"' EXIT
[ -s "$CACHE/base.img.xz" ] || { curl -fsSL -m 1800 "$BASE_URL" -o "$CACHE/base.img.xz.part" && mv "$CACHE/base.img.xz.part" "$CACHE/base.img.xz"; }
sha256sum "$CACHE/base.img.xz" | tee host-output/base.sha256
xz -dc "$CACHE/base.img.xz" > "$W/base.img"
# partition geometry of the base image (sectors of 512 bytes)
read -r s1 n1 < <(sfdisk -d "$W/base.img" | sed -n 's/.*img1 *: start= *\([0-9]*\), size= *\([0-9]*\),.*/\1 \2/p')
read -r s2 n2 < <(sfdisk -d "$W/base.img" | sed -n 's/.*img2 *: start= *\([0-9]*\), size= *\([0-9]*\),.*/\1 \2/p')
echo "base boot start=$s1 size=$n1 root start=$s2 size=$n2"
dd if="$W/base.img" of="$W/boot.img" bs=512 skip="$s1" count="$n1" status=none
dd if="$W/base.img" of="$W/root.img" bs=512 skip="$s2" count="$n2" status=none
rm -f "$W/base.img"
export MTOOLS_SKIP_CHECK=1
# --- boot partition: kernel command line (read-only root, quiet, no first-boot resize) and config.txt
"$MT/mcopy" -i "$W/boot.img" ::cmdline.txt "$W/cmdline.txt"
tr -d '\n' < "$W/cmdline.txt" | sed -e 's# init=[^ ]*##' -e 's# resize##' -e 's# *$##' > "$W/cmdline.one"; mv "$W/cmdline.one" "$W/cmdline.txt"
printf ' ro quiet loglevel=0 fsck.repair=yes vt.global_cursor_default=0 consoleblank=0 systemd.show_status=0\n' | tr -d '\n' >> "$W/cmdline.txt"; echo >> "$W/cmdline.txt"
"$MT/mcopy" -o -i "$W/boot.img" "$W/cmdline.txt" ::cmdline.txt
"$MT/mcopy" -i "$W/boot.img" ::config.txt "$W/config.txt"; cat "$HERE/overlay/boot/firmware/config.sc.txt" >> "$W/config.txt"
"$MT/mcopy" -o -i "$W/boot.img" "$W/config.txt" ::config.txt
# --- root filesystem, all inside one fakeroot session so ownership stays root:root
cat > "$W/rootfs.sh" <<'IN'
set -euo pipefail
R=$1; W=$2; HERE=$3; BIN=$4
mkdir -p "$R"; debugfs -R "rdump / $R" "$W/root.img" >/dev/null 2>"$W/debugfs.err" || { head "$W/debugfs.err"; exit 1; }
cp -a "$HERE/overlay/etc" "$HERE/overlay/usr" "$R/"
install -m 0755 "$BIN" "$R/usr/bin/smoothie-control"
mkdir -p "$R/data" "$R/etc/systemd/system/multi-user.target.wants"
ln -sf ../smoothie-control.service "$R/etc/systemd/system/multi-user.target.wants/smoothie-control.service"
ln -sf ../desktop.service "$R/etc/systemd/system/multi-user.target.wants/desktop.service"
# interface user (uid/gid 990), no login shell, no password
grep -q '^smoothie:' "$R/etc/passwd" || echo 'smoothie:x:990:990:Smoothie Control:/data/home:/usr/sbin/nologin' >> "$R/etc/passwd"
grep -q '^smoothie:' "$R/etc/group" || echo 'smoothie:x:990:' >> "$R/etc/group"
grep -q '^smoothie:' "$R/etc/shadow" || echo 'smoothie:!:20000::::::' >> "$R/etc/shadow"
# no first-boot user wizard or auto-resize: the image is configured and the root is read-only
for u in userconfig.service rpi-resize-root.service raspi-config.service; do ln -sf /dev/null "$R/etc/systemd/system/$u"; done
rm -f "$R/etc/ssh/sshd_not_to_be_run"
mkfs.ext4 -q -F -L rootfs -d "$R" "$W/root.new" "$(( $(stat -c %s "$W/root.img") / 1024 ))k"
IN
fakeroot bash "$W/rootfs.sh" "$W/rootfs" "$W" "$PWD/$HERE" "$PWD/$BIN"
# --- data partition (writable): demo interface, boot default, owned by uid 990 via fakeroot
mkdir -p "$W/data/interface" "$W/data/home"; cp -r demos/3d-printer/. "$W/data/interface/"; echo smoothie-control > "$W/data/boot-default"
fakeroot bash -c "chown -R 990:990 '$W/data'; mkfs.ext4 -q -F -L scdata -d '$W/data' '$W/data.img' 256M"
e2label "$W/root.new"; tune2fs -L rootfs "$W/root.new" >/dev/null; e2fsck -fn "$W/root.new" | tail -1; e2fsck -fn "$W/data.img" | tail -1
# --- assemble: MBR, bootfs 512 MiB (FAT label kept), rootfs, scdata
bs=$(( $(stat -c %s "$W/boot.img") / 512 )); rs=$(( $(stat -c %s "$W/root.new") / 512 )); ds=$(( $(stat -c %s "$W/data.img") / 512 ))
p1=8192; p2=$(( p1 + bs )); p3=$(( p2 + rs ))
total=$(( p3 + ds + 2048 ))
truncate -s $(( total * 512 )) "$W/out.img"
printf 'label: dos\nlabel-id: 0x5c0de001\n%s : start=%d, size=%d, type=c\n%s : start=%d, size=%d, type=83\n%s : start=%d, size=%d, type=83\n' out.img1 $p1 $bs out.img2 $p2 $rs out.img3 $p3 $ds | sfdisk -q "$W/out.img"
dd if="$W/boot.img" of="$W/out.img" bs=512 seek=$p1 conv=notrunc status=none
dd if="$W/root.new" of="$W/out.img" bs=512 seek=$p2 conv=notrunc status=none
dd if="$W/data.img" of="$W/out.img" bs=512 seek=$p3 conv=notrunc status=none
sfdisk -d "$W/out.img" | tee host-output/partitions.txt
sed -i 's/PARTUUID=[0-9a-f]*-02/PARTUUID=5c0de001-02/' "$W/cmdline.txt"
"$MT/mcopy" -o -i "$W/out.img@@$((p1*512))" "$W/cmdline.txt" ::cmdline.txt
cat "$W/cmdline.txt" | tee host-output/cmdline.txt
sha256sum "$W/out.img" | tee host-output/pi-image.sha256
# ni-build returns only small files, so the compressed image stays on ni-vm (scratch, kept deliberately for flashing and tests)
IMG=$T/images; mkdir -p "$IMG"; xz -T0 -3 -c "$W/out.img" > "$IMG/smoothie-control-pi.img.xz.part" && mv "$IMG/smoothie-control-pi.img.xz.part" "$IMG/smoothie-control-pi.img.xz"
ls -l "$IMG/smoothie-control-pi.img.xz" | tee host-output/image-location.txt; sha256sum "$IMG/smoothie-control-pi.img.xz" | tee host-output/pi-image-xz.sha256
