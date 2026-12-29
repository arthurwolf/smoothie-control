#!/usr/bin/env bash
# Assembles the Smoothie Control Raspberry Pi image without root, loop devices or mounts (runs only inside an ni-build job on ni-vm):
#   base Raspberry Pi OS Lite arm64 (cached download) -> rootfs extracted with debugfs under fakeroot -> overlay + binary + user + services
#   -> ext4 rebuilt with mkfs.ext4 -d -> three partitions: bootfs (FAT), rootfs (ext4, mounted read-only), scdata (ext4, writable) -> .img.xz
# Prerequisite: the aarch64 binary at host-output/frame_dump (native/host-linux/build_aarch64.sh). The image stays in the artifact directory. Only metadata returns via host-output.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
data_mib=${SC_PI_DATA_MIB:-384}
if ! [[ "$data_mib" =~ ^[1-9][0-9]{2,4}$ ]] || (( data_mib < 384 || data_mib > 32768 )); then
    echo 'SC_PI_DATA_MIB must be a whole number from 384 through 32768' >&2
    exit 64
fi
HERE=distribution/pi-image; BIN=host-output/frame_dump; test -x "$BIN" || test -f "$BIN" || { echo "missing $BIN" >&2; exit 65; }
readelf -h "$BIN" | awk '/Machine:.*AArch64/ { found=1 } END { exit !found }' ||
    { echo "Pi image requires an AArch64 executable" >&2; exit 65; }
sha256sum "$BIN" > host-output/smoothie-control-binary.sha256
export SC_PI_PLUGIN_RUNNER=${SC_PI_PLUGIN_RUNNER:-0}
case "$SC_PI_PLUGIN_RUNNER" in
    0) ;;
    1)
        test -x host-output/smoothie-plugin-guest && test -s host-output/wamr-license || exit 65
        LC_ALL=C readelf -h host-output/smoothie-plugin-guest |
            awk '/Machine:.*AArch64/ { found=1 } END { exit !found }'
        ;;
    *) exit 64 ;;
esac
export PATH=$PATH:/usr/sbin:/sbin
export TZ=UTC
export SOURCE_DATE_EPOCH=1791244800 # Raspberry Pi OS base release date.
T=/data/smoothie-control-pi-cache; CACHE=$T/base; MT=${SC_MTOOLS_BIN:-$T/mtools-root/usr/bin}
test -x "$MT/mcopy" || { echo "FAT tool mcopy is unavailable. Set SC_MTOOLS_BIN to its tool directory." >&2; exit 69; }
BASE_URL=https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2026-10-06/2026-10-06-raspios-trixie-arm64-lite.img.xz
BASE_SHA256=483db18a48da399b5b7022ffae9a07bc6d99daab30e593aedac09b69ff422843
base_archive="$CACHE/base.img.xz"
archive_name=smoothie-control-pi.img.xz
export SC_PI_BASE_VARIANT=${SC_PI_BASE_VARIANT:-lite}
case "$SC_PI_BASE_VARIANT" in
    lite) ;;
    desktop)
        BASE_URL=https://downloads.raspberrypi.com/raspios_arm64/images/raspios_arm64-2026-10-06/2026-10-06-raspios-trixie-arm64.img.xz
        BASE_SHA256=976766570bee2aaf3047dd78649cfe82abb8fe9687b7f15030cd533ba4e9f7a9
        base_archive="$CACHE/base-desktop-2026-10-06.img.xz"
        archive_name=smoothie-control-pi-desktop.img.xz
        ;;
    *) echo 'SC_PI_BASE_VARIANT must be lite or desktop' >&2; exit 64 ;;
esac
test "$(findmnt -n -o TARGET /data)" = /data || { echo '/data is not mounted' >&2; exit 65; }
W=/data/smoothie-control-pi-image-work-$$
if mkdir "$T" 2>/dev/null; then touch "$T/.scratch-reaper"; fi
test -d "$T" && test ! -L "$T" || exit 65
mkdir -p "$CACHE"
mkdir "$W"
touch "$W/.scratch-reaper"
cleanup_image_work() {
    [[ "$W" == "/data/smoothie-control-pi-image-work-$$" && -f "$W/.scratch-reaper" && ! -L "$W" ]] || return
    local launcher resolved
    for launcher in codex claude smoothie-control; do
        launcher=$(command -v "$launcher" || true)
        [ -n "$launcher" ] || continue
        resolved=$(readlink -f "$launcher" || true)
        [[ "$resolved" != "$W" && "$resolved" != "$W/"* ]] || return
    done
    rm -rf -- "$W"
}
trap cleanup_image_work EXIT
awk '{print $1}' host-output/smoothie-control-binary.sha256 > "$W/panel-binary.sha256"
# Validate and stage the complete SD layout before assembling the disk.
font_source=${SC_PI_LVGL_FONT_SOURCE:-}
if [ -z "$font_source" ] && [ -d /data/smoothie-control-esp32-validation-deps-20261013/managed-components-cache ]; then
    font_source=$(find /data/smoothie-control-esp32-validation-deps-20261013/managed-components-cache \
        -type d -path '*/lvgl__lvgl_9.2.2_*/src/font' -print -quit)
