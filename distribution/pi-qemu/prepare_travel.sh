#!/usr/bin/env bash
# Seed a controller profile or interrupted selection on a disposable disk copy.
# The offline test sources just this helper for its private scdata filesystem.
# Keep the raw disk assembly below inside the dispatcher.
prepare_travel_data() (
    set -euo pipefail
    export LC_ALL=C
    local work=$1 fixture=$2 data="$1/data.ext4"
    local screens=/sd/data/screens chooser=/sd/data/screens/src/shared/device-v1/responsive/pi-first-boot.yaml
    test -f "$work/.scratch-reaper" && test -f "$data" && test ! -L "$data" || exit 64
    test "$(blkid -p -s LABEL -o value "$data")" = scdata
    local state_file='' firmware installation port serial allowed stop
    local -a edits=()
    local -A expected=() files=()
    # debugfs may return zero for a command that failed. Check every inode
    # and file after writing. Preserve separate owner and group identities.
    metadata() {
        debugfs -R "stat $1" "$data" 2>/dev/null | awk '
            /^Inode:/ { kind=$4; mode=$6 }
            /^User:/ { uid=$2; gid=$4 }
            END {
                if (!kind || mode !~ /^0[0-7][0-7][0-7]$/ || uid !~ /^[0-9]+$/ || gid !~ /^[0-9]+$/) exit 1
                print kind, mode, uid, gid
            }'
    }
    attributes() {
        local path=$1 kind=$2 mode=$3 uid=$4 gid=$5 typebits
        case "$kind" in
            regular) typebits=010 ;;
            directory) typebits=04 ;;
            *) exit 65 ;;
        esac
        edits+=("set_inode_field $path uid $uid" "set_inode_field $path gid $gid"
                "set_inode_field $path mode $typebits$mode")
        expected[$path]="$kind $mode $uid $gid"
    }
    put_file() {
        local source=$1 path=$2
        edits+=("write ${source#"$work/"} $path")
        attributes "$path" regular "$3" "$4" "$5"
        files[$path]=$source
    }
    require_absent() {
        # The absence of a parsed stat result is not proof of an empty slot.
        # Require a directory listing, including its own entry.
        if ! debugfs -R "ls -p ${1%/*}" "$data" 2>/dev/null |
                awk -F / -v entry="${1##*/}" '$6 == "." { seen=1 } $6 == entry { exists=1 }
                    END { exit !(seen && !exists) }'; then
            echo "Factory data already contains $1 or cannot be inspected" >&2
            exit 65
        fi
    }
    new_private_file() {
        local kind mode owner group
        read -r kind mode owner group < <(metadata "${2%/*}")
        [[ "$kind" == directory && "$owner" != 0 && "$group" != 0 ]] || exit 65
        require_absent "$2"
        put_file "$1" "$2" 0600 "$owner" "$group"
    }
    replace_file() {
        local kind mode owner group
        read -r kind mode owner group < <(metadata "$2")
        test "$kind" = regular
        edits+=("rm $2")
        put_file "$1" "$2" "$mode" "$owner" "$group"
    }
    printf 'pi:choose-interface\n' > "$work/interface"
    debugfs -R 'cat /state/interface' "$data" | cmp - "$work/interface"
    case "$fixture" in
    pi-install-pack)
        python3 -B - "$work" <<'PYTHON'
from pathlib import Path
import sys, json
sys.path[:0] = ["native/host-linux/tests", "distribution/pi-image"]
from pi_catalogue_replay import stage_catalogue
from prepare_interface import prepare
root = Path(sys.argv[1])
base, staged = stage_catalogue(root / "fixture", True)
record = prepare(staged, root / "target")
(root / "incoming.json").write_text(json.dumps(record))
PYTHON
        local kind mode owner group folder source member
        read -r kind mode owner group < <(metadata "$screens/src")
        [[ "$kind" == directory && "$owner" != 0 && "$group" != 0 ]] || exit 65
        for folder in src/replay src/target incoming; do
            require_absent "$screens/$folder"
        done
        for folder in src/replay incoming incoming/target; do
            edits+=("mkdir $screens/$folder")
            attributes "$screens/$folder" directory 0755 "$owner" "$group"
        done
        for folder in src/replay incoming/target; do
            source="$work/fixture/data/screens/src/replay"
            if [ "$folder" = incoming/target ]; then source="$work/target"; fi
            for member in interface.yaml package.yaml home.yaml; do
                put_file "$source/$member" "$screens/$folder/$member" 0644 "$owner" "$group"
            done
        done
        printf 'v2:sd:replay\n' > "$work/interface"
        ;;
    pi-damaged-chooser)
        # Keep scdata readable and the saved first-boot selection untouched.
        debugfs -R "cat $chooser" "$data" | grep -F 'pi-first-boot' >&2
        printf 'root: [\n' > "$work/damaged.yaml"
        replace_file "$work/damaged.yaml" "$chooser"
        files[/state/interface]="$work/interface"
        ;;
    pi-plugin-guest)
        printf 'v2:sd:plugin-hello\n' > "$work/interface"
        debugfs -R 'cat /sd/data/screens/src/plugin-hello/plugins/hello.wasm' "$data" |
            cmp - demos/plugin-hello/plugins/hello.wasm
        ;;
    pi-v2-discovery)
        state_file=machine.yaml
        printf 'v2:sd:printer\n' > "$work/interface"
        cat > "$work/machine.yaml" <<'PROFILE'
