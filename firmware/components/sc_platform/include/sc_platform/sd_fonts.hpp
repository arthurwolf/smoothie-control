#pragma once
#include "sc_platform/base.hpp"
#include "lvgl.h"

namespace smoothie_control::platform::sd_fonts {
// Targets with all nine Montserrat sizes compiled use those immutable faces and
// their generated symbol fallback without filesystem access. Other targets load
// LVGL binary fonts from <root>/data/fonts/montserrat-<size>.bin, written by
// firmware/tools/generate_sd_fonts.py. SD loading fails with "data_missing"
// naming the first absent file so the caller can show the copy-the-data screen.
// Call on the renderer's scheduler thread: LV_OS_NONE does not serialize LVGL calls.
Status load(const char *root);
// SD-loaded face closest to the requested size, or the compiled-in fallback when not loaded.
const lv_font_t *face(double size);
const lv_font_t *fallback();
bool loaded();
} // namespace smoothie_control::platform::sd_fonts