fi
if [ -z "$font_source" ]; then
    lvgl_commit=7f07a129e8d77f4984fff8e623fd5be18ff42e74 # v9.2.2
    lvgl_sha256=8a5e30223fd5b08cdeccb060f45b37a29868d6b1fdfc5bdbdf0dd89aaefb5a0e
    curl -fsSL --retry 2 -m 180 "https://codeload.github.com/lvgl/lvgl/tar.gz/$lvgl_commit" -o "$W/lvgl.tar.gz"
    printf '%s  %s\n' "$lvgl_sha256" "$W/lvgl.tar.gz" | sha256sum -c -
    tar -xzf "$W/lvgl.tar.gz" -C "$W" "lvgl-$lvgl_commit/src/font"
    font_source="$W/lvgl-$lvgl_commit/src/font"
fi
test -d "$font_source" || { echo "SC_PI_LVGL_FONT_SOURCE does not point to a directory: $font_source" >&2; exit 65; }
python3 firmware/tools/generate_sd_fonts.py --lvgl-fonts "$font_source" \
    --symbol-font /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf --out "$W/sd-fonts"
python3 firmware/tools/build_sd_content.py --no-packs --out "$W/data/sd" --fonts "$W/sd-fonts"
if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
    source "$HERE/plugin_guest.sh"
    stage_plugin_guest "$W/data/sd"
elif [ -e "$W/data/sd/data/screens/src/plugin-hello" ]; then
    echo "Reference plugin found in a standard image" >&2
    exit 65
fi
test -f "$W/data/sd/data/screens/src/shared/device-v1/responsive/ethernet.yaml"
# Store the digest of the staged bytes on the read-only partition, separately
# from the writable interface tree.
(
    cd "$W/data/sd"
    {
        find data/screens/src -type f -name '*.yaml' -print0
        if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
            printf '%s\0' data/screens/src/plugin-hello/plugins/hello.wasm
        fi
    } | LC_ALL=C sort -z | xargs -0 -r sha256sum
) > "$W/screen-sources.sha256"
test -s "$W/screen-sources.sha256"
test "$(stat -c %s "$W/screen-sources.sha256")" -le 1048576 ||
    { echo "Packaged source manifest exceeds the panel's 1 MiB limit" >&2; exit 65; }
if [ ! -s "$base_archive" ]; then
    curl -fsSL -m 1800 "$BASE_URL" -o "$W/base.img.xz"
    printf '%s  %s\n' "$BASE_SHA256" "$W/base.img.xz" | sha256sum -c -
    mv "$W/base.img.xz" "$base_archive"
