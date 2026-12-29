#!/usr/bin/env bash
# Reuse the current host build's objects. Exercise the same core and panel
# executable with disposable settings and a synthetic serial endpoint.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
test -x host-output/frame_dump || { echo 'Build the native Linux panel first' >&2; exit 65; }
root=$PWD
work=$(mktemp -d "$root/host-output/interface-trial.XXXXXXXX")
objects=()
for source in native/core/src/*.cpp native/host-linux/src/{pi_favorites,pi_gestures}.cpp \
  firmware/components/sc_platform/storage/{favorite_editor,gesture_editor,preference_targets,interface_folders,content_files}.cpp; do
  object="host-output/cpp/${source//\//_}.o"
  test -s "$object" && test ! "$source" -nt "$object" || { echo "Missing or stale object for $source" >&2; exit 65; }
  objects+=("$root/$object")
done
flags=()
if [[ -n ${SAN--fsanitize=address,undefined} ]]; then
  read -ra flags <<< "${SAN--fsanitize=address,undefined}"
fi
"${CXX:-g++}" -std=c++17 -pthread -O1 -ffp-contract=off "${flags[@]}" -Inative/host-linux \
  -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include \
  -Icontracts/native/include -Inative/core/include -Inative/core/src \
  native/host-linux/tests/pi_favorites_test.cpp "${objects[@]}" -o "$work/trial"
"${CXX:-g++}" -std=c++17 -pthread -O1 -ffp-contract=off "${flags[@]}" -Inative/host-linux \
  -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include \
  -Icontracts/native/include -Inative/core/include -Inative/core/src \
  native/host-linux/tests/pi_pack_install_test.cpp host-output/cpp/native_host-linux_src_pi_pack_install.cpp.o \
  "${objects[@]}" -o "$work/pack-install"
timeout 45s "$work/pack-install" "$work/staging"
mkdir "$work/host-output"
(cd "$work" && ./trial "$root/themes/material-dark.yaml" "$root/examples/interface-sets" "$root/examples/shared-screens")
printf '{"type":"result","suite":"pi-interface-trial","status":"passed"}\n'
python3 -B native/host-linux/tests/pi_catalogue_replay.py \
  --app "$root/host-output/frame_dump" --theme "$root/themes/material-dark.yaml" \
  --shared "$root/examples/shared-screens" --workspace "$work/catalogue"
python3 -B native/host-linux/tests/pi_settings_persistence_replay.py \
  --app "$root/host-output/frame_dump" --theme "$root/themes/material-dark.yaml" --workspace "$work/panel"
printf '{"type":"result","suite":"pi-interface-persistence","status":"passed"}\n'
screens="$root/examples/shared-screens/device-v1/responsive"
python3 -B native/host-linux/tests/app_keyboard_replay.py \
  --app "$root/host-output/frame_dump" --theme "$root/themes/material-dark.yaml" \
  --screen "$screens/input-capabilities.yaml" --icons "$screens/icons" --workspace "$work/keyboard"
python3 -B native/host-linux/tests/pi_recovery_setup_replay.py \
  --app "$root/host-output/frame_dump" --theme "$root/themes/material-dark.yaml" \
  --screens "$screens" --workspace "$work/recovery"
python3 -B native/host-linux/tests/pi_probe_panel_replay.py \
  --app "$root/host-output/frame_dump" --theme "$root/themes/material-dark.yaml" --workspace "$work/probe-panel"
python3 -B native/host-linux/tests/pi_probe_layout_replay.py \
  --app "$root/host-output/frame_dump" --theme "$root/themes/material-dark.yaml" \
  --examples "$root/examples" --workspace "$work/probe-layouts"
printf '{"type":"result","suite":"pi-probe-panel","status":"passed"}\n'
