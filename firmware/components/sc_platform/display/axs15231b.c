/*
 * AXS15231B QSPI panel driver for the Waveshare ESP32-S3-Touch-LCD-3.49 (172 x 640 native, RGB565).
 *
 * Ported for this firmware from the Waveshare Examples/Arduino/07_BATT_PWR_Test/src/axs15231b driver
 * (demo repository waveshareteam/ESP32-S3-Touch-LCD-3.49, no licence file in that repository). The init table below is
 * copied verbatim from that driver. Touch is not part of this file: the input component reads the controller directly.
 */
#include <stdlib.h>
#include "sdkconfig.h"
#include <stdint.h>
#include <stddef.h>
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_lcd_panel_interface.h"
#include "esp_lcd_panel_io.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "axs15231b.h"

static const char *TAG = "lcd_panel.axs15231b";

#define LCD_OPCODE_WRITE_CMD   (0x02ULL)
#define LCD_OPCODE_WRITE_COLOR (0x32ULL)
#define LCD_CMD_SWRESET 0x01
#define LCD_CMD_INVOFF  0x20
#define LCD_CMD_INVON   0x21
#define LCD_CMD_DISPOFF 0x28
#define LCD_CMD_CASET   0x2A
#define LCD_CMD_RAMWR   0x2C
#define LCD_CMD_RAMWRC  0x3C
#define LCD_CMD_SLPOUT  0x11
#define LCD_CMD_DISPON  0x29
#define LCD_CMD_MADCTL  0x36
#define LCD_CMD_COLMOD  0x3A
#define LCD_CMD_BGR_BIT 0x08

typedef struct {
    int cmd;
    const void *data;
    size_t data_bytes;
    unsigned int delay_ms;
} axs15231b_lcd_init_cmd_t;

typedef struct {
    esp_lcd_panel_t base; /* first member: the esp_lcd handle is this structure */
    esp_lcd_panel_io_handle_t io;
    int reset_gpio_num;
    int x_gap;
    int y_gap;
    uint8_t madctl_val;
    uint8_t colmod_val;
    uint8_t fb_bits_per_pixel;
    struct {
        unsigned int reset_level : 1;
    } flags;
} axs15231b_panel_t;