fi
printf '%s  %s\n' "$BASE_SHA256" "$base_archive" > host-output/base.sha256
sha256sum -c host-output/base.sha256
xz -dc "$base_archive" > "$W/base.img"
# partition geometry of the base image (sectors of 512 bytes)
read -r s1 n1 < <(sfdisk -d "$W/base.img" | sed -n 's/.*img1 *: start= *\([0-9]*\), size= *\([0-9]*\),.*/\1 \2/p')
read -r s2 n2 < <(sfdisk -d "$W/base.img" | sed -n 's/.*img2 *: start= *\([0-9]*\), size= *\([0-9]*\),.*/\1 \2/p')
echo "base boot start=$s1 size=$n1 root start=$s2 size=$n2"
dd if="$W/base.img" of="$W/boot.img" bs=4M iflag=skip_bytes,count_bytes skip="$((s1*512))" count="$((n1*512))" status=none
dd if="$W/base.img" of="$W/root.img" bs=4M iflag=skip_bytes,count_bytes skip="$((s2*512))" count="$((n2*512))" status=none
rm -f "$W/base.img"
export MTOOLS_SKIP_CHECK=1
# --- boot partition: kernel command line (read-only root, quiet, no first-boot resize) and config.txt
"$MT/mcopy" -i "$W/boot.img" ::cmdline.txt "$W/cmdline.txt"
tr -d '\n' < "$W/cmdline.txt" | sed -e 's# init=[^ ]*##' -e 's# resize##' -e 's# *$##' > "$W/cmdline.one"; mv "$W/cmdline.one" "$W/cmdline.txt"
printf ' ro quiet loglevel=0 fsck.repair=yes vt.global_cursor_default=0 consoleblank=0 systemd.show_status=0\n' | tr -d '\n' >> "$W/cmdline.txt"; echo >> "$W/cmdline.txt"
sed -i 's/PARTUUID=[0-9a-f]*-02/PARTUUID=5c0de001-02/' "$W/cmdline.txt"
touch -d "@$SOURCE_DATE_EPOCH" "$W/cmdline.txt"
"$MT/mcopy" -m -o -i "$W/boot.img" "$W/cmdline.txt" ::cmdline.txt
"$MT/mcopy" -i "$W/boot.img" ::config.txt "$W/config.txt"; cat "$HERE/overlay/boot/firmware/config.sc.txt" >> "$W/config.txt"
touch -d "@$SOURCE_DATE_EPOCH" "$W/config.txt"
"$MT/mcopy" -m -o -i "$W/boot.img" "$W/config.txt" ::config.txt
# --- root filesystem, all inside one fakeroot session so ownership stays root:root
cat > "$W/rootfs.sh" <<'IN'
set -euo pipefail
R=$1; W=$2; HERE=$3; BIN=$4; THEMES=$5
source "$HERE/ext4.sh"
mkdir -p "$R"; debugfs -R "rdump / $R" "$W/root.img" >/dev/null 2>"$W/debugfs.err" || { head "$W/debugfs.err"; exit 1; }
cp -a "$HERE/overlay/etc" "$HERE/overlay/usr" "$R/"
if [ "$SC_PI_BASE_VARIANT" = desktop ]; then
    test -x "$R/usr/bin/labwc" ||
        { echo 'Desktop base is missing the labwc compositor' >&2; exit 65; }
    test -x "$R/usr/bin/zenity" ||
        { echo 'Desktop base is missing the recovery dialog tool' >&2; exit 65; }
    # Let the panel boot chooser own seat startup on both base variants.
    ln -sfn /lib/systemd/system/multi-user.target "$R/etc/systemd/system/default.target"
    ln -sfn /dev/null "$R/etc/systemd/system/display-manager.service"
    ln -sfn /dev/null "$R/etc/systemd/system/lightdm.service"
fi
chown 0:0 "$R/usr/bin/smoothie-boot-default" "$R/usr/libexec/smoothie-boot-gate" "$R/usr/libexec/smoothie-boot-select"
chmod 0755 "$R/usr/bin/smoothie-boot-default" "$R/usr/libexec/smoothie-boot-gate" "$R/usr/libexec/smoothie-boot-select"
chmod 0755 "$R/usr/bin/smoothie-panel-diagnostics"
chown 0:0 "$R/usr/libexec/smoothie-diagnostics-page"
chmod 0755 "$R/usr/libexec/smoothie-diagnostics-page"
chown 0:0 "$R/usr/libexec/smoothie-panel-poweroff" "$R/etc/sudoers.d/smoothie-power"
chmod 0755 "$R/usr/libexec/smoothie-panel-poweroff"
chmod 0440 "$R/etc/sudoers.d/smoothie-power"
chmod 0755 "$R/usr/bin/smoothie-return"
chmod 0755 "$R/usr/bin/smoothie-exit-to-desktop"
chmod 0755 "$R/usr/libexec/smoothie-switch-display"
chmod 0755 "$R/usr/libexec/smoothie-control-start"
mkdir -p "$R/media"
ln -s /run/smoothie-media "$R/media/smoothie"
test -x "$R/usr/bin/python3" && test -x "$R/usr/bin/smoothie-import-program" ||
    { echo "Pi image is missing the executable program importer or its Python interpreter" >&2; exit 65; }
test -x "$R/usr/bin/smoothie-review-program" ||
    { echo "Pi image is missing the executable program review command" >&2; exit 65; }
test -x "$R/usr/bin/nmcli" && test -x "$R/usr/bin/busctl" ||
    { echo "Pi image is missing the NetworkManager command or applied-state reader" >&2; exit 65; }
test -x "$R/usr/bin/aplay" && test -e "$R/usr/lib/aarch64-linux-gnu/libasound.so.2" &&
    test -f "$R/usr/share/alsa/alsa.conf" ||
    { echo "Pi image is missing the audio player, library or configuration" >&2; exit 65; }
install -m 0755 "$BIN" "$R/usr/bin/smoothie-control"
if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
    install -o 0 -g 0 -m 0755 "${BIN%/*}/smoothie-plugin-guest" "$R/usr/libexec/smoothie-plugin-guest"
    install -D -o 0 -g 0 -m 0644 "${BIN%/*}/wamr-license" "$R/usr/share/doc/smoothie-plugin-guest/copyright"
