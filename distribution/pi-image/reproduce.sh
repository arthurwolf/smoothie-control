#!/usr/bin/env bash
set -euo pipefail
export PATH=$PATH:/usr/sbin:/sbin PYTHONDONTWRITEBYTECODE=1
test "$(findmnt -n -o TARGET /data)" = /data
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
case "${1:-}" in
    lite) archive=smoothie-control-pi.img.xz ;;
    desktop) archive=smoothie-control-pi-desktop.img.xz ;;
    *) exit 64 ;;
esac
export SC_PI_BASE_VARIANT="$1" SC_PI_DATA_MIB="${2:?data size required}"
check=${3:-compare}
case "$check" in compare|travel-reboot) ;; *) exit 64 ;; esac
export SC_PI_PLUGIN_RUNNER=0
printer=''
for feature in "${@:4}"; do
  case "$feature" in
    plugin-guest) SC_PI_PLUGIN_RUNNER=1 ;;
    printer-transfer) [ "$check" = travel-reboot ] || exit 64; printer="$feature" ;;
    *) exit 64 ;;
  esac
done
work=$(mktemp -d /data/smoothie-control-pi-reproduce-XXXXXXXX)
touch "$work/.scratch-reaper"
if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
  TMPDIR="$work" python3 -B distribution/pi-image/test_plugin_guest.py
fi
TMPDIR="$work" python3 -B distribution/pi-image/test_collect.py
TMPDIR="$work" python3 -B distribution/pi-image/test_diagnostics.py
TMPDIR="$work" python3 -B distribution/pi-image/test_startup.py
TMPDIR="$work" python3 -B distribution/pi-image/test_display_switch.py
TMPDIR="$work" python3 -B distribution/pi-image/test_missing_storage.py
TMPDIR="$work" python3 -B distribution/pi-image/test_update.py
TMPDIR="$work" python3 -B distribution/pi-image/test_prepare_interface.py
TMPDIR="$work" python3 -B native/host-linux/tests/pi_network_status_test.py TimeZoneTest
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread native/host-linux/tests/pi_backlight_test.cpp -o "$work/backlight-test"
bash native/host-linux/tests/run_pi_records.sh "$work"
bash native/host-linux/tests/run_pi_content_reads.sh "$work"
TMPDIR="$work" bash native/host-linux/tests/run_pi_storage.sh
(cd "$work" && ./backlight-test)
toolchain=arm-gnu-toolchain-11.3.rel1-x86_64-aarch64-none-linux-gnu
curl -fsSL --retry 5 --retry-all-errors --retry-delay 3 -m 900 "https://developer.arm.com/-/media/Files/downloads/gnu/11.3.rel1/binrel/$toolchain.tar.xz" -o "$work/toolchain.tar.xz"
printf '%s  %s\n' 50cdef6c5baddaa00f60502cc8b59cc11065306ae575ad2f51e412a9b2a90364 "$work/toolchain.tar.xz" | sha256sum -c -
tar -xf "$work/toolchain.tar.xz" -C "$work"
source native/host-linux/lvgl_source.sh
prepare_linux_lvgl "$work"
TMPDIR="$work" python3 -B distribution/pi-image/test_prepare_installation.py
mkdir "$work/tools"
# Some workers have only the filesystem readers. Extract missing tools into
# this job's scratch directory without installing anything on the worker.
packages=(mtools=4.0.49-1)
# Probe the pinned compiler on an actual image input. Its arithmetic routines
# can fault on older x86 workers before producing any target code.
if ! (ulimit -c 0; "$work/$toolchain/bin/aarch64-none-linux-gnu-gcc" -std=gnu11 -O1 -w \
    -DLV_CONF_INCLUDE_SIMPLE -Inative/host-linux -I"$SC_LVGL_SOURCE_DIR" -I"$SC_LVGL_SOURCE_DIR/src" \
    -c "$SC_LVGL_SOURCE_DIR/src/libs/tjpgd/tjpgd.c" -o "$work/compiler-check.o") 2>"$work/compiler-check.log"; then
  grep -Fq 'Illegal instruction' "$work/compiler-check.log" || { cat "$work/compiler-check.log" >&2; exit 1; }
  packages+=(qemu-user=1:10.2.1+ds-1ubuntu3.4)
fi
if ! command -v fakeroot >/dev/null; then
  packages+=(fakeroot=1.37.2-1 libfakeroot=1.37.2-1)
fi
if ! command -v sfdisk >/dev/null; then
  packages+=(fdisk=2.41.3-3ubuntu2.4 libfdisk1=2.41.3-3ubuntu2.4)
fi
if [ "$check" = travel-reboot ] && ! command -v depmod >/dev/null; then
  packages+=(kmod=34.2-2ubuntu2)
