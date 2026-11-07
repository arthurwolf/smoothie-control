#pragma once
/* AXS15231B QSPI panel (Waveshare ESP32-S3-Touch-LCD-3.49). Implementation: axs15231b.c. */
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Creates an esp_lcd panel over a QSPI panel IO handle (quad mode, 32-bit command word, 8-bit parameters). */
esp_err_t esp_lcd_new_panel_axs15231b(esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *config,
                                      esp_lcd_panel_handle_t *out);

#ifdef __cplusplus
}
#endif