fi
chown 0:0 "$R/usr/libexec/smoothie-pi-network"
chmod 0755 "$R/usr/libexec/smoothie-pi-network"
chown 0:0 "$R/usr/libexec/smoothie-pi-hostname"
chmod 0755 "$R/usr/libexec/smoothie-pi-hostname"
chmod 0755 "$R/usr/libexec/smoothie-login-host-key"
chmod 0755 "$R/etc" "$R/etc/sudoers.d"
chown 0:0 "$R/etc/sudoers.d/smoothie" "$R/etc/sudoers.d/smoothie-network"
chmod 0440 "$R/etc/sudoers.d/smoothie" "$R/etc/sudoers.d/smoothie-network"
chown 0:0 "$R/usr/bin/sudo"
chmod 4755 "$R/usr/bin/sudo"
ln -sfn /run/NetworkManager/resolv.conf "$R/etc/resolv.conf"
test -x "$R/usr/bin/timedatectl" ||
    { echo "Pi image is missing the clock synchronization status reader" >&2; exit 65; }
test -s "$R/usr/share/zoneinfo/zone.tab"
test -s "$R/usr/share/zoneinfo/Etc/UTC"
ln -sfn /data/time-zone/localtime "$R/etc/localtime"
mkdir -p "$R/usr/share/smoothie-control/themes"; cp "$THEMES"/*.yaml "$R/usr/share/smoothie-control/themes/"
test -x "$R/usr/bin/findmnt"
chmod 0644 "$R/usr/share/smoothie-control/storage-unavailable.yaml"
install -m 0644 "$W/screen-sources.sha256" "$R/usr/share/smoothie-control/screen-sources.sha256"
install -m 0644 "$W/panel-binary.sha256" "$R/usr/share/smoothie-control/panel-binary.sha256"
mkdir -p "$R/data" "$R/etc/systemd/system/multi-user.target.wants"
ln -sf ../smoothie-boot.service "$R/etc/systemd/system/multi-user.target.wants/smoothie-boot.service"
# The panel needs the base distribution's device groups, including sound output.
for group in video render input dialout audio; do
    grep -q "^${group}:" "$R/etc/group" || { echo "Base image lacks the $group group" >&2; exit 65; }
done
# Choose a free system UID and GID so the panel cannot inherit a base OS account.
if grep -q '^smoothie:' "$R/etc/passwd" "$R/etc/group" "$R/etc/shadow"; then
    echo 'Base image already defines the smoothie account or group' >&2
    exit 65
fi
id=$(awk -F: '{used[$3] = 1} END {for (id = 999; id >= 100; --id) if (!(id in used)) {print id; exit}}' "$R/etc/passwd" "$R/etc/group")
test -n "$id" || { echo 'No free system UID and GID for smoothie' >&2; exit 65; }
printf 'smoothie:x:%s:%s:Smoothie Control:/data/home:/bin/bash\n' "$id" "$id" >> "$R/etc/passwd"
printf 'smoothie:x:%s:\n' "$id" >> "$R/etc/group"
echo 'smoothie:!:20000::::::' >> "$R/etc/shadow"
install -d -m 0700 "$W/data/login"
mv "$R/etc/shadow" "$W/data/login/shadow"
chmod 0600 "$W/data/login/shadow"
ln -s /data/login/shadow "$R/etc/shadow"
chmod 0600 "$R/etc/shadow-" 2>/dev/null || test ! -e "$R/etc/shadow-"
ln -sf ../smoothie-login-ssh.service "$R/etc/systemd/system/multi-user.target.wants/smoothie-login-ssh.service"
printf '%s\n' "$id" > "$W/smoothie-id"
# no first-boot user wizard or auto-resize: the image is configured and the root is read-only
for u in userconfig.service rpi-resize-root.service raspi-config.service rpi-resize.service rpi-resize-swap-file.service rpi-setup-loop@.service \
  systemd-growfs-root.service systemd-growfs@.service cloud-init-local.service cloud-init-network.service cloud-init-main.service cloud-init.service \
  cloud-config.service cloud-final.service cloud-init-hotplugd.socket rpi-eeprom-update.service systemd-zram-setup@.service console-setup.service keyboard-setup.service \
  NetworkManager-wait-online.service systemd-networkd-wait-online.service apt-daily.timer apt-daily-upgrade.timer man-db.timer e2scrub_all.timer fstrim.timer dphys-swapfile.service \
  triggerhappy.service avahi-daemon.service avahi-daemon.socket bluetooth.service ModemManager.service ssh.service ssh.socket sshswitch.service; do ln -sf /dev/null "$R/etc/systemd/system/$u"; done
rm -f "$R/etc/ssh/sshd_not_to_be_run"
# The e2fsprogs archive importer drops extended attributes. Keep directory
# import for the OS tree so it retains capabilities and permissions.
mkfs.ext4 -q -F -L rootfs -U 9cf8866f-4c67-45ab-992b-a2e65f7f248c \
    -E hash_seed=045dfd61-bca0-42fa-b2d5-ae79ddda63ba \
    -d "$R" "$W/root.new" "$(( $(stat -c %s "$W/root.img") / 1024 ))k"
python3 "$HERE/normalize_ext4_times.py" "$W/root.new" "$SOURCE_DATE_EPOCH"
IN
fakeroot bash "$W/rootfs.sh" "$W/rootfs" "$W" "$PWD/$HERE" "$PWD/$BIN" "$PWD/themes"
debugfs -R "dump /usr/bin/smoothie-control $W/packaged-smoothie-control" "$W/root.new" >/dev/null
cmp "$BIN" "$W/packaged-smoothie-control"
debugfs -R "dump /usr/libexec/smoothie-control-start $W/packaged-smoothie-control-start" "$W/root.new" >/dev/null
cmp "$HERE/overlay/usr/libexec/smoothie-control-start" "$W/packaged-smoothie-control-start"
debugfs -R "dump /usr/libexec/smoothie-touch-axes $W/packaged-smoothie-touch-axes" "$W/root.new" >/dev/null
cmp "$HERE/overlay/usr/libexec/smoothie-touch-axes" "$W/packaged-smoothie-touch-axes"
helpers=(smoothie-pi-hostname smoothie-pi-network smoothie-diagnostics-page smoothie-panel-poweroff)
if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
    helpers+=(smoothie-plugin-guest)
    debugfs -R "dump /usr/share/doc/smoothie-plugin-guest/copyright $W/packaged-wamr-license" "$W/root.new" >/dev/null
    cmp host-output/wamr-license "$W/packaged-wamr-license"
fi
for helper in "${helpers[@]}"; do
    debugfs -R "dump /usr/libexec/$helper $W/packaged-$helper" "$W/root.new" >/dev/null
    if [ "$helper" = smoothie-plugin-guest ]; then
        cmp "host-output/$helper" "$W/packaged-$helper"
    else
        cmp "$HERE/overlay/usr/libexec/$helper" "$W/packaged-$helper"
    fi
    LC_ALL=C debugfs -R "stat /usr/libexec/$helper" "$W/root.new" 2>/dev/null |
    awk '/Type: regular/ && /Mode: +0755 / { executable=1 }
         /^User:/ && $2 == 0 && $4 == 0 { root_owned=1 }
         END { exit !(executable && root_owned) }'
done
LC_ALL=C debugfs -R 'stat /usr/libexec/smoothie-control-start' "$W/root.new" 2>/dev/null |
    grep -Eq 'Type: regular[[:space:]]+Mode:[[:space:]]+0755([[:space:]]|$)'
debugfs -R "dump /usr/share/smoothie-control/panel-binary.sha256 $W/packaged-panel-binary.sha256" "$W/root.new" >/dev/null
sha256sum "$W/packaged-smoothie-control" | awk '{print $1}' | cmp - "$W/packaged-panel-binary.sha256"
debugfs -R "dump /usr/share/smoothie-control/screen-sources.sha256 $W/packaged-screen-sources.sha256" "$W/root.new" >/dev/null
cmp "$W/screen-sources.sha256" "$W/packaged-screen-sources.sha256"
(cd "$W/data/sd" && sha256sum --check --quiet "$W/packaged-screen-sources.sha256")
sha256sum "$W/packaged-screen-sources.sha256" | awk '{print $1}' > host-output/screen-sources.sha256
debugfs -R "dump /usr/bin/smoothie-import-program $W/packaged-import-program" "$W/root.new" >/dev/null
cmp "$HERE/overlay/usr/bin/smoothie-import-program" "$W/packaged-import-program"
for media_file in \
    etc/udev/rules.d/90-smoothie-backlight.rules \
    etc/udev/rules.d/99-smoothie-program-media.rules \
    etc/systemd/system/smoothie-program-media@.service \
    usr/libexec/smoothie-program-media; do
    readback="$W/packaged-${media_file##*/}"
    debugfs -R "dump /$media_file $readback" "$W/root.new" >/dev/null
    cmp "$HERE/overlay/$media_file" "$readback"
