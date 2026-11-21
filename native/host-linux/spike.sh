#!/usr/bin/env bash
# Spike (plan 14.1): compile real LVGL 9.2.2 and the sc_platform display sources against the existing fake ESP-IDF headers.
# Runs only inside an ni-build remote job: ni-build arm --root "$PWD" --include firmware/components --include firmware/tests/host/include --include contracts/native --include native/core/include --include native/host-linux --out OUT -- bash native/host-linux/spike.sh
set -uo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
LVGL=$(find /data/smoothie-control-esp32-validation-deps-20261013/managed-components-cache -maxdepth 2 -type d -name 'lvgl__lvgl_9.2.2_*' -print -quit)
test -d "$LVGL/src" || { echo "LVGL 9.2.2 sources not found" >&2; exit 65; }
mkdir -p host-output/lvgl host-output/obj
start=$(date +%s)
LV_CFLAGS=(-std=gnu11 -O1 -w -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -I"$PWD/native/host-linux" -I"$LVGL" -I"$LVGL/src")
find "$LVGL/src" -name '*.c' ! -path '*/arm2d/*' ! -path '*/nema_gfx/*' ! -path '*/vg_lite/*' ! -path '*/dave2d/*' ! -path '*/pxp/*' ! -path '*/g2d/*' ! -path '*/vglite/*' ! -path '*/opengles/*' ! -path '*/sdl/*' ! -path '*/nuttx/*' ! -path '*/linux/*' ! -path '*/windows/*' ! -path '*/qnx/*' ! -path '*/tft_espi/*' ! -path '*/st_ltdc/*' ! -path '*/renesas_glcdc/*' ! -path '*/nxp_elcdif/*' ! -path '*/ft81x/*' ! -path '*/uefi/*' ! -path '*/ffmpeg/*' ! -path '*/freetype/*' ! -path '*/rlottie/*' ! -path '*/thorvg/*' ! -path '*/gif/*' ! -path '*/barcode/*' ! -path '*/qrcode/*' ! -path '*/bmp/*' ! -path '*/tiny_ttf/*' ! -path '*/fsdrv/*' ! -path '*/libpng/*' ! -path '*/libjpeg_turbo/*' ! -path '*/lz4/*' ! -path '*/rle/*' > host-output/lvgl-files.txt
xargs -a host-output/lvgl-files.txt -P 32 -I{} bash -c 'gcc "$@" -c "{}" -o "host-output/lvgl/$(echo "{}" | md5sum | cut -c1-12).o"' _ "${LV_CFLAGS[@]}" 2> host-output/lvgl-errors.txt
echo "lvgl objects: $(ls host-output/lvgl | wc -l) of $(wc -l < host-output/lvgl-files.txt); errors: $(grep -c 'error' host-output/lvgl-errors.txt); seconds: $(( $(date +%s) - start ))"
head -5 host-output/lvgl-errors.txt
INC=(-I"$LVGL" -I"$PWD/native/host-linux" -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include -Icontracts/native/include -Inative/core/include)
for f in render raster assets present draw_extensions dialog editor entry_model sd_fonts; do
  printf '%s: ' "$f"
  if g++ -std=c++17 -O1 -fsyntax-only -w -DLV_CONF_INCLUDE_SIMPLE "${INC[@]}" firmware/components/sc_platform/display/$f.cpp 2> host-output/$f.err; then echo ok; else echo "FAIL ($(grep -c 'error' host-output/$f.err) errors)"; grep -m3 'error' host-output/$f.err | cut -c1-220; fi
done