fi
if [ "$check" = travel-reboot ]; then
  packages+=(exfatprogs=1.3.2-1)
  if [[ "$printer" == printer-transfer ]]; then
    test -x v2-fixture/supervisor && test -x v2-fixture/firmware || exit 64
    command -v socat >/dev/null || packages+=(socat=1.8.1.1-1ubuntu0.1)
  fi
  if ! command -v tesseract >/dev/null || ! tesseract --list-langs | grep -Fxq eng; then
    packages+=(tesseract-ocr=5.5.0-1build1 tesseract-ocr-eng=1:4.1.0-2build1 libtesseract5=5.5.0-1build1 libleptonica6=1.86.0-1)
  fi
fi
(
  cd "$work/tools"
  apt-get download "${packages[@]}"
  for package in ./*.deb; do dpkg-deb -x "$package" extracted; done
)
tools="$work/tools/extracted/usr"
if [ -x "$tools/bin/fakeroot-sysv" ]; then
  cat > "$work/tools/fakeroot" <<'WRAPPER'
#!/usr/bin/env bash
set -eu
prefix=$(dirname "$0")/extracted/usr
exec "$prefix/bin/fakeroot-sysv" -l "$prefix/lib/x86_64-linux-gnu/libfakeroot/libfakeroot-sysv.so" -f "$prefix/bin/faked-sysv" "$@"
WRAPPER
  chmod 0755 "$work/tools/fakeroot"
fi
if [ -x "$tools/bin/kmod" ]; then ln -s "$tools/bin/kmod" "$work/tools/depmod"; fi
export PATH="$work/tools:$tools/sbin:$tools/bin:$PATH"
export LD_LIBRARY_PATH="$tools/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
if [ -x "$tools/bin/qemu-x86_64" ]; then
  export SC_PI_COMPILER_EMULATOR="$tools/bin/qemu-x86_64"
  printf '{"type":"progress","compiler_host":"qemu-x86_64","target":"aarch64"}\n'
fi
if [ -x "$tools/bin/tesseract" ]; then
  export TESSDATA_PREFIX="$tools/share/tesseract-ocr/5/tessdata"
  tesseract --list-langs | grep -Fx eng
fi
fakeroot bash -ec 'test "$(id -u)" = 0'
sfdisk --version
export SC_AARCH64_TOOLCHAIN="$work/$toolchain" SC_PI_LVGL_FONT_SOURCE="$SC_LVGL_SOURCE_DIR/src/font" SC_MTOOLS_BIN="$work/tools/extracted/usr/bin"
root="$PWD"
if [ "$check" = travel-reboot ]; then
  # Exercise the fixture writers before starting either image build.
  TMPDIR="$work" python3 -B distribution/pi-qemu/test_prepare_intake.py
  TMPDIR="$work" python3 -B distribution/pi-qemu/test_prepare_travel.py
  TMPDIR="$work" python3 -B distribution/pi-qemu/test_saved_panel.py
  TMPDIR="$work" python3 -B distribution/pi-qemu/test_semantic_frames.py
  TMPDIR="$work" python3 -B distribution/pi-qemu/test_qualify_pause.py
  bash distribution/pi-qemu/test_image_cache.sh
fi
if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
  source distribution/pi-image/plugin_guest.sh
  prepare_plugin_guest "$work"
fi
for run in first second; do
  mkdir -p "$work/$run/source" "$work/$run/artifacts"
  cp -a "$root/native" "$root/firmware" "$root/contracts" "$root/distribution" "$root/examples" "$root/demos" "$root/themes" "$work/$run/source/"
  cd "$work/$run/source"
  bash native/host-linux/build_aarch64.sh
  if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
    (build_plugin_guest "$work" "$work/$run")
  fi
  export SC_PI_ARTIFACT_DIR="$work/$run/artifacts"
  bash distribution/pi-image/build_image.sh
  sha256sum host-output/frame_dump "$SC_PI_ARTIFACT_DIR/images/$archive" > "$work/$run/hashes"
done
mkdir -p "$root/host-output"
cp "$work/first/hashes" "$root/host-output/first-hashes.txt"
cp "$work/second/hashes" "$root/host-output/second-hashes.txt"
cmp "$work/first/source/host-output/frame_dump" "$work/second/source/host-output/frame_dump"
if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
  for file in smoothie-plugin-guest plugin-guest.sha256; do
    cmp "$work/first/source/host-output/$file" "$work/second/source/host-output/$file"
  done
  cp "$work/first/source/host-output/plugin-guest.sha256" "$root/host-output/"
fi
cmp "$work/first/artifacts/images/$archive" "$work/second/artifacts/images/$archive"
cp "$work/first/artifacts/images/$archive.sha256" "$root/host-output/"
for run in first second; do
  metadata="$work/$run/source/host-output"
  cut -d ' ' -f1 "$metadata/pi-image.sha256" > "$work/$run/raw-digest"
done
cmp "$work/first/raw-digest" "$work/second/raw-digest"
for file in disk-bytes.txt scdata-capacity.json; do
  cmp "$work/first/source/host-output/$file" "$work/second/source/host-output/$file"
  cp "$work/first/source/host-output/$file" "$root/host-output/"
done
cp "$work/first/source/host-output/pi-image.sha256" "$root/host-output/"
if [ "$check" = travel-reboot ]; then
  cd "$root"
  export SC_PI_ARTIFACT_DIR="$work/first/artifacts" SC_PI_QEMU_PACKAGE_CACHE="$work/packages"
  bash distribution/pi-qemu/build_bundle.sh
  export SC_PI_TEST_BINARIES="$work/first/source/host-output"
  for test_name in read_only_machine_access_test display_input_test serial_transport_test network_transport_test pi_favorites_test pi_pack_install_test pi_settings_record_test pi_program_record_test; do
    cmp "$SC_PI_TEST_BINARIES/aarch64-$test_name" "$work/second/source/host-output/aarch64-$test_name"
  done
  (cd "$SC_PI_TEST_BINARIES" && sha256sum aarch64-*_test) > host-output/arm-checks.sha256
  bash distribution/pi-qemu/qualify_travel.sh "$printer"
  test -s host-output/arm-checks.json
  test -s host-output/profile-scan-retired.png
  test -s host-output/operator-v2-discovery.jsonl
  test -s host-output/discovery-ready.png
  test -s host-output/discovery-equipment.png
  for capture in operator-paused operator-reconnected-paused operator-denied cancel-denied identity-rejected profile-usb-candidates profile-usb-draft stop-result stop-denied pi-program-interrupted pi-program-inspected pi-first-demo pi-first-cnc pi-first-printer pi-first-laser setup-before-return setup-returned pi-orientation-preview pi-orientation-restored pi-audio-outputs pi-input-loss touch-release-warning; do
    test -s "host-output/$capture.png"
  done
  (cd host-output && sha256sum --check pi-orientation.sha256)
  test -s host-output/pi-travel-restored.png
  test -s host-output/pi-version-applied.png
  test -s host-output/pi-version-restored.png
  test -s host-output/pi-version.json
  test -s host-output/pi-zone.json
  test -s host-output/pi-zone-restored.png
  test -s host-output/pi-startup-checked.png
  test -s host-output/pi-startup.json
  test -s host-output/pi-keyboard.json
  (cd host-output && sha256sum --check pi-startup.sha256)
  (cd host-output && sha256sum --check stop-recovery.sha256 cancel-unverified.sha256)
  test -s host-output/pi-storage-unavailable.png
  (cd host-output && sha256sum --check pack-captures.sha256 pi-damaged-chooser.sha256)
  test -s host-output/pi-data-storage.png
  test -s host-output/pi-data-storage-readonly.png
  test -s host-output/pi-data-storage-diagnostics.png
  test -s host-output/pi-data-storage-readonly-diagnostics.png
  cp "$SC_PI_ARTIFACT_DIR/qemu/KVER" host-output/
  extra=''
  if [ "$SC_PI_BASE_VARIANT" = desktop ]; then
    test -s host-output/desktop-fixture.sha256
    test -s host-output/desktop-return.json
    extra=',"desktop-return"'
  fi
  if [ "$SC_PI_PLUGIN_RUNNER" = 1 ]; then
    (cd host-output && sha256sum --check plugin-captures.sha256)
    test -s host-output/plugin-replay.json
    test -s host-output/plugin-fixture.sha256
    extra+=',"pi-plugin-guest"'
  fi
  if [[ "$printer" == printer-transfer ]]; then
    (cd host-output && sha256sum --check printer-captures.sha256)
    for evidence in printer-transfer.jsonl printer-simulator.sha256 printer-network-discovery.png printer-published.png printer-selection-review.png; do
      test -s "host-output/$evidence"
    done
    extra+=',"printer-transfer"'
  fi
  printf '{"type":"result","variant":"%s","disk_sha256":"%s","scenarios":["intake-vfat","intake-exfat","operator-cancel-unverified","operator-pause","operator-pause-lost-ack","operator-pause-disabled","operator-pause-wrong-usb","pi-serial-scan","operator-v2-discovery","operator-software-stop","operator-software-stop-lost-ack","operator-software-stop-disabled","pi-program-recovery","pi-first-demo","pi-first-cnc","pi-first-printer","pi-first-laser","arm-checks","pi-disconnected-setup","pi-input-loss","pi-touch-setup","pi-orientation","pi-audio-outputs","pi-travel","pi-version","pi-zone","pi-startup","pi-storage-unavailable","pi-install-pack","pi-damaged-chooser","pi-data-storage","pi-data-storage-readonly","pi-data-storage-diagnostics","pi-data-storage-readonly-diagnostics"%s],"status":"passed"}\n' "$SC_PI_BASE_VARIANT" "$(cat "$work/first/raw-digest")" "$extra" > host-output/replay.json
fi
printf '{"type":"result","status":"passed","variant":"%s","archive":"%s","copies":2,"installation_format":1,"check":"%s","plugin_runner":%s}\n' "$SC_PI_BASE_VARIANT" "$work/first/artifacts/images/$archive" "$check" "$SC_PI_PLUGIN_RUNNER" | tee "$root/host-output/image.json"