done
LC_ALL=C debugfs -R 'stat /media/smoothie' "$W/root.new" 2>/dev/null |
    grep -Fxq 'Fast link dest: "/run/smoothie-media"'
debugfs -R "dump /usr/bin/smoothie-review-program $W/packaged-review-program" "$W/root.new" >/dev/null
cmp "$HERE/overlay/usr/bin/smoothie-review-program" "$W/packaged-review-program"
debugfs -R "dump /usr/bin/smoothie-panel-diagnostics $W/packaged-panel-diagnostics" "$W/root.new" >/dev/null
cmp "$HERE/overlay/usr/bin/smoothie-panel-diagnostics" "$W/packaged-panel-diagnostics"
LC_ALL=C debugfs -R 'stat /usr/bin/smoothie-panel-diagnostics' "$W/root.new" 2>/dev/null |
    grep -Eq 'Type: regular[[:space:]]+Mode:[[:space:]]+0755([[:space:]]|$)'
for mode_file in usr/share/smoothie-control/storage-unavailable.yaml etc/systemd/system/smoothie-storage-recovery.service \
    usr/libexec/smoothie-boot-gate usr/libexec/smoothie-boot-select etc/systemd/system/smoothie-boot.service etc/tmpfiles.d/smoothie-display-mode.conf usr/libexec/smoothie-switch-display \
    etc/systemd/system/smoothie-return.service etc/systemd/system/smoothie-desktop.service \
    etc/sudoers.d/smoothie etc/sudoers.d/smoothie-power usr/bin/smoothie-boot-default usr/bin/smoothie-return usr/bin/smoothie-exit-to-desktop \
    etc/systemd/system/smoothie-return-error.service usr/libexec/smoothie-show-return-error \
    etc/systemd/system/smoothie-hostname.service etc/systemd/system/NetworkManager.service.d/smoothie-hostname.conf \
    etc/NetworkManager/conf.d/90-smoothie-control.conf usr/share/applications/smoothie-return.desktop; do
    readback="$W/packaged-${mode_file##*/}"
    debugfs -R "dump /$mode_file $readback" "$W/root.new" >/dev/null
    cmp "$HERE/overlay/$mode_file" "$readback"
