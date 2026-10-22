#include "sc_platform/renderer.hpp"
#include "sc_platform/debug.hpp"
#include <algorithm>
#include <cmath>
#include <driver/spi_master.h>
#include <sdkconfig.h>
#if !CONFIG_IDF_TARGET_ESP32C6
#include <esp_lcd_st77916.h>
#endif
#include "sh8601.hpp"
#include <esp_log.h>
#if !CONFIG_IDF_TARGET_ESP32C6
#include "st77916_original.hpp"
#endif
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
namespace smoothie_control::platform {
#ifdef CONFIG_SC_DISPLAY_PCLK_HZ
static constexpr int lcd_pclk_hz = CONFIG_SC_DISPLAY_PCLK_HZ;
#else
static constexpr int lcd_pclk_hz = 40000000;
#endif
static constexpr unsigned min_strip_rows = 8;
// LVGL schedules its own renders (animations) on this timer; invalidations are answered sooner by present() and tick().
static constexpr uint32_t refresh_fallback_ms = 16;
static uint32_t tick_clock() {
    return static_cast<uint32_t>(now_ms());
}
// Probes the largest free block first: a failed heap_caps_malloc trips the global allocation-failure boundary.
static DmaBuffer allocate_dma_if_free(size_t bytes) {
    if (heap_caps_get_largest_free_block(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL) < bytes)
        return {};
    return allocate_dma(bytes);
}
Status Renderer::initialize(unsigned lines) {
    if (lvgl_owned_)
        return {"display_already_initialized", "Renderer owns the LVGL instance"};
    const auto &p = board_.profile();
    if (!board_.ready() || !p.complete || lines < min_strip_rows || lines > 60)
        return Status::failure("display_unavailable", "Complete profile and bounded buffers required");
    lv_init();
    lvgl_owned_ = true;
    lv_tick_set_cb(tick_clock);
    lv_image_cache_resize(0, true);
    // `lines` is the preferred strip height: shrink it while internal DMA RAM cannot hold both buffers.
    unsigned rows = lines;
    for (;;) {
        buffer_bytes_ = size_t(p.width) * rows * 2;
        first_ = allocate_dma_if_free(buffer_bytes_);
        second_ = first_ ? allocate_dma_if_free(buffer_bytes_) : DmaBuffer{};
        if (second_)
            break;
        first_.reset();
        if (rows == min_strip_rows)
            return Status::failure("resource_limit", "Internal DMA partial buffers");
        // Quarter steps keep the strips as tall as the free block allows: halving threw away up to half of it.
        rows = std::max(min_strip_rows, rows - std::max(1u, rows / 4));
    }
    if (rows != lines)
        ESP_LOGW("sc_display", "Partial buffers reduced from %u to %u rows: internal DMA RAM", lines, rows);
    flush_done_ = xSemaphoreCreateBinary();
    if (!flush_done_)
        return Status::failure("resource_limit", "LCD completion semaphore");
    // Emulation: no panel IO exists. flush() draws nothing and completes at once; the debug tap holds the pixels.
    Status s;
    if (!p.emulated) {
#if !CONFIG_SC_BOARD_WS_C6_AMOLED_216
        esp_lcd_panel_io_spi_config_t config = ST77916_PANEL_IO_QSPI_CONFIG(p.lcd_cs, &Renderer::transferred, this);
        config.pclk_hz = p.id=="waveshare-original-touch-185" ? 3000000 : lcd_pclk_hz;
        // LVGL serializes strips, so the second slot is only headroom for a multi-chunk transfer.
        config.trans_queue_depth = 2;
        s = idf_status(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST), &config, &io_),
                            "LCD panel IO");
        if (!s.ok())
            return s;
        st77916_vendor_config_t vendor{};
        vendor.flags.use_qspi_interface = 1;
        if(p.id=="waveshare-original-touch-185") {
            uint8_t identity[4]{};
            s=idf_status(esp_lcd_panel_io_rx_param(io_,(0x0bU<<24)|(0x04U<<8),identity,sizeof(identity)),"LCD read identity");
            if(!s.ok())return s;
            ESP_LOGI("sc_display","LCD identity: %02x %02x %02x %02x",identity[0],identity[1],identity[2],identity[3]);
            if(identity[0]==0 && identity[1]==0x02 && identity[2]==0x7f && identity[3]==0x7f) {
                vendor.init_cmds=original_02_commands;
                vendor.init_cmds_size=sizeof(original_02_commands)/sizeof(original_02_commands[0]);
            } else if(identity[0]==0 && identity[1]==0x7f && identity[2]==0x7f && identity[3]==0x7f) {
                vendor.init_cmds=original_7f_commands;
                vendor.init_cmds_size=sizeof(original_7f_commands)/sizeof(original_7f_commands[0]);
            } else return {"display_panel_unknown","LCD identity has no manufacturer-evidenced initialization"};
            s=idf_status(esp_lcd_panel_io_del(io_),"LCD identity IO release");
            if(!s.ok())return s;
            io_=nullptr;config.pclk_hz=lcd_pclk_hz;
            s=idf_status(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST),&config,&io_),"LCD drawing IO");
            if(!s.ok())return s;
        }
        esp_lcd_panel_dev_config_t dev{};
        dev.reset_gpio_num = -1;
        dev.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        dev.bits_per_pixel = 16;
        dev.vendor_config = &vendor;
        s = idf_status(esp_lcd_new_panel_st77916(io_, &dev, &panel_), "ST77916 panel");
        if (!s.ok())
            return s;
        s=idf_status(esp_lcd_panel_reset(panel_),"ST77916 software reset");
        if(!s.ok())return s;
        s = idf_status(esp_lcd_panel_init(panel_), "ST77916 initialize");
        if (!s.ok())
            return s;
        s = idf_status(esp_lcd_panel_disp_on_off(panel_, true), "LCD display on");
        if (!s.ok())
            return s;