version: 1
transport: serial
generation: v2
endpoint: /dev/ttyUSB0
baud_rate: 115200
usb_serial: sc-pi-test-controller
PROFILE
        ;;
    pi-printer-transfer)
        firmware=${5:?verified simulator build required}
        [[ "$firmware" =~ ^[a-zA-Z0-9._+-]{1,128}$ ]] || exit 64
        installation=${4:?offline installation identifier required}
        [[ "$installation" =~ ^[0-9a-f]{32}$ ]] || exit 64
        port=${3:?disposable firmware port required}
        [[ "$port" =~ ^[1-9][0-9]{3,4}$ ]] && (( port >= 1024 && port < 65535 )) || exit 64
        state_file=machine.yaml
        printf 'v2:sd:printer\n' > "$work/interface"
        cat > "$work/machine.yaml" <<PROFILE
version: 1
transport: http
generation: v2
endpoint: "http://10.0.2.100:$port"
installation_id: "$installation"
firmware_version: "$firmware"
PROFILE
        printf 'G21\n' > "$work/review.gcode"
        new_private_file "$work/review.gcode" /programs/review.gcode
        ;;
    pi-program-recovery)
        printf 'v2:sd:demo\n' > "$work/interface"
        printf 'select %064d 00000000-0000-4000-8000-000000000001\n' 0 > "$work/program-request"
        state_file=program-request
        ;;
    pi-cancel-unverified|pi-pause|pi-pause-disabled|pi-pause-wrong-usb|pi-software-stop|pi-software-stop-disabled)
        state_file=machine.yaml
        printf 'v2:sd:printer\n' > "$work/interface"
        cat > "$work/machine.yaml" <<'PROFILE'
version: 1
transport: serial
generation: v1
endpoint: /dev/ttyUSB0
baud_rate: 115200
PROFILE
        serial=sc-pi-test-controller
        allowed=false
        stop=false
        if [[ "$fixture" == pi-cancel-unverified ]]; then
            printf 'allow_job_cancel: true\n' >> "$work/machine.yaml"
        fi
        if [[ "$fixture" == pi-pause-wrong-usb ]]; then serial=sc-other-controller; fi
        if [[ "$fixture" == pi-pause* && "$fixture" != pi-pause-disabled ]]; then allowed=true; fi
        if [[ "$fixture" == pi-software-stop ]]; then stop=true; fi
        printf 'usb_serial: %s\nallow_job_pause: %s\nallow_software_stop: %s\n' "$serial" "$allowed" "$stop" >> "$work/machine.yaml"
        ;;
    pi-travel)
        state_file=machine.yaml
        printf 'v2:sd:printer\n' > "$work/interface"
        cat > "$work/machine.yaml" <<'PROFILE'
version: 1
transport: serial
generation: v1
endpoint: /dev/ttyFake
usb_serial: simulated-travel-fixture
axes: X
observe_endstops: true
PROFILE
        ;;
    *) exit 64 ;;
    esac
    if [ "$fixture" != pi-damaged-chooser ]; then
        replace_file "$work/interface" /state/interface
    fi
    if [ -n "$state_file" ]; then
        new_private_file "$work/$state_file" "/state/$state_file"
    fi
    # One writable open for the entire transaction avoids dozens of separate
    # ext4 flushes. Read back through fresh, read-only handles after close.
    (cd "$work" && printf '%s\n' "${edits[@]}" | debugfs -w -f - data.ext4 >&2)
    local item
    for item in "${!expected[@]}"; do
        test "$(metadata "$item")" = "${expected[$item]}" || {
            echo "Incorrect fixture ownership, type or mode at $item" >&2
            exit 65
        }
    done
    for item in "${!files[@]}"; do
        debugfs -R "cat $item" "$data" | cmp - "${files[$item]}"
    done
)
if [[ "${BASH_SOURCE[0]}" != "$0" ]]; then return 0; fi

set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
export PATH="$PATH:/usr/sbin:/sbin"
source_image=${1:?input raw image required}
parent=${2:?marked scratch directory required}
test -f "$source_image" && test -f "$parent/.scratch-reaper" || exit 64
work=$(mktemp -d "$parent/travel-XXXXXXXX")
touch "$work/.scratch-reaper"
disk="$work/disk.img"
cp --reflink=auto --sparse=always "$source_image" "$disk"
read -r start sectors < <(sfdisk --json "$disk" | python3 -c '
import json,sys
table=json.load(sys.stdin)["partitiontable"]
if table["sectorsize"]!=512 or len(table["partitions"])!=3: sys.exit(1)
data=table["partitions"][2]
print(data["start"], data["size"])')
data="$work/data.ext4"
dd if="$disk" of="$data" bs=4M iflag=skip_bytes,count_bytes skip="$((start*512))" count="$((sectors*512))" status=none
test "$(blkid -p -s LABEL -o value "$data")" = scdata
fixture=${3:-pi-travel}
prepare_travel_data "$work" "$fixture" "${@:4}"
e2fsck -fn "$data" >&2
dd if="$data" of="$disk" bs=4M oflag=seek_bytes seek="$((start*512))" conv=notrunc status=none
printf '{"type":"artifact","fixture":"%s","directory":"%s"}\n' "$fixture" "$work"
