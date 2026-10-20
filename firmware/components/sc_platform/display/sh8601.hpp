#pragma once
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include "sc_platform/base.hpp"
namespace smoothie_control::platform {
// Minimal SH8601/CO5300-compatible AMOLED panel over QSPI (Waveshare ESP32-C6-Touch-AMOLED-2.16).
// Written from the register values in the manufacturer's display_bsp demo, not copied from it.
Status new_panel_sh8601(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t *panel);
// Brightness 0..255 through DCS 0x51 (the board has no backlight pin).
Status sh8601_set_brightness(esp_lcd_panel_io_handle_t io, uint8_t level);
}
