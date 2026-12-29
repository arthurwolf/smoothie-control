#!/usr/bin/env bash
# Run from the project root after building the image and emulator bundle.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
test "$(findmnt -n -o TARGET /data)" = /data
artifacts=${SC_PI_ARTIFACT_DIR:?Set the image and kernel artifact root}
case "${SC_PI_BASE_VARIANT:-lite}" in
    lite) archive=smoothie-control-pi.img.xz ;;
    desktop) archive=smoothie-control-pi-desktop.img.xz ;;
    *) exit 64 ;;
esac
test -s host-output/pi-image.sha256
test -s host-output/qemu-bundle.sha256
sha256sum --check host-output/qemu-bundle.sha256
(cd "$artifacts/images" && sha256sum --check "$archive.sha256")
work=$(mktemp -d /data/smoothie-control-pi-qualify-travel-XXXXXXXX)
touch "$work/.scratch-reaper"
export TMPDIR="$work"
export PATH="$PATH:/usr/sbin:/sbin"
xz -dc "$artifacts/images/$archive" | dd of="$work/base.img" bs=4M conv=sparse status=none
read -r digest _ < host-output/pi-image.sha256
[[ "$digest" =~ ^[0-9a-f]{64}$ ]]
printf '%s  %s\n' "$digest" "$work/base.img" | sha256sum --check -
if [[ "${1:-}" == printer-transfer ]]; then
(
    export SC_QEMU_DISK_SHA256="$digest" SC_QEMU_SOURCE="$artifacts/qemu"
    sha256sum v2-fixture/{supervisor,firmware} > host-output/printer-simulator.sha256
    python3 -B native/host-linux/tests/test_v2_panel_publication.py
    g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread -Icontracts/native/include \
        -Inative/machine/include -Inative/machine/src -Inative/core/include \
        native/machine/src/*.cpp native/machine/src/protocol/*.cpp native/host-linux/transport/*.cpp \
        native/host-linux/src/{machine_session,machine_worker}.cpp native/core/src/sha256.cpp \
        native/host-linux/tests/v2_firmware_staging_test.cpp -o "$work/probe"
    python3 -B native/host-linux/tests/run_v2_firmware_staging.py v2-fixture/supervisor \
        v2-fixture/firmware "$work/probe" "$work" --panel-image "$work/base.img" |
        tee host-output/printer-transfer.jsonl
    captures=$(python3 -c 'import json,sys; print(json.loads(sys.stdin.readlines()[-1])["captures"])' <host-output/printer-transfer.jsonl)
    cp "$captures/printer-network-discovery.png" "$captures/printer-published.png" "$captures/printer-selection-review.png" host-output/
    (cd "$captures" && sha256sum printer-network-discovery.png printer-published.png printer-selection-review.png) > host-output/printer-captures.sha256
)
fi
(
    factory="$work/factory"
    mkdir "$factory"
    touch "$factory/.scratch-reaper"
    ln "$work/base.img" "$factory/disk.img"
    export SC_QEMU_DISK_SHA256="$digest" SC_QEMU_CACHE="$factory" SC_QEMU_SOURCE="$artifacts/qemu"
    for family in demo cnc printer laser; do
        scenario="pi-first-$family"
        SC_QEMU_TEST_SCENARIO="$scenario" bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/$scenario"
        cp "$work/$scenario/selected.png" "host-output/$scenario.png"
    done
)
(
    if [ "${SC_PI_PLUGIN_RUNNER:-0}" = 1 ]; then
        guest=$(bash distribution/pi-qemu/prepare_travel.sh "$work/base.img" "$work" pi-plugin-guest |
            python3 -c 'import json,sys; print(json.load(sys.stdin)["directory"])')
        sha256sum "$guest/disk.img" > host-output/plugin-fixture.sha256
        read -r SC_QEMU_DISK_SHA256 _ < host-output/plugin-fixture.sha256
        export SC_QEMU_DISK_SHA256 SC_QEMU_CACHE="$guest" SC_QEMU_SOURCE="$artifacts/qemu" SC_PI_PLUGIN_FACTORY_SHA256="$digest"
        SC_QEMU_TEST_SCENARIO=pi-plugin-guest bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$guest/results"
        sha256sum --check host-output/plugin-fixture.sha256
        cp "$guest/results/"{plugin-home.png,plugin-scene.png,plugin-returned.png,plugin-interfaces.png,plugin-replay.json} host-output/
        (cd host-output && sha256sum plugin-home.png plugin-scene.png plugin-returned.png plugin-interfaces.png) > host-output/plugin-captures.sha256
    fi
)
(
    recovery=$(bash distribution/pi-qemu/prepare_travel.sh "$work/base.img" "$work" pi-program-recovery |
        python3 -c 'import json,sys; print(json.load(sys.stdin)["directory"])')
    sha256sum "$recovery/disk.img" > host-output/program-recovery-fixture.sha256
    read -r SC_QEMU_DISK_SHA256 _ < host-output/program-recovery-fixture.sha256
    export SC_QEMU_DISK_SHA256 SC_QEMU_CACHE="$recovery" SC_QEMU_SOURCE="$artifacts/qemu"
    SC_QEMU_TEST_SCENARIO=pi-program-recovery bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/program-recovery"
    for phase in interrupted inspected; do
        cp "$work/program-recovery/$phase.png" "host-output/pi-program-$phase.png"
    done
)
for filesystem in vfat exfat; do
(
    media="$work/intake-$filesystem"
    mkdir "$media"
    touch "$media/.scratch-reaper"
    export SC_QEMU_TEST_SCENARIO=program-intake SC_QEMU_SOURCE="$artifacts/qemu" SC_QEMU_CACHE="$media"
    export SC_PI_INTAKE_USB_FIXTURE=1
    if [ "$filesystem" = exfat ]; then export SC_PI_INTAKE_USB_FIXTURE=exfat; fi
    bash distribution/pi-qemu/prepare_program_intake.sh "$work/base.img" "$media"
    sha256sum "$media/disk.img" "$media/usb-disk.img" > "host-output/intake-$filesystem.sha256"
    read -r SC_QEMU_DISK_SHA256 _ < "host-output/intake-$filesystem.sha256"
    export SC_QEMU_DISK_SHA256
    bash distribution/pi-qemu/run.sh --ephemeral --offline --usb-disk "$media/usb-disk.img" --test "$media/results"
    sha256sum --check "host-output/intake-$filesystem.sha256"
    cp "$media/results/usb-intake.json" "host-output/intake-$filesystem.json"
)
done
for fixture in pi-v2-discovery pi-cancel-unverified pi-pause pi-pause-disabled pi-pause-wrong-usb pi-software-stop pi-software-stop-disabled; do
(
    pause=$(bash distribution/pi-qemu/prepare_travel.sh "$work/base.img" "$work" "$fixture" |
        python3 -c 'import json,sys; print(json.load(sys.stdin)["directory"])')
    sha256sum "$pause/disk.img" > "host-output/$fixture-fixture.sha256"
    read -r SC_QEMU_DISK_SHA256 _ < "host-output/$fixture-fixture.sha256"
    export SC_QEMU_DISK_SHA256 SC_QEMU_CACHE="$pause" SC_QEMU_SOURCE="$artifacts/qemu"
    python3 -B distribution/pi-qemu/qualify_pause.py "$pause" "$fixture"
    scenario="operator-${fixture#pi-}"
    cp "$pause/$scenario/commands.jsonl" "host-output/$scenario.jsonl"
    case "$fixture" in
        pi-pause)
            cp "$pause/operator-pause-lost-ack/commands.jsonl" host-output/operator-pause-lost-ack.jsonl
            cp "$pause/$scenario/operator-paused.png" "$pause/operator-pause-lost-ack/operator-reconnected-paused.png" host-output/ ;;
        pi-v2-discovery) cp "$pause/$scenario/"{discovery-ready,discovery-equipment}.png host-output/ ;;
        pi-cancel-unverified)
            cp "$pause/$scenario/cancel-unverified.png" host-output/
            (cd host-output && sha256sum cancel-unverified.png) > host-output/cancel-unverified.sha256 ;;
        pi-pause-disabled) cp "$pause/$scenario/"{operator-denied,cancel-denied}.png host-output/ ;;
        pi-pause-wrong-usb) cp "$pause/$scenario/"{identity-rejected,profile-usb-candidates,profile-usb-draft,profile-scan-retired}.png host-output/ ;;
        pi-software-stop)
            cp "$pause/$scenario/stop-result.png" host-output/
            lost="$pause/operator-software-stop-lost-ack"
            cp "$lost/commands.jsonl" host-output/operator-software-stop-lost-ack.jsonl
            cp "$lost/"{stop-uncertain,stop-returned}.png host-output/
            (cd host-output && sha256sum stop-uncertain.png stop-returned.png) > host-output/stop-recovery.sha256 ;;
        pi-software-stop-disabled) cp "$pause/$scenario/stop-denied.png" host-output/ ;;
    esac
)
done
(
    arm="$work/arm"
    mkdir "$arm"
    touch "$arm/.scratch-reaper"
    export SC_QEMU_TEST_SCENARIO=arm-checks SC_QEMU_SOURCE="$arm" SC_QEMU_CACHE="$arm"
    bash distribution/pi-qemu/prepare_program_intake.sh "$work/base.img" "$arm"
    cp "$artifacts/qemu/vmlinuz" "$artifacts/qemu/initrd.img" "$arm/"
    sha256sum "$arm/disk.img" > host-output/arm-fixture.sha256
    read -r SC_QEMU_DISK_SHA256 _ < host-output/arm-fixture.sha256
    export SC_QEMU_DISK_SHA256
    bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/arm-results" || {
        printf '{"type":"error","message":"Arm guest checks failed","evidence":"%s/arm-results"}\n' "$work" >&2
        exit 1
    }
    cp "$work/arm-results/arm-checks.json" host-output/
)
fixture=$(bash distribution/pi-qemu/prepare_travel.sh "$work/base.img" "$work" |
    python3 -c 'import json,sys; print(json.load(sys.stdin)["directory"])')
test -s "$fixture/disk.img"
for file in vmlinuz initrd.img; do
    cp "$artifacts/qemu/$file" "$fixture/$file"
    cmp "$artifacts/qemu/$file" "$fixture/$file"
done
sha256sum "$fixture/disk.img" > host-output/travel-fixture.sha256
read -r SC_QEMU_DISK_SHA256 _ < host-output/travel-fixture.sha256
export SC_QEMU_DISK_SHA256 SC_QEMU_TEST_SCENARIO=pi-travel SC_QEMU_SOURCE="$fixture" SC_QEMU_CACHE="$fixture"
export SC_QEMU_BOOT_TIMEOUT=600
printf '{"type":"artifact","fixture":"pi-travel","directory":"%s","sha256":"%s"}\n' "$fixture" "$SC_QEMU_DISK_SHA256"
# Keep console and captures outside the dispatcher workspace even on failure.
bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/capture" || {
    printf '{"type":"error","message":"Travel replay failed","evidence":"%s/capture"}\n' "$work" >&2
    exit 1
}
cp "$work/capture/"{pi-travel-restored.png,pi-version-applied.png,pi-version-restored.png,pi-version.json} host-output/
SC_QEMU_STARTUP_VARIANT="${SC_PI_BASE_VARIANT:-lite}" SC_QEMU_TEST_SCENARIO=pi-zone bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/clock" || {
    printf '{"type":"error","message":"Time zone or startup replay failed","evidence":"%s/clock"}\n' "$work" >&2
    exit 1
}
cp "$work/clock/pi-zone-restored.png" "$work/clock/pi-zone.json" host-output/
cp "$work/clock/pi-startup-checked.png" "$work/clock/pi-startup.json" host-output/
(cd host-output && sha256sum pi-startup-checked.png > pi-startup.sha256)
for scenario in pi-disconnected-setup pi-input-loss pi-touch-setup; do
    SC_QEMU_TEST_SCENARIO="$scenario" bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/$scenario" || {
        printf '{"type":"error","message":"Input replay failed","scenario":"%s","evidence":"%s/%s"}\n' \
            "$scenario" "$work" "$scenario" >&2
        exit 1
    }
done
cp "$work/pi-disconnected-setup/"{setup-before-return,setup-returned,pi-orientation-preview,pi-orientation-restored,pi-orientation-saved-180,pi-orientation-saved-0,pi-audio-outputs}.png host-output/
cp "$work/pi-disconnected-setup/pi-keyboard.json" host-output/
(cd host-output && sha256sum pi-orientation-preview.png pi-orientation-restored.png pi-orientation-saved-180.png pi-orientation-saved-0.png >pi-orientation.sha256)
cp "$work/pi-input-loss/pi-input-loss.png" "$work/pi-touch-setup/touch-release-warning.png" host-output/
bash distribution/pi-qemu/qualify_storage.sh

if [ "${SC_PI_BASE_VARIANT:-lite}" = desktop ]; then
    desktop="$work/desktop"
    mkdir "$desktop"
    touch "$desktop/.scratch-reaper"
    export SC_QEMU_TEST_SCENARIO=desktop-return SC_QEMU_SOURCE="$desktop" SC_QEMU_CACHE="$desktop"
    bash distribution/pi-qemu/prepare_program_intake.sh "$work/base.img" "$desktop"
    for file in vmlinuz initrd.img; do
        cp "$fixture/$file" "$desktop/$file"
        cmp "$artifacts/qemu/$file" "$desktop/$file"
    done
    sha256sum "$desktop/disk.img" > host-output/desktop-fixture.sha256
    read -r SC_QEMU_DISK_SHA256 _ < host-output/desktop-fixture.sha256
    SC_PI_DESKTOP_FACTORY_SHA256="$digest" bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/handoff" || {
        printf '{"type":"error","message":"Desktop service replay failed","evidence":"%s/handoff"}\n' "$work" >&2
        exit 1
    }
    sha256sum --check host-output/desktop-fixture.sha256
    cp "$work/handoff/desktop-return.json" host-output/
fi

(
    pack=$(bash distribution/pi-qemu/prepare_travel.sh "$work/base.img" "$work" pi-install-pack |
        python3 -c 'import json,sys; print(json.load(sys.stdin)["directory"])')
    sha256sum "$pack/disk.img" > host-output/pack-fixture.sha256
    read -r SC_QEMU_DISK_SHA256 _ < host-output/pack-fixture.sha256
    SC_PI_PACK_SHA256=$(python3 -c 'import json,sys; print(json.load(sys.stdin)["sha256"])' < "$pack/incoming.json")
    export SC_QEMU_DISK_SHA256 SC_PI_PACK_SHA256 SC_PI_PACK_FACTORY_SHA256="$digest"
    export SC_QEMU_CACHE="$pack" SC_QEMU_SOURCE="$artifacts/qemu"
    SC_QEMU_TEST_SCENARIO=pi-install-pack bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$pack/results"
    sha256sum --check host-output/pack-fixture.sha256
    cp "$pack/results/"{pack-install.png,pack-refreshed.png,pack-restarted.png,pack-restored.png,pack-replay.json} host-output/
    (cd host-output && sha256sum pack-install.png pack-refreshed.png pack-restarted.png pack-restored.png) > host-output/pack-captures.sha256
)
(
    damaged=$(bash distribution/pi-qemu/prepare_travel.sh "$work/base.img" "$work" pi-damaged-chooser |
        python3 -c 'import json,sys; print(json.load(sys.stdin)["directory"])')
    sha256sum "$damaged/disk.img" > host-output/damaged-chooser-fixture.sha256
    read -r SC_QEMU_DISK_SHA256 _ < host-output/damaged-chooser-fixture.sha256
    export SC_QEMU_DISK_SHA256 SC_QEMU_CACHE="$damaged" SC_QEMU_SOURCE="$artifacts/qemu"
    SC_QEMU_TEST_SCENARIO=pi-damaged-chooser bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$damaged/results"
    sha256sum --check host-output/damaged-chooser-fixture.sha256
    cp "$damaged/results/pi-damaged-chooser.png" host-output/
    (cd host-output && sha256sum pi-damaged-chooser.png) > host-output/pi-damaged-chooser.sha256
)

# Model a missing data partition on a private copy. Preserve the boot and
# system partitions, and verify both entries before the guest is launched.
fault="$work/missing-data"
mkdir "$fault"
touch "$fault/.scratch-reaper"
cp --reflink=auto --sparse=always "$work/base.img" "$fault/disk.img"
sfdisk --json "$fault/disk.img" > "$fault/original.json"
python3 - "$fault" <<'PYTHON'
import json
from pathlib import Path
import sys
root = Path(sys.argv[1])
table = json.loads((root / "original.json").read_text())["partitiontable"]
if table["label"] != "dos" or len(table["partitions"]) != 3 or table["sectorsize"] != 512:
    sys.exit("Expected the three-partition Pi disk")
with (root / "disk.img").open("r+b") as image:
    image.seek(446 + 2 * 16)
    image.write(bytes(16))
PYTHON
sfdisk --json "$fault/disk.img" > "$fault/modified.json"
python3 - "$fault" <<'PYTHON'
import json
from pathlib import Path
import sys
root = Path(sys.argv[1])
def entries(name):
    return json.loads((root / name).read_text())["partitiontable"]["partitions"]
if entries("original.json")[:2] != entries("modified.json"):
    sys.exit("Unexpected partition layout in the missing-data fixture")
PYTHON
cp "$fixture/vmlinuz" "$fixture/initrd.img" "$fault/"
sha256sum "$fault/disk.img" > host-output/missing-data-fixture.sha256
read -r SC_QEMU_DISK_SHA256 _ < host-output/missing-data-fixture.sha256
export SC_QEMU_TEST_SCENARIO=pi-storage-unavailable SC_QEMU_SOURCE="$fault" SC_QEMU_CACHE="$fault"
bash distribution/pi-qemu/run.sh --ephemeral --offline --test "$work/fault" || {
    printf '{"type":"error","message":"Data partition recovery failed","evidence":"%s/fault"}\n' "$work" >&2
    exit 1
}
cp "$work/fault/pi-storage-unavailable.png" host-output/
