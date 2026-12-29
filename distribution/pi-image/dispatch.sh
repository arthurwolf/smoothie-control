#!/usr/bin/env bash
# Dispatch a reproducibility check with two independent source trees.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
variant=${1:-lite}
case "$variant" in lite|desktop) ;; *) echo 'Choose lite or desktop' >&2; exit 64 ;; esac
[ "$#" -le 2 ] || exit 64
check=${2:-compare}
case "$check" in compare|travel-reboot) ;; *) echo 'Choose compare or travel-reboot' >&2; exit 64 ;; esac
data_mib=${SC_PI_DATA_MIB:-384}
[[ "$data_mib" =~ ^[1-9][0-9]{2,4}$ ]] && (( data_mib >= 384 && data_mib <= 32768 )) || exit 64
test "$(findmnt -n -o TARGET /media/arthur/tmp)" = /media/arthur/tmp
df -h /media/arthur/tmp >&2
out=$(mktemp -d "/media/arthur/tmp/smoothie-control-pi-$variant-XXXXXXXX")
touch "$out/.scratch-reaper"
printf '{"type":"artifact","metadata_directory":"%s/host-output"}\n' "$out"
# Include the build inputs individually. A locally retained dist/ image is
# larger than the dispatcher's source and result transfer limits.
inputs=(native/host-linux native/core native/machine firmware/components/sc_platform
        firmware/tests/host/include firmware/tools contracts/native examples demos themes
        distribution/pi-image/{build_image.sh,ext4.sh,normalize_ext4_times.py,overlay,reproduce.sh,collect.py,test_collect.py,test_diagnostics.py,test_startup.py,test_display_switch.py,test_missing_storage.py,prepare_update.py,test_update.py,verify_image.py,prepare_interface.py,test_prepare_interface.py,prepare_installation.py,test_prepare_installation.py})
guest=${SC_PI_PLUGIN_RUNNER:-0}
case "$guest" in
    0) ;;
    1) inputs+=(native/plugins native/compiler-wasm/include distribution/pi-image/{plugin_guest.sh,test_plugin_guest.py}) ;;
    *) echo 'SC_PI_PLUGIN_RUNNER must be 0 or 1' >&2; exit 64 ;;
esac
args=()
if [ "$check" = travel-reboot ]; then inputs+=(distribution/pi-qemu)
else inputs+=(distribution/pi-qemu/run.sh distribution/pi-qemu/qualify_pause.py distribution/pi-qemu/semantic_frames.py); fi
# Use only to recover a source inventory mismatch in a concurrently edited
# checkout. The Arm dispatcher hashes inputs before its separate rsync pass.
case "${SC_PI_PIN_INPUTS:-0}" in
    0) ;;
    1)
        mkdir "$out/source"
        cp --reflink=auto -a --parents "${inputs[@]}" "$out/source"
        root="$out/source"
        ;;
    *) exit 64 ;;
esac
# Keep the optional simulator outside both image source trees.
extra=()
if [[ -n "${SC_PI_TEST_V2_SUPERVISOR:-}" || -n "${SC_PI_TEST_V2_FIRMWARE:-}" ]]; then
    [[ "$check" == travel-reboot && "$root" == "$out/source" ]] || exit 64
    for executable in "${SC_PI_TEST_V2_SUPERVISOR:-}" "${SC_PI_TEST_V2_FIRMWARE:-}"; do
        [[ -f "$executable" && -x "$executable" ]] || exit 64
    done
    mkdir "$root/v2-fixture"
    cp "$SC_PI_TEST_V2_SUPERVISOR" "$root/v2-fixture/supervisor"
    cp "$SC_PI_TEST_V2_FIRMWARE" "$root/v2-fixture/firmware"
    inputs+=(v2-fixture)
    extra+=(printer-transfer)
fi
if [ "$guest" = 1 ]; then extra+=(plugin-guest); fi
for input in "${inputs[@]}"; do args+=(--include "$input"); done
exec ni-build arm --root "$root" "${args[@]}" --out "$out" -- \
    bash distribution/pi-image/reproduce.sh "$variant" "$data_mib" "$check" "${extra[@]}"
