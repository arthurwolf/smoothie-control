#!/usr/bin/env bash
# Builds and runs the headless Linux host harness. Runs only inside an ni-build remote job:
# ni-build arm --root "$PWD" --include firmware/components --include firmware/tests/host/include --include contracts/native --include native/core/include --include native/host-linux --include native/machine --out OUT -- bash native/host-linux/build.sh
set -uo pipefail
CC=${CC:-gcc}; CXX=${CXX:-g++}; SAN=${SAN--fsanitize=address,undefined}; CROSS=${CROSS:-}; export CC CXX   # CROSS=1: build only, do not run
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
LVGL=${SC_LVGL_SOURCE_DIR:-}
if [ -z "$LVGL" ]; then
  test "$(findmnt -n -o TARGET /data)" = /data || exit 65
  work=$(mktemp -d /data/smoothie-control-linux-lvgl-XXXXXXXX) || exit 65
  touch "$work/.scratch-reaper" || exit 65
  source native/host-linux/lvgl_source.sh || exit 65
  prepare_linux_lvgl "$work" || exit 65
  LVGL=$SC_LVGL_SOURCE_DIR
fi
test -d "$LVGL/src" || { echo "LVGL 9.2.2 sources not found" >&2; exit 65; }
O=host-output; mkdir -p $O/lvgl
workers=4
prefix_maps=("-ffile-prefix-map=$PWD=/usr/src/smoothie-control" "-ffile-prefix-map=$LVGL=/usr/src/lvgl")
if [ -n "${SC_AARCH64_TOOLCHAIN:-}" ]; then
  prefix_maps+=("-ffile-prefix-map=$SC_AARCH64_TOOLCHAIN=/opt/arm-toolchain")
  if [ -n "${SC_PI_COMPILER_EMULATOR:-}" ]; then
    prefix_maps+=(-wrapper "$SC_PI_COMPILER_EMULATOR,-cpu,max")
  fi
fi
LVF=(-std=gnu11 -O1 -w "${prefix_maps[@]}" -DLV_CONF_INCLUDE_SIMPLE -I"$PWD/native/host-linux" -I"$LVGL" -I"$LVGL/src")
find "$LVGL/src" -name '*.c' $(for d in arm2d nema_gfx vg_lite dave2d pxp g2d vglite opengles sdl nuttx linux windows qnx tft_espi st_ltdc renesas_glcdc nxp_elcdif ft81x uefi ffmpeg freetype rlottie thorvg gif barcode qrcode bmp tiny_ttf fsdrv libpng libjpeg_turbo lz4 rle x11 wayland evdev drm glfw; do echo "! -path */$d/*"; done) | LC_ALL=C sort > $O/lv.txt
export LVGL
xargs -a $O/lv.txt -P "$workers" -I{} bash -c 'source=$1; shift; relative=${source#"$LVGL"/}; name=$(printf "%s" "$relative" | sha256sum | cut -d" " -f1); "$CC" "$@" -c "$source" -o "host-output/lvgl/$name.o"' _ '{}' "${LVF[@]}" 2> $O/lv.err || { head -30 "$O/lv.err"; exit 1; }
echo "lvgl objects: $(ls $O/lvgl | wc -l) of $(wc -l < $O/lv.txt)"
D=firmware/components/sc_platform
SRC="$D/display/render.cpp $D/display/raster.cpp $D/display/assets.cpp $D/display/present.cpp $D/display/draw_extensions.cpp $D/display/dialog.cpp $D/display/editor.cpp $D/display/entry_model.cpp $D/display/sd_fonts.cpp native/host-linux/display/drm_display.cpp native/host-linux/input/evdev_input.cpp native/host-linux/input/keyboard_input.cpp $D/display/panel.cpp $D/system/allocation.cpp native/host-linux/src/frame_dump.cpp native/host-linux/src/audio_worker.cpp native/host-linux/src/aplay_sink.cpp native/host-linux/src/sd_host.cpp native/host-linux/src/pi_favorites.cpp native/host-linux/src/pi_gestures.cpp native/host-linux/src/pi_network.cpp native/host-linux/src/pi_keyboard_config.cpp native/host-linux/src/pi_touch_config.cpp native/host-linux/src/pi_storage.cpp native/host-linux/src/pi_hostname.cpp native/host-linux/src/program_review.cpp native/host-linux/src/machine_profile.cpp native/host-linux/src/machine_session.cpp native/host-linux/src/machine_worker.cpp native/host-linux/transport/serial_transport.cpp native/host-linux/transport/network_transport.cpp native/host-linux/transport/smoothieware_v2_staging.cpp $D/storage/interface_folders.cpp $D/storage/content_files.cpp $D/storage/screen_edit.cpp $D/system/settings_store.cpp $D/storage/favorite_editor.cpp $D/storage/gesture_editor.cpp $D/storage/preference_targets.cpp $(ls native/core/src/*.cpp native/machine/src/*.cpp native/machine/src/protocol/*.cpp)"
SRC+=" native/host-linux/src/pi_probe_preferences.cpp native/host-linux/src/pi_pack_install.cpp"
plugin_flags=()
plugin_link=()
if [[ ${SC_PI_PLUGIN_RUNNER:-0} == 1 ]]; then
  plugin_flags=(-DSC_PI_PLUGIN_RUNNER=1 -DSC_PLUGINS_SYSTEM_TOOL=0 -Inative/plugins/include -ffunction-sections -fdata-sections)
  plugin_link=(-Wl,--gc-sections)
  SRC+=" native/host-linux/plugins/panel_plugin.cpp native/host-linux/plugins/guest_process.cpp"
  for unit in service abi_codec module_inspector capability_policy scene_bridge; do
    SRC+=" native/plugins/src/$unit.cpp"
  done