#if CONFIG_SC_BAR_REVISION_2
/* Waveshare V2 ESP-IDF 09_LVGL_V8_Test uses the panel's factory register settings. */
static const axs15231b_lcd_init_cmd_t vendor_specific_init_default[] = {
    {LCD_CMD_SLPOUT, NULL, 0, 100},
    {LCD_CMD_DISPON, NULL, 0, 100},
};
#else
/* V1 register table from the vendor driver. */
static const axs15231b_lcd_init_cmd_t vendor_specific_init_default[] = {
    {0xBB, (uint8_t[]){0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5A, 0xA5}, 8, 0},
    {0xA0, (uint8_t[]){0x00, 0x10, 0x00, 0x02, 0x00, 0x00, 0x64, 0x3F, 0x20, 0x05, 0x3F, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00}, 17, 0},
    {0xA2, (uint8_t[]){0x30, 0x04, 0x0A, 0x3C, 0xEC, 0x54, 0xC4, 0x30, 0xAC, 0x28, 0x7F, 0x7F, 0x7F, 0x20, 0xF8, 0x10, 0x02, 0xFF, 0xFF, 0xF0, 0x90, 0x01, 0x32, 0xA0, 0x91, 0xC0, 0x20, 0x7F, 0xFF, 0x00, 0x54}, 31, 0},
    {0xD0, (uint8_t[]){0x30, 0xAC, 0x21, 0x24, 0x08, 0x09, 0x10, 0x01, 0xAA, 0x14, 0xC2, 0x00, 0x22, 0x22, 0xAA, 0x03, 0x10, 0x12, 0x40, 0x14, 0x1E, 0x51, 0x15, 0x00, 0x40, 0x10, 0x00, 0x03, 0x3D, 0x12}, 30, 0},
    {0xA3, (uint8_t[]){0xA0, 0x06, 0xAA, 0x08, 0x08, 0x02, 0x0A, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x55, 0x55}, 22, 0},
    {0xC1, (uint8_t[]){0x33, 0x04, 0x02, 0x02, 0x71, 0x05, 0x24, 0x55, 0x02, 0x00, 0x41, 0x00, 0x53, 0xFF, 0xFF, 0xFF, 0x4F, 0x52, 0x00, 0x4F, 0x52, 0x00, 0x45, 0x3B, 0x0B, 0x02, 0x0D, 0x00, 0xFF, 0x40}, 30, 0},
    {0xC3, (uint8_t[]){0x00, 0x00, 0x00, 0x50, 0x03, 0x00, 0x00, 0x00, 0x01, 0x80, 0x01}, 11, 0},
    {0xC4, (uint8_t[]){0x00, 0x24, 0x33, 0x90, 0x50, 0xea, 0x64, 0x32, 0xC8, 0x64, 0xC8, 0x32, 0x90, 0x90, 0x11, 0x06, 0xDC, 0xFA, 0x04, 0x03, 0x80, 0xFE, 0x10, 0x10, 0x00, 0x0A, 0x0A, 0x44, 0x50}, 29, 0},
    {0xC5, (uint8_t[]){0x18, 0x00, 0x00, 0x03, 0xFE, 0x78, 0x33, 0x20, 0x30, 0x10, 0x88, 0xDE, 0x0D, 0x08, 0x0F, 0x0F, 0x01, 0x78, 0x33, 0x20, 0x10, 0x10, 0x80}, 23, 0},
    {0xC6, (uint8_t[]){0x05, 0x0A, 0x05, 0x0A, 0x00, 0xE0, 0x2E, 0x0B, 0x12, 0x22, 0x12, 0x22, 0x01, 0x00, 0x00, 0x3F, 0x6A, 0x18, 0xC8, 0x22}, 20, 0},
    {0xC7, (uint8_t[]){0x50, 0x32, 0x28, 0x00, 0xa2, 0x80, 0x8f, 0x00, 0x80, 0xff, 0x07, 0x11, 0x9F, 0x6f, 0xff, 0x26, 0x0c, 0x0d, 0x0e, 0x0f}, 20, 0},
    {0xC9, (uint8_t[]){0x33, 0x44, 0x44, 0x01}, 4, 0},
    {0xCF, (uint8_t[]){0x34, 0x1E, 0x88, 0x58, 0x13, 0x18, 0x56, 0x18, 0x1E, 0x68, 0xF7, 0x00, 0x65, 0x0C, 0x22, 0xC4, 0x0C, 0x77, 0x22, 0x44, 0xAA, 0x55, 0x04, 0x04, 0x12, 0xA0, 0x08}, 27, 0},
    {0xD5, (uint8_t[]){0x3E, 0x3E, 0x88, 0x00, 0x44, 0x04, 0x78, 0x33, 0x20, 0x78, 0x33, 0x20, 0x04, 0x28, 0xD3, 0x47, 0x03, 0x03, 0x03, 0x03, 0x86, 0x00, 0x00, 0x00, 0x30, 0x52, 0x3f, 0x40, 0x40, 0x96}, 30, 0},
    {0xD6, (uint8_t[]){0x10, 0x32, 0x54, 0x76, 0x98, 0xBA, 0xDC, 0xFE, 0x95, 0x00, 0x01, 0x83, 0x75, 0x36, 0x20, 0x75, 0x36, 0x20, 0x3F, 0x03, 0x03, 0x03, 0x10, 0x10, 0x00, 0x04, 0x51, 0x20, 0x01, 0x00}, 30, 0},
    {0xD7, (uint8_t[]){0x0a, 0x08, 0x0e, 0x0c, 0x1E, 0x18, 0x19, 0x1F, 0x00, 0x1F, 0x1A, 0x1F, 0x3E, 0x3E, 0x04, 0x00, 0x1F, 0x1F, 0x1F}, 19, 0},
    {0xD8, (uint8_t[]){0x0B, 0x09, 0x0F, 0x0D, 0x1E, 0x18, 0x19, 0x1F, 0x01, 0x1F, 0x1A, 0x1F}, 12, 0},
    {0xD9, (uint8_t[]){0x00, 0x0D, 0x0F, 0x09, 0x0B, 0x1F, 0x18, 0x19, 0x1F, 0x01, 0x1E, 0x1A, 0x1F}, 13, 0},
    {0xDD, (uint8_t[]){0x0C, 0x0E, 0x08, 0x0A, 0x1F, 0x18, 0x19, 0x1F, 0x00, 0x1E, 0x1A, 0x1F}, 12, 0},
    {0xDF, (uint8_t[]){0x44, 0x73, 0x4B, 0x69, 0x00, 0x0A, 0x02, 0x90}, 8, 0},
    {0xE0, (uint8_t[]){0x19, 0x20, 0x0A, 0x13, 0x0E, 0x09, 0x12, 0x28, 0xD4, 0x24, 0x0C, 0x35, 0x13, 0x31, 0x36, 0x2f, 0x03}, 17, 0},
    {0xE1, (uint8_t[]){0x38, 0x20, 0x09, 0x12, 0x0E, 0x08, 0x12, 0x28, 0xC5, 0x24, 0x0C, 0x34, 0x12, 0x31, 0x36, 0x2f, 0x27}, 17, 0},
    {0xE2, (uint8_t[]){0x19, 0x20, 0x0A, 0x11, 0x09, 0x06, 0x11, 0x25, 0xD4, 0x22, 0x0B, 0x33, 0x12, 0x2D, 0x32, 0x2f, 0x03}, 17, 0},
    {0xE3, (uint8_t[]){0x38, 0x20, 0x0A, 0x11, 0x09, 0x06, 0x11, 0x25, 0xC4, 0x21, 0x0A, 0x32, 0x11, 0x2C, 0x32, 0x2f, 0x27}, 17, 0},
    {0xE4, (uint8_t[]){0x19, 0x20, 0x0D, 0x14, 0x0D, 0x08, 0x12, 0x2A, 0xD4, 0x26, 0x0E, 0x35, 0x13, 0x34, 0x39, 0x2f, 0x03}, 17, 0},
    {0xE5, (uint8_t[]){0x38, 0x20, 0x0D, 0x13, 0x0D, 0x07, 0x12, 0x29, 0xC4, 0x25, 0x0D, 0x35, 0x12, 0x33, 0x39, 0x2f, 0x27}, 17, 0},
    {0xBB, (uint8_t[]){0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 8, 0},
    {0x13, (uint8_t[]){0x00}, 0, 0},
    {0x11, (uint8_t[]){0x00}, 0, 200},
    {0x29, (uint8_t[]){0x00}, 0, 200},
    /* Renderer clears the entire display with real quad-mode color transfers
     * before enabling the backlight. Leave the controller in display-on mode. */
};

#endif
static esp_err_t tx_param(axs15231b_panel_t *p, int lcd_cmd, const void *param, size_t param_size)
{
    lcd_cmd &= 0xff;
    lcd_cmd <<= 8;
    lcd_cmd |= LCD_OPCODE_WRITE_CMD << 24;
    return esp_lcd_panel_io_tx_param(p->io, lcd_cmd, param, param_size);
}

static esp_err_t tx_color(axs15231b_panel_t *p, int lcd_cmd, const void *param, size_t param_size)
{
    lcd_cmd &= 0xff;
    lcd_cmd <<= 8;
    lcd_cmd |= LCD_OPCODE_WRITE_COLOR << 24;
    return esp_lcd_panel_io_tx_color(p->io, lcd_cmd, param, param_size);
}

static esp_err_t panel_del(esp_lcd_panel_t *panel)
{
    axs15231b_panel_t *p = (axs15231b_panel_t *)panel;
    if (p->reset_gpio_num >= 0)
        gpio_reset_pin(p->reset_gpio_num);
    free(p);
    return ESP_OK;
}

static esp_err_t panel_reset(esp_lcd_panel_t *panel)
{
    axs15231b_panel_t *p = (axs15231b_panel_t *)panel;
    /* A panel that survived the RST button may be mid-state: blank it and put it to sleep first (errors ignored, the
     * hardware reset below recovers it anyway), then reset with a pulse well above the 10 ms minimum. */
    (void)tx_param(p, 0x28 /* DISPOFF */, NULL, 0);
    (void)tx_param(p, 0x10 /* SLPIN */, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    if (p->reset_gpio_num >= 0) { /* hardware reset pulse, as the vendor driver does */
        gpio_set_level(p->reset_gpio_num, !p->flags.reset_level);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(p->reset_gpio_num, p->flags.reset_level);
        vTaskDelay(pdMS_TO_TICKS(30));
        gpio_set_level(p->reset_gpio_num, !p->flags.reset_level);
        vTaskDelay(pdMS_TO_TICKS(150));
    }
    /* Software reset as well: covers a board whose RST line is not the pin we pulse (the revision is unverified). */
    ESP_RETURN_ON_ERROR(tx_param(p, LCD_CMD_SWRESET, NULL, 0), TAG, "software reset failed");
    vTaskDelay(pdMS_TO_TICKS(150));
    return ESP_OK;
}

static esp_err_t panel_init(esp_lcd_panel_t *panel)
{
    axs15231b_panel_t *p = (axs15231b_panel_t *)panel;
    ESP_RETURN_ON_ERROR(tx_param(p, LCD_CMD_SLPOUT, NULL, 0), TAG, "sleep out failed");
    vTaskDelay(pdMS_TO_TICKS(150)); /* the controller needs 120 ms after sleep-out before further commands */
    ESP_RETURN_ON_ERROR(tx_param(p, LCD_CMD_MADCTL, &p->madctl_val, 1), TAG, "MADCTL failed");
    ESP_RETURN_ON_ERROR(tx_param(p, LCD_CMD_COLMOD, &p->colmod_val, 1), TAG, "COLMOD failed");
    const size_t count = sizeof(vendor_specific_init_default) / sizeof(vendor_specific_init_default[0]);
    for (size_t i = 0; i < count; ++i) {
        const axs15231b_lcd_init_cmd_t *c = &vendor_specific_init_default[i];
        ESP_RETURN_ON_ERROR(tx_param(p, c->cmd, c->data, c->data_bytes), TAG, "init command failed");
        vTaskDelay(pdMS_TO_TICKS(c->delay_ms));
    }
    ESP_LOGI(TAG, "init sequence sent (%u commands)", (unsigned)count);
    return ESP_OK;
}

static esp_err_t panel_draw_bitmap(esp_lcd_panel_t *panel, int x_start, int y_start, int x_end, int y_end, const void *color_data)
{
    axs15231b_panel_t *p = (axs15231b_panel_t *)panel;
    ESP_RETURN_ON_FALSE(x_start < x_end && y_start < y_end, ESP_ERR_INVALID_ARG, TAG, "window must be non-empty");
    x_start += p->x_gap;
    x_end += p->x_gap;
    y_start += p->y_gap;
    y_end += p->y_gap;
    const uint8_t cols[4] = {(uint8_t)(x_start >> 8), (uint8_t)x_start, (uint8_t)((x_end - 1) >> 8), (uint8_t)(x_end - 1)};
    ESP_RETURN_ON_ERROR(tx_param(p, LCD_CMD_CASET, cols, sizeof(cols)), TAG, "CASET failed");
    /* This panel's QSPI transfer advances rows through RAMWR/RAMWRC; a row
       window command corrupts the image, so match the vendor transfer sequence. */
    const size_t len = (size_t)(x_end - x_start) * (size_t)(y_end - y_start) * p->fb_bits_per_pixel / 8;
    /* The vendor driver starts a frame with RAMWR only for a strip at row zero and continues with RAMWRC otherwise. */
    return tx_color(p, y_start == 0 ? LCD_CMD_RAMWR : LCD_CMD_RAMWRC, color_data, len);
}

static esp_err_t panel_invert_color(esp_lcd_panel_t *panel, bool invert)
{
    return tx_param((axs15231b_panel_t *)panel, invert ? LCD_CMD_INVON : LCD_CMD_INVOFF, NULL, 0);
}

static esp_err_t panel_disp_on_off(esp_lcd_panel_t *panel, bool on)
{
    return tx_param((axs15231b_panel_t *)panel, on ? LCD_CMD_DISPON : LCD_CMD_DISPOFF, NULL, 0);
}

static esp_err_t panel_set_gap(esp_lcd_panel_t *panel, int x_gap, int y_gap)
{
    axs15231b_panel_t *p = (axs15231b_panel_t *)panel;
    p->x_gap = x_gap;
    p->y_gap = y_gap;
    return ESP_OK;
}

// Rotation is not implemented: the board runs native portrait only. swap_xy takes one flag, mirror takes two.
static esp_err_t panel_unsupported_swap(esp_lcd_panel_t *panel, bool swap)
{
    (void)panel; (void)swap;
    return ESP_ERR_NOT_SUPPORTED;
}

static esp_err_t panel_unsupported(esp_lcd_panel_t *panel, bool a, bool b)
{
    (void)panel; (void)a; (void)b;
    return ESP_ERR_NOT_SUPPORTED; /* the bar is drawn in its native orientation; rotation is a later step */
}

esp_err_t esp_lcd_new_panel_axs15231b(esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *config,
                                      esp_lcd_panel_handle_t *out)
{
    ESP_RETURN_ON_FALSE(io && config && out, ESP_ERR_INVALID_ARG, TAG, "invalid argument");
    ESP_RETURN_ON_FALSE(config->bits_per_pixel == 16, ESP_ERR_NOT_SUPPORTED, TAG, "only RGB565 is supported");
    ESP_RETURN_ON_FALSE(config->color_space == LCD_RGB_ELEMENT_ORDER_RGB, ESP_ERR_NOT_SUPPORTED, TAG, "only RGB order is supported");
    axs15231b_panel_t *p = calloc(1, sizeof(axs15231b_panel_t));
    ESP_RETURN_ON_FALSE(p, ESP_ERR_NO_MEM, TAG, "no memory for the panel");
    p->io = io;
    p->reset_gpio_num = config->reset_gpio_num;
    p->flags.reset_level = config->flags.reset_active_high;
    p->madctl_val = 0;
    p->colmod_val = 0x55; /* RGB565 */
    p->fb_bits_per_pixel = 16;
    if (p->reset_gpio_num >= 0) {
        const gpio_config_t gpio = {.mode = GPIO_MODE_OUTPUT, .pin_bit_mask = 1ULL << p->reset_gpio_num};
        if (gpio_config(&gpio) != ESP_OK) {
            free(p);
            return ESP_FAIL;
        }
    }
    p->base.del = panel_del;
    p->base.reset = panel_reset;
    p->base.init = panel_init;
    p->base.draw_bitmap = panel_draw_bitmap;
    p->base.invert_color = panel_invert_color;
    p->base.set_gap = panel_set_gap;
    p->base.mirror = panel_unsupported;
    p->base.swap_xy = panel_unsupported_swap;
    p->base.disp_on_off = panel_disp_on_off;
    *out = &p->base;
    return ESP_OK;
}
