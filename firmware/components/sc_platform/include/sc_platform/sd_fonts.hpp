#pragma once
#include "sc_platform/base.hpp"
#include "lvgl.h"

namespace smoothie_control::platform::sd_fonts {
// Faces other than the single compiled-in fallback live on the SD card as LVGL binary fonts
// (<root>/data/fonts/montserrat-<size>.bin, written by firmware/tools/generate_sd_fonts.py).
// load() reads every face into LVGL's heap once and is idempotent; it fails with
// "data_missing" naming the first absent file so the caller can show the copy-the-data screen.
// Call on the renderer's scheduler thread: LV_OS_NONE does not serialize LVGL calls.
Status load(const char *root);
// SD-loaded face closest to the requested size, or the compiled-in fallback when not loaded.
const lv_font_t *face(double size);
const lv_font_t *fallback();
bool loaded();
} // namespace smoothie_control::platform::sd_fonts