fi
objects=()
mkdir -p "$O/cpp"
for source in $SRC; do objects+=("$O/cpp/${source//\//_}.o"); done
CXX_FLAGS=(-DSC_PI_CONTENT_READS=1 "${plugin_flags[@]}" -std=c++17 -O1 -g -w $SAN -pthread "${prefix_maps[@]}" -DLV_CONF_INCLUDE_SIMPLE -DCONFIG_SC_DEBUG_USB=1
  -I"$LVGL" -Inative/host-linux -Ifirmware/tests/host/include -I"$D/include" -Icontracts/native/include -Inative/core/include -Inative/core/src -Inative/machine/include -Inative/machine/src)
printf '%s\n' $SRC | xargs -P "$workers" -I{} bash -c '
  source=$1; shift
  "$CXX" "$@" -c "$source" -o "host-output/cpp/${source//\//_}.o"
' _ '{}' "${CXX_FLAGS[@]}" 2> "$O/cpp.err" || { head -30 "$O/cpp.err"; exit 1; }
$CXX $SAN -pthread "${plugin_link[@]}" "${objects[@]}" "$O"/lvgl/*.o -o "$O/frame_dump" 2> "$O/link.err"
rc=$?; echo "build exit: $rc"; head -30 $O/link.err | cut -c1-240
if (( rc != 0 )); then exit "$rc"; fi
test -x $O/frame_dump || { echo "no binary"; exit 1; }
if [ -z "$CROSS" ]; then  # live engine run over the demo interface (3d-printer): start screen, then taps on the layout
  mkdir -p "$O/live" || exit 1
  "$O/frame_dump" --run demos/3d-printer home.yaml "$O/live" 800 480 --theme themes/material-dark.yaml --tap 474,297 > "$O/live.jsonl" 2> "$O/live.err"
  live_rc=$?
  echo "live exit: $live_rc"
  cut -c1-260 "$O/live.jsonl"
  head -5 "$O/live.err" | cut -c1-200
  if (( live_rc != 0 )); then exit "$live_rc"; fi
fi
if [ -n "$CROSS" ]; then file $O/frame_dump | cut -c1-200; exit 0; fi   # aarch64: link verified here, not executed
"$O/frame_dump" "$O/frame.rgb565" || exit "$?"
test -s "$O/frame.rgb565" || exit 1
mkdir -p $O/png; FIX=$(ls contracts/fixtures/components/*.json | sort | awk 'NR%28==1')
test -n "$FIX" || { echo "No component fixtures found" >&2; exit 65; }
echo "fixtures: $(echo "$FIX" | wc -l)"
"$O/frame_dump" --fixtures "$O/png" $FIX > "$O/fixtures.jsonl" 2> "$O/fixtures.err"
fixture_rc=$?
echo "fixture run exit: $fixture_rc"
cat $O/fixtures.jsonl | cut -c1-200 | head -40; head -5 $O/fixtures.err | cut -c1-200
[ "$fixture_rc" = 0 ] && grep -q '"status":"ok"' $O/fixtures.jsonl && ! grep -q '"status":"error"' $O/fixtures.jsonl