done
for executable in usr/libexec/smoothie-boot-select usr/libexec/smoothie-boot-gate usr/bin/smoothie-boot-default usr/bin/smoothie-return usr/bin/smoothie-exit-to-desktop usr/libexec/smoothie-switch-display; do
    LC_ALL=C debugfs -R "stat /$executable" "$W/root.new" 2>/dev/null |
        grep -Eq 'Type: regular[[:space:]]+Mode:[[:space:]]+0755([[:space:]]|$)'
done
for policy in etc/sudoers.d/smoothie etc/sudoers.d/smoothie-network etc/sudoers.d/smoothie-power; do
    LC_ALL=C debugfs -R "stat /$policy" "$W/root.new" 2>/dev/null |
        awk '/Type: regular/ && /Mode: +0440 / { safe_mode=1 }
             /^User:/ && $2 == 0 && $4 == 0 { root_owned=1 }
             END { exit !(safe_mode && root_owned) }'
done
debugfs -R "dump /etc/smoothie-control/sshd_config $W/packaged-sshd-config" "$W/root.new" >/dev/null
cmp "$HERE/overlay/etc/smoothie-control/sshd_config" "$W/packaged-sshd-config"
grep -Fxq 'Subsystem sftp internal-sftp' "$W/packaged-sshd-config"
# --- data partition (writable): interface content, boot default, and saved state
mkdir -p "$W/data/home" "$W/data/state"; echo smoothie-control > "$W/data/boot-default"
install -d -m 0700 "$W/data/programs"
printf 'pi:choose-interface\n' > "$W/data/state/interface"
chmod 0700 "$W/data/state"
install -d -m 0700 "$W/data/network-connections"
install -d -m 0700 "$W/data/hostname"
install -d -m 0755 "$W/data/time-zone"
ln -s /usr/share/zoneinfo/Etc/UTC "$W/data/time-zone/localtime"
test -f "$W/data/sd/data/screens/src/shared/device-v1/responsive/interfaces.yaml" || { echo "staged SD tree lacks the shared interface chooser" >&2; exit 1; }
program_screen=sd/data/screens/src/shared/device-v1/responsive/local-programs.yaml
test -s "$W/data/$program_screen" || { echo "staged SD tree lacks the local program list" >&2; exit 65; }
mounted_programs_screen=sd/data/screens/src/shared/device-v1/responsive/mounted-programs.yaml
test -s "$W/data/$mounted_programs_screen" || { echo "staged SD tree lacks the mounted program picker" >&2; exit 65; }
ls "$W/data/sd/data/screens/src" | tee host-output/sd-interfaces.txt
du -sh "$W/data/sd" | tee host-output/sd-size.txt
fakeroot bash -ec '
    source "$4"
    chown 0:0 "$1" "$1/network-connections" "$1/hostname" "$1/login" "$1/login/shadow" "$1/time-zone"
    chown -h 0:0 "$1/time-zone/localtime"
    chown 0:0 "$1/boot-default"
    chmod 0755 "$1"
    chmod 0644 "$1/boot-default"
    chown -R "$3:$3" "$1/home" "$1/state" "$1/sd" "$1/programs"
    build_ext4 "$1" "$2" scdata "${5}M" \
        cb076c2c-cdaa-491c-960c-f569658ffbe8 58852f54-4456-4878-a323-2241a70b55ed
