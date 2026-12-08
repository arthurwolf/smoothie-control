#!/usr/bin/env bash
# Builds and runs the headless Linux host harness. Runs only inside an ni-build remote job:
# ni-build arm --root "$PWD" --include firmware/components --include firmware/tests/host/include --include contracts/native --include native/core/include --include native/host-linux --include native/machine --out OUT -- bash native/host-linux/build.sh
set -uo pipefail
CC=${CC:-gcc}; CXX=${CXX:-g++}; SAN=${SAN--fsanitize=address,undefined}; CROSS=${CROSS:-}; export CC CXX   # CROSS=1: build only, do not run
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
LVGL=${SC_LVGL_SOURCE_DIR:-}
if [ -z "$LVGL" ]; then
  LVGL=$(find /data/smoothie-control-esp32-validation-deps-20261013/managed-components-cache -maxdepth 2 -type d -name 'lvgl__lvgl_9.2.2_*' -print -quit)
fi
test -d "$LVGL/src" || { echo "LVGL 9.2.2 sources not found" >&2; exit 65; }
O=host-output; mkdir -p $O/lvgl
workers=4
LVF=(-std=gnu11 -O1 -w -DLV_CONF_INCLUDE_SIMPLE -I"$PWD/native/host-linux" -I"$LVGL" -I"$LVGL/src")
find "$LVGL/src" -name '*.c' $(for d in arm2d nema_gfx vg_lite dave2d pxp g2d vglite opengles sdl nuttx linux windows qnx tft_espi st_ltdc renesas_glcdc nxp_elcdif ft81x uefi ffmpeg freetype rlottie thorvg gif barcode qrcode bmp tiny_ttf fsdrv libpng libjpeg_turbo lz4 rle x11 wayland evdev drm glfw; do echo "! -path */$d/*"; done) > $O/lv.txt
xargs -a $O/lv.txt -P "$workers" -I{} bash -c '"$CC" "$@" -c "{}" -o "'$O'/lvgl/$(echo "{}" | md5sum | cut -c1-12).o"' _ "${LVF[@]}" 2> $O/lv.err || { head -30 "$O/lv.err"; exit 1; }
echo "lvgl objects: $(ls $O/lvgl | wc -l) of $(wc -l < $O/lv.txt)"
D=firmware/components/sc_platform
SRC="$D/display/render.cpp $D/display/raster.cpp $D/display/assets.cpp $D/display/present.cpp $D/display/draw_extensions.cpp $D/display/dialog.cpp $D/display/editor.cpp $D/display/entry_model.cpp $D/display/sd_fonts.cpp native/host-linux/display/drm_display.cpp native/host-linux/input/evdev_input.cpp native/host-linux/input/keyboard_input.cpp $D/display/panel.cpp $D/system/allocation.cpp native/host-linux/src/frame_dump.cpp native/host-linux/src/sd_host.cpp native/host-linux/src/pi_network.cpp native/host-linux/src/program_review.cpp native/host-linux/src/machine_profile.cpp native/host-linux/src/machine_session.cpp native/host-linux/src/machine_worker.cpp native/host-linux/transport/serial_transport.cpp native/host-linux/transport/network_transport.cpp native/host-linux/transport/smoothieware_v2_staging.cpp $D/storage/interface_folders.cpp $D/storage/content_files.cpp $D/storage/screen_edit.cpp $D/system/settings_store.cpp $(ls native/core/src/*.cpp native/machine/src/*.cpp native/machine/src/protocol/*.cpp)"
objects=()
mkdir -p "$O/cpp"
for source in $SRC; do objects+=("$O/cpp/${source//\//_}.o"); done
CXX_FLAGS=(-std=c++17 -O1 -g -w $SAN -pthread -DLV_CONF_INCLUDE_SIMPLE -DCONFIG_SC_DEBUG_USB=1
  -I"$LVGL" -Inative/host-linux -Ifirmware/tests/host/include -I"$D/include" -Icontracts/native/include -Inative/core/include -Inative/core/src -Inative/machine/include -Inative/machine/src)
printf '%s\n' $SRC | xargs -P "$workers" -I{} bash -c '
  source=$1; shift
  "$CXX" "$@" -c "$source" -o "host-output/cpp/${source//\//_}.o"
' _ '{}' "${CXX_FLAGS[@]}" 2> "$O/cpp.err" || { head -30 "$O/cpp.err"; exit 1; }
$CXX $SAN -pthread "${objects[@]}" "$O"/lvgl/*.o -o "$O/frame_dump" 2> "$O/link.err"
rc=$?; echo "build exit: $rc"; head -30 $O/link.err | cut -c1-240
test -x $O/frame_dump || { echo "no binary"; exit 1; }
if [ -z "$CROSS" ]; then  # live engine run over the demo interface (3d-printer): start screen, then taps on the layout
  mkdir -p $O/live; $O/frame_dump --run demos/3d-printer home.yaml $O/live 800 480 --theme themes/material-dark.yaml --tap 474,297 > $O/live.jsonl 2> $O/live.err; echo "live exit: $?"; cat $O/live.jsonl | cut -c1-260; head -5 $O/live.err | cut -c1-200
fi
if [ -n "$CROSS" ]; then file $O/frame_dump | cut -c1-200; exit 0; fi   # aarch64: link verified here, not executed
$O/frame_dump $O/frame.rgb565; echo "run exit: $?"; ls -l $O/frame.rgb565 2>&1 | head -1
mkdir -p $O/png; FIX=$(ls contracts/fixtures/components/*.json | sort | awk 'NR%28==1')
echo "fixtures: $(echo "$FIX" | wc -l)"; $O/frame_dump --fixtures $O/png $FIX > $O/fixtures.jsonl 2> $O/fixtures.err; echo "fixture run exit: $?"
cat $O/fixtures.jsonl | cut -c1-200 | head -40; head -5 $O/fixtures.err | cut -c1-200
[ "$rc" = 0 ] && grep -q '"status":"ok"' $O/fixtures.jsonl && ! grep -q '"status":"error"' $O/fixtures.jsonl
