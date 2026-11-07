#include "sh8601.hpp"
#include <sdkconfig.h>
#if CONFIG_SC_BOARD_WS_C6_AMOLED_216 || CONFIG_SC_BOARD_WS_241_AMOLED
#include <esp_lcd_panel_interface.h>
#include <new>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
namespace smoothie_control::platform {
namespace {
// QSPI framing used by the panel: 32-bit command word = opcode<<24 | DCS command<<8.
constexpr uint32_t write_cmd = 0x02, write_color = 0x32;
struct Sh8601 : esp_lcd_panel_t {
    esp_lcd_panel_io_handle_t io;
    bool rm690b0 = false; // Waveshare 2.41: RM690B0 init sequence, landscape, 16 row panel offset.
};
Status command(esp_lcd_panel_io_handle_t io, uint8_t cmd, std::initializer_list<uint8_t> data) {
    uint8_t bytes[4]{};
    size_t n = 0;
    for (uint8_t b : data)
        bytes[n++] = b;
    return idf_status(esp_lcd_panel_io_tx_param(io, (write_cmd << 24) | (uint32_t(cmd) << 8), bytes, n), "SH8601 command");
}
esp_err_t panel_init(esp_lcd_panel_t *base) {
    auto io = static_cast<Sh8601 *>(base)->io;
    struct Step { uint8_t cmd; uint8_t length; uint8_t data[4]; int delay_ms; };
    // RM690B0 (Waveshare ESP32-S3-Touch-AMOLED-2.41), manufacturer 10_FactoryProgram sequence: vendor page 0x20
    // tweaks, RGB565, tearing line on, brightness 0, sleep out, display on, landscape (MADCTL 0x30).
    static const Step rm690b0_steps[] = {
        {0xFE, 1, {0x20}, 0}, {0x26, 1, {0x0A}, 0}, {0x24, 1, {0x80}, 0}, {0xFE, 1, {0x00}, 0}, {0x3A, 1, {0x55}, 0},
        {0xC2, 1, {0x00}, 10}, {0x35, 0, {}, 0}, {0x51, 1, {0x00}, 10}, {0x11, 0, {}, 80},
        {0x29, 0, {}, 10}, {0x36, 1, {0x30}, 0}, // brightness stays 0 until the renderer has painted GRAM black
    };
    if (static_cast<Sh8601 *>(base)->rm690b0) {
        for (const auto &step : rm690b0_steps) {
            auto s = idf_status(esp_lcd_panel_io_tx_param(io, (write_cmd << 24) | (uint32_t(step.cmd) << 8), step.data, step.length), "RM690B0 init");
            if (!s.ok())
                return ESP_FAIL;
            if (step.delay_ms)
                vTaskDelay(pdMS_TO_TICKS(step.delay_ms));
        }
        return ESP_OK;
    }
    // Manufacturer init sequence (display_bsp): sleep out, vendor page 0x20 switch, power/gamma tweaks, RGB565,
    // tearing off-effect, rotation 0x30, brightness, window 0..479, display on.
    const Step steps[] = {
        {0x11, 0, {}, 600}, {0xFE, 1, {0x20}, 0}, {0x19, 1, {0x10}, 0}, {0x1C, 1, {0xA0}, 0}, {0xFE, 1, {0x00}, 0},
        {0xC4, 1, {0x80}, 0}, {0x3A, 1, {0x55}, 0}, {0x35, 1, {0x00}, 0}, {0x36, 1, {0x30}, 0}, {0x53, 1, {0x20}, 0},
        {0x51, 1, {0xFF}, 0}, {0x63, 1, {0xFF}, 0}, {0x2A, 4, {0x00, 0x00, 0x01, 0xDF}, 0},
        {0x2B, 4, {0x00, 0x00, 0x01, 0xDF}, 0}, {0x29, 0, {}, 100},
    };
    for (const auto &step : steps) {
        auto s = idf_status(esp_lcd_panel_io_tx_param(io, (write_cmd << 24) | (uint32_t(step.cmd) << 8), step.data, step.length), "SH8601 init");
        if (!s.ok())
            return ESP_FAIL;
        if (step.delay_ms)
            vTaskDelay(pdMS_TO_TICKS(step.delay_ms));
    }
    return ESP_OK;
}
esp_err_t panel_draw(esp_lcd_panel_t *base, int x1, int y1, int x2, int y2, const void *pixels) {
    auto io = static_cast<Sh8601 *>(base)->io;
    // The controller only accepts even column/row boundaries; the renderer rounds invalidated areas accordingly.
    if ((x1 & 1) || (y1 & 1) || !((x2 - 1) & 1) || !((y2 - 1) & 1))
        return ESP_ERR_INVALID_ARG;
    const int gap = static_cast<Sh8601 *>(base)->rm690b0 ? 16 : 0; // landscape: the 600x450 window starts at row 16
    y1 += gap;
    y2 += gap;
    const int xe = x2 - 1, ye = y2 - 1;
    if (!command(io, 0x2A, {uint8_t(x1 >> 8), uint8_t(x1), uint8_t(xe >> 8), uint8_t(xe)}).ok() ||
        !command(io, 0x2B, {uint8_t(y1 >> 8), uint8_t(y1), uint8_t(ye >> 8), uint8_t(ye)}).ok())
        return ESP_FAIL;
    return esp_lcd_panel_io_tx_color(io, (write_color << 24) | (0x2Cu << 8), pixels, size_t(x2 - x1) * (y2 - y1) * 2);
}
esp_err_t panel_delete(esp_lcd_panel_t *base) {
    delete static_cast<Sh8601 *>(base);
    return ESP_OK;
}
esp_err_t panel_noop(esp_lcd_panel_t *) { return ESP_OK; }
esp_err_t panel_on_off(esp_lcd_panel_t *base, bool on) {
    return command(static_cast<Sh8601 *>(base)->io, on ? 0x29 : 0x28, {}).ok() ? ESP_OK : ESP_FAIL;
}
}
Status new_panel_sh8601(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t *panel) {
    auto *p = new (std::nothrow) Sh8601();
    if (!p)
        return Status::failure("resource_limit", "SH8601 panel object");
    p->io = io;
    p->reset = panel_noop; // Reset is a power cycle of the display rail, done before the panel is addressed.
    p->init = panel_init;
    p->del = panel_delete;
    p->draw_bitmap = panel_draw;
    p->disp_on_off = panel_on_off;
    *panel = p;
    return {};
}
Status new_panel_rm690b0(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t *panel) {
    auto s = new_panel_sh8601(io, panel);
    if (s.ok())
        static_cast<Sh8601 *>(*panel)->rm690b0 = true;
    return s;
}
Status sh8601_set_brightness(esp_lcd_panel_io_handle_t io, uint8_t level) {
    return command(io, 0x51, {level});
}
}
#endif