' bash "$W/data" "$W/data.img" "$(cat "$W/smoothie-id")" "$PWD/$HERE/ext4.sh" "$data_mib"
LC_ALL=C debugfs -R 'stat /etc/localtime' "$W/root.new" 2>/dev/null | grep -F '"/data/time-zone/localtime"'
LC_ALL=C debugfs -R 'stat /time-zone/localtime' "$W/data.img" 2>/dev/null | grep -F '"/usr/share/zoneinfo/Etc/UTC"'
LC_ALL=C debugfs -R 'stat /time-zone' "$W/data.img" 2>/dev/null |
    awk '/Type: directory/ && /Mode: +0755/ { directory=1 }
         /^User:/ && $2 == 0 && $4 == 0 { root_owned=1 }
         END { exit !(directory && root_owned) }'
LC_ALL=C debugfs -R 'stat /hostname' "$W/data.img" 2>/dev/null |
    awk '/Type: directory/ && /Mode: +0700/ { private_directory=1 }
         /^User:/ && $2 == 0 && $4 == 0 { root_owned=1 }
         END { exit !(private_directory && root_owned) }'
mkdir -p "$W/manifest-readback/data/screens"
debugfs -R "rdump /sd/data/screens/src $W/manifest-readback/data/screens" "$W/data.img" >/dev/null
(cd "$W/manifest-readback" && sha256sum --check --quiet "$W/packaged-screen-sources.sha256")
if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
    for member in interface.yaml package.yaml home.yaml plugins/hello.wasm; do
        cmp "demos/plugin-hello/$member" "$W/manifest-readback/data/screens/src/plugin-hello/$member"
    done
    (
        cd "$W"
        sha256sum packaged-smoothie-control packaged-smoothie-plugin-guest packaged-screen-sources.sha256
        cd manifest-readback
        sha256sum data/screens/src/plugin-hello/plugins/hello.wasm
    ) > host-output/plugin-guest.sha256
fi
for family in cnc printer laser; do
    cmp "examples/interface-sets/$family/settings.yaml" "$W/manifest-readback/data/screens/src/$family/settings.yaml"
done
for asset in gestures-v1/{settings,favorites,favorite-settings}.yaml device-v1/responsive/storage.yaml icons/star.png; do
    cmp "examples/shared-screens/$asset" "$W/manifest-readback/data/screens/src/shared/$asset"
done
LC_ALL=C debugfs -R 'stat /programs' "$W/data.img" 2>/dev/null |
    awk -v owner="$(cat "$W/smoothie-id")" '
        /Type: directory/ && /Mode: +0700/ { private_directory = 1 }
        /^User:/ && $2 == owner && $4 == owner { owned_by_smoothie = 1 }
        END { exit !(private_directory && owned_by_smoothie) }
    ' || { echo "Packaged program library is missing or has incorrect ownership or permissions" >&2; exit 65; }
debugfs -R "dump /$program_screen $W/packaged-local-programs.yaml" "$W/data.img" >/dev/null
cmp "$W/data/$program_screen" "$W/packaged-local-programs.yaml"
sha256sum "$W/packaged-local-programs.yaml" | awk '{print $1}' > host-output/local-programs-screen.sha256
debugfs -R "dump /$mounted_programs_screen $W/packaged-mounted-programs.yaml" "$W/data.img" >/dev/null
cmp "$W/data/$mounted_programs_screen" "$W/packaged-mounted-programs.yaml"
sha256sum "$W/packaged-mounted-programs.yaml" | awk '{print $1}' > host-output/mounted-programs-screen.sha256
debugfs -R "dump /state/interface $W/packaged-interface" "$W/data.img" >/dev/null
cmp "$W/data/state/interface" "$W/packaged-interface"
for page in pi-first-boot controller-profile pi-travel pi-hostname pi-zone pi-startup pi-data-storage pi-diagnostics pi-audio pi-recovery-setup display-settings pi-orientation; do
    relative="device-v1/responsive/$page.yaml"
    debugfs -R "dump /sd/data/screens/src/shared/$relative $W/packaged-$page.yaml" "$W/data.img" >/dev/null
    cmp "examples/shared-screens/$relative" "$W/packaged-$page.yaml"
    sha256sum "$W/packaged-$page.yaml" | awk '{print $1}' > "host-output/$page.sha256"