#else
        esp_lcd_panel_io_spi_config_t config{};
        config.cs_gpio_num = p.lcd_cs;
        config.dc_gpio_num = -1;
        config.spi_mode = 0;
        config.pclk_hz = lcd_pclk_hz;
        config.trans_queue_depth = 2;
        config.on_color_trans_done = &Renderer::transferred;
        config.user_ctx = this;
        config.lcd_cmd_bits = 32;
        config.lcd_param_bits = 8;
        config.flags.quad_mode = 1;
        s = idf_status(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST), &config, &io_),
                       "LCD panel IO");
        if (!s.ok())
            return s;
        s = new_panel_sh8601(io_, &panel_);
        if (!s.ok())
            return s;
        // The AMOLED has no reset pin: the display rail was power cycled by Board before this point.
        s = idf_status(esp_lcd_panel_init(panel_), "SH8601 initialize");
        if (!s.ok())
            return s;
#endif
    }
    display_ = lv_display_create(p.width, p.height);
    if (!display_)
        return Status::failure("resource_limit", "LVGL display");
    lv_display_set_user_data(display_, this);
    lv_display_set_color_format(display_, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display_, first_.get(), second_.get(), buffer_bytes_, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display_, &Renderer::flush);
#if CONFIG_SC_BOARD_WS_C6_AMOLED_216
    // SH8601 accepts only even column/row boundaries: grow every invalidated area to even start and odd end.
    lv_display_add_event_cb(display_, [](lv_event_t *event) {
        auto *area = static_cast<lv_area_t *>(lv_event_get_param(event));
        area->x1 &= ~1;
        area->y1 &= ~1;
        area->x2 |= 1;
        area->y2 |= 1;
    }, LV_EVENT_INVALIDATE_AREA, nullptr);
