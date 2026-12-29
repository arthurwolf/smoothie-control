#!/usr/bin/env bash
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || exit 64
test "$(findmnt -n -o TARGET /data)" = /data
work=${1:-}
if [ -z "$work" ]; then
    work=$(mktemp -d /data/smoothie-control-pi-content-XXXXXXXX)
    touch "$work/.scratch-reaper"
fi
test -f "$work/.scratch-reaper"
export TMPDIR="$work"
g++ -std=c++17 -O1 -g -pthread -Wall -Wextra -Werror -DSC_PI_CONTENT_READS=1 \
    -Inative/host-linux -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include \
    -Icontracts/native/include firmware/components/sc_platform/storage/content_files.cpp \
    native/host-linux/tests/pi_content_reads_test.cpp -o "$work/pi-content-reads"
"$work/pi-content-reads"