done
for family in cnc printer laser; do
    connection_screen="sd/data/screens/src/$family/connection.yaml"
    debugfs -R "dump /$connection_screen $W/packaged-$family-connection.yaml" "$W/data.img" >/dev/null
    cmp "examples/interface-sets/$family/connection.yaml" "$W/packaged-$family-connection.yaml"
done
e2label "$W/root.new"; e2fsck -fn "$W/root.new" | tail -1; e2fsck -fn "$W/data.img" | tail -1
LC_ALL=C dumpe2fs -h "$W/data.img" 2>/dev/null | awk '
    /^Block count:/ { total = $3 }
    /^Reserved block count:/ { reserved = $4; has_reserved = 1 }
    /^Free blocks:/ { free = $3 }
    /^Block size:/ { size = $3 }
    /^Free inodes:/ { inodes = $3 }
    END {
        if (total <= 0 || size <= 0 || !has_reserved || free > total || free <= reserved || inodes <= 0) exit 1
        printf "{\"total_bytes\":%.0f,\"free_bytes\":%.0f,\"available_bytes\":%.0f,\"free_inodes\":%.0f}\n",
            total * size, free * size, (free - reserved) * size, inodes
    }
' | tee host-output/scdata-capacity.json
# --- assemble: MBR, bootfs 512 MiB (FAT label kept), rootfs, scdata
(cd "$W" && sha256sum boot.img root.new data.img) > host-output/partition-images.sha256
bs=$(( $(stat -c %s "$W/boot.img") / 512 )); rs=$(( $(stat -c %s "$W/root.new") / 512 )); ds=$(( $(stat -c %s "$W/data.img") / 512 ))
p1=8192; p2=$(( p1 + bs )); p3=$(( p2 + rs ))
total=$(( p3 + ds + 2048 ))
truncate -s $(( total * 512 )) "$W/out.img"
printf 'label: dos\nlabel-id: 0x5c0de001\n%s : start=%d, size=%d, type=c\n%s : start=%d, size=%d, type=83\n%s : start=%d, size=%d, type=83\n' out.img1 $p1 $bs out.img2 $p2 $rs out.img3 $p3 $ds | sfdisk -q "$W/out.img"
dd if="$W/boot.img" of="$W/out.img" bs=4M oflag=seek_bytes seek="$((p1*512))" conv=notrunc status=none
dd if="$W/root.new" of="$W/out.img" bs=4M oflag=seek_bytes seek="$((p2*512))" conv=notrunc status=none
dd if="$W/data.img" of="$W/out.img" bs=4M oflag=seek_bytes seek="$((p3*512))" conv=notrunc status=none
sfdisk -d "$W/out.img" | tee host-output/partitions.txt
"$MT/mcopy" -i "$W/out.img@@$((p1*512))" ::cmdline.txt "$W/packaged-cmdline.txt"
cmp "$W/cmdline.txt" "$W/packaged-cmdline.txt"
"$MT/mcopy" -i "$W/out.img@@$((p1*512))" ::config.txt "$W/packaged-config.txt"
cmp "$W/config.txt" "$W/packaged-config.txt"
cat "$W/cmdline.txt" | tee host-output/cmdline.txt
stat -c %s "$W/out.img" > host-output/disk-bytes.txt
sha256sum "$W/out.img" | tee host-output/pi-image.sha256
if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
    awk '{print $1 "  disk.img"}' host-output/pi-image.sha256 >> host-output/plugin-guest.sha256
fi
# ni-build returns only small files, so the compressed image stays on ni-vm (scratch, kept deliberately for flashing and tests)
IMG=${SC_PI_ARTIFACT_DIR:-$T}/images
mkdir -p "$IMG"
archive="$IMG/$archive_name"
# Stage both files under the existing private work directory. Require a
# same-filesystem rename so readers never see an incomplete compressed image.
test "$(stat -c %d "$IMG")" = "$(stat -c %d "$W")" || {
    echo 'Choose an artifact directory on the /data filesystem.' >&2
    exit 65
}
xz -T4 -3 -c "$W/out.img" > "$W/$archive_name"
xz -dc "$W/$archive_name" | cmp - "$W/out.img"
(cd "$W" && sha256sum "$archive_name") > "$W/$archive_name.sha256"
cp "$W/$archive_name.sha256" host-output/
(
    flock -n 9 || { echo 'Another build is publishing this image directory.' >&2; exit 75; }
    mv -T "$W/$archive_name" "$archive"
    mv -T "$W/$archive_name.sha256" "$archive.sha256"
    (cd "$IMG" && sha256sum -c "$archive_name.sha256")
    ls -l "$archive" | tee host-output/image-location.txt
    awk -v file="$archive" '{print $1 "  " file}' host-output/"$archive_name.sha256" | tee host-output/pi-image-xz.sha256
) 9<"$IMG"