#endif
    // LVGL waits here for the previous strip. The ISR only signals; LVGL state is touched from this task alone.
    lv_display_set_flush_wait_cb(display_, [](lv_display_t *d) {
        auto *self = static_cast<Renderer *>(lv_display_get_user_data(d));
        const auto started = now_ms();
        bool reported = false;
        while (self->flush_pending_.load()) {
            self->complete_flush();
            if (!self->flush_pending_.load()) {
                break;
            }
            if (!reported && now_ms() - started >= 1000) {
                ESP_LOGE("sc_display", "LCD transfer completion missing after 1000 ms; retaining DMA buffer");
                reported = true;
            }
            xSemaphoreTake(self->flush_done_, pdMS_TO_TICKS(100));
        }
    });
    lv_display_add_event_cb(display_, &Renderer::refresh_request, LV_EVENT_REFR_REQUEST, this);
    lv_timer_set_period(lv_display_get_refr_timer(display_), refresh_fallback_ms);
    surface_ = lv_obj_create(lv_display_get_screen_active(display_));
    if (!surface_)
        return {"resource_limit", "LVGL surface"};
    lv_obj_remove_style_all(surface_);
    lv_obj_set_size(surface_, p.width, p.height);
    lv_obj_remove_flag(surface_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(surface_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(lv_display_get_screen_active(display_), lv_color_black(), 0);
    lv_obj_add_event_cb(surface_, &Renderer::draw, LV_EVENT_DRAW_MAIN, this);
    return board_.backlight(true);
}
bool Renderer::transferred(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *context) {
    auto *self = static_cast<Renderer *>(context);
    self->flushes_done_.fetch_add(1);
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(self->flush_done_, &woken);
    if (auto task = self->wake_task_.load())
        vTaskNotifyGiveFromISR(task, &woken);
    return woken == pdTRUE;
}
void Renderer::refresh_request(lv_event_t *event) {
    static_cast<Renderer *>(lv_event_get_user_data(event))->refresh_requested_ = true;
}
void Renderer::flush(lv_display_t *d, const lv_area_t *area, uint8_t *pixels) {
    auto *self = static_cast<Renderer *>(lv_display_get_user_data(d));
    const size_t count = lv_area_get_width(area) * lv_area_get_height(area);
    if (count > self->buffer_bytes_ / 2) {
        debug_fail_frame();
        self->diagnostics_.record("display_flush", {"resource_limit", "LVGL flush exceeds owned partial buffer"});
        lv_display_flush_ready(d);
        return;
    }
    // Board SPI max_transfer_sz is width*60*2 and partial_lines <=60. Each
    // flush therefore queues one color transaction, never a partial multi-chunk
    // transfer whose early chunks could outlive a later queue failure.
    // LVGL owns host-endian RGB565; this adapter alone swaps to wire order.
    debug_flush(area->x1,area->y1,area->x2,area->y2,pixels,lv_display_flush_is_last(d),self->frame_.revision);
    if (!self->panel_) { // Emulated board: the strip is "transferred" as soon as the debug tap has copied it.
        xSemaphoreTake(self->flush_done_, 0);
        self->flush_pending_.store(true);
        self->flushes_done_.fetch_add(1);
        xSemaphoreGive(self->flush_done_);
        if (auto task = self->wake_task_.load())
            xTaskNotifyGive(task);
        return;
    }
    lv_draw_sw_rgb565_swap(pixels, count);
    xSemaphoreTake(self->flush_done_, 0); // drop a token left by a completion that complete_flush() consumed
    self->flush_pending_.store(true);
    auto s = idf_status(esp_lcd_panel_draw_bitmap(self->panel_, area->x1, area->y1, area->x2 + 1, area->y2 + 1, pixels),
                        "LCD flush");
    if (!s.ok()) {
        debug_fail_frame();
        self->diagnostics_.record("display_flush", s);
        self->flush_pending_.store(false);
        lv_display_flush_ready(d);
    }
}
void Renderer::complete_flush() {
    if (!display_)
        return;
    if (flush_pending_.load() && flushes_done_.exchange(0)) {
        flush_pending_.store(false);
        debug_complete();
        lv_display_flush_ready(display_);
    }
}
void Renderer::refresh_now() {
    if (!display_ || !refresh_requested_)
        return;
    refresh_requested_ = false;
    DebugSpan debug_draw("lvgl");
    lv_refr_now(display_);
}
void Renderer::tick() {
    if (!display_)
        return;
    complete_flush();
    refresh_now();
    DebugSpan debug_timers("lvgl_timers");
    lv_timer_handler();
}
Status Renderer::shutdown() {
    // IO deletion waits for pending panel transfers before DMA buffers are freed.
    if (io_ && flush_pending_.load()) {
        while (!flushes_done_.exchange(0))
            xSemaphoreTake(flush_done_, pdMS_TO_TICKS(100));
        flush_pending_.store(false);
        if (display_)
            lv_display_flush_ready(display_);
    }
    cancel_dialog();
    cancel_editor();
    recovery_choices_.clear();
    frame_assets_.clear();
    frame_.nodes.clear();
    if (display_) {
        lv_display_delete(display_);
        display_ = nullptr;
        surface_ = nullptr;
    }
    if (panel_) {
        auto s = idf_status(esp_lcd_panel_del(panel_), "panel delete");
        if (!s.ok())
            return s;
        panel_ = nullptr;
    }
    if (io_) {
        auto s = idf_status(esp_lcd_panel_io_del(io_), "panel IO delete");
        if (!s.ok())
            return s;
        io_ = nullptr;
    }
    if (flush_done_) {
        vSemaphoreDelete(flush_done_);
        flush_done_ = nullptr;
    }
    first_.reset();
    second_.reset();
    // Decoders and their cache entries require the global LVGL instance.
    // The application joins all producers before retiring this renderer.
    assets_.clear();
    font_themes_.clear();
    if (lvgl_owned_) {
        lv_deinit();
        lvgl_owned_ = false;
    }
    return {};
}
} // namespace smoothie_control::platform
