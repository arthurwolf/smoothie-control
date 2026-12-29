#pragma once
#include "sc_platform/base.hpp"
#include "lvgl.h"

namespace smoothie_control::platform::sd_fonts {
// Load LVGL binary fonts from <root>/data/fonts/montserrat-<size>.bin, written by
// firmware/tools/generate_sd_fonts.py. SD loading fails with "data_missing"
// naming the first absent file so the caller can show the copy-the-data screen.
// Compiled faces remain available as a fallback before SD fonts are loaded.
// A changed mount generation requires a restart; existing renderer plans may
// still hold face pointers. Call on the renderer's scheduler thread: LV_OS_NONE
// does not serialize LVGL calls.
Status load(const char *root, uint64_t mount_generation = 0);
// SD-loaded face closest to the requested size, or the compiled-in fallback when not loaded.
const lv_font_t *face(double size, bool mono = false);
const lv_font_t *fallback();
bool loaded();
// A generation tracks observed mount transitions, not undetected card swaps.
bool loaded_for(uint64_t mount_generation);
} // namespace smoothie_control::platform::sd_fonts
