#include "sc_platform/renderer.hpp"
#include <cmath>
#include <driver/spi_master.h>
#include <esp_lcd_st77916.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
namespace smoothie_control::platform {
static uint32_t tick_clock() {
    return static_cast<uint32_t>(now_ms());
}
Status Renderer::initialize(unsigned lines) {
    if (lvgl_owned_)
        return {"display_already_initialized", "Renderer owns the LVGL instance"};
    const auto &p = board_.profile();
    if (!board_.ready() || !p.complete || lines < 8 || lines > 60)
        return Status::failure("display_unavailable", "Complete profile and bounded buffers required");
    lv_init();
    lvgl_owned_ = true;
    lv_tick_set_cb(tick_clock);
    lv_image_cache_resize(0, true);
    buffer_bytes_ = size_t(p.width) * lines * 2;
    first_ = allocate_dma(buffer_bytes_);
    second_ = allocate_dma(buffer_bytes_);
    if (!first_ || !second_)
        return Status::failure("resource_limit", "Internal DMA partial buffers");
    esp_lcd_panel_io_spi_config_t config = ST77916_PANEL_IO_QSPI_CONFIG(p.lcd_cs, &Renderer::transferred, this);
    config.pclk_hz = 40000000;
    config.trans_queue_depth = 1;
    auto s = idf_status(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST), &config, &io_),
                        "LCD panel IO");
    if (!s.ok())
        return s;
    st77916_vendor_config_t vendor{};
    vendor.flags.use_qspi_interface = 1;
    esp_lcd_panel_dev_config_t dev{};
    dev.reset_gpio_num = -1;
    dev.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    dev.bits_per_pixel = 16;
    dev.vendor_config = &vendor;
    s = idf_status(esp_lcd_new_panel_st77916(io_, &dev, &panel_), "ST77916 panel");
    if (!s.ok())
        return s;
    s = idf_status(esp_lcd_panel_init(panel_), "ST77916 initialize");
    if (!s.ok())
        return s;
    s = idf_status(esp_lcd_panel_disp_on_off(panel_, true), "LCD display on");
    if (!s.ok())
        return s;
    display_ = lv_display_create(p.width, p.height);
    if (!display_)
        return Status::failure("resource_limit", "LVGL display");
    lv_display_set_user_data(display_, this);
    lv_display_set_color_format(display_, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display_, first_.get(), second_.get(), buffer_bytes_, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display_, &Renderer::flush);
    // Poll completion while LVGL waits; ISR never mutates LVGL state.
    lv_display_set_flush_wait_cb(display_, [](lv_display_t *d) {
        auto *self = static_cast<Renderer *>(lv_display_get_user_data(d));
        while (self->flush_pending_.load()) {
            if (self->flushes_done_.exchange(0)) {
                self->flush_pending_.store(false);
                lv_display_flush_ready(d);
                break;
            }
            vTaskDelay(1);
        }
    });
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
    static_cast<Renderer *>(context)->flushes_done_.fetch_add(1);
    return false;
}
void Renderer::flush(lv_display_t *d, const lv_area_t *area, uint8_t *pixels) {
    auto *self = static_cast<Renderer *>(lv_display_get_user_data(d));
    const size_t count = lv_area_get_width(area) * lv_area_get_height(area);
    if (count > self->buffer_bytes_ / 2) {
        self->diagnostics_.record("display_flush", {"resource_limit", "LVGL flush exceeds owned partial buffer"});
        lv_display_flush_ready(d);
        return;
    }
    // Board SPI max_transfer_sz is 360*60*2 and partial_lines <=60. Each
    // flush therefore queues one color transaction, never a partial multi-chunk
    // transfer whose early chunks could outlive a later queue failure.
    // LVGL owns host-endian RGB565; this adapter alone swaps to wire order.
    lv_draw_sw_rgb565_swap(pixels, count);
    self->flush_pending_.store(true);
    auto s = idf_status(esp_lcd_panel_draw_bitmap(self->panel_, area->x1, area->y1, area->x2 + 1, area->y2 + 1, pixels),
                        "LCD flush");
    if (!s.ok()) {
        self->diagnostics_.record("display_flush", s);
        self->flush_pending_.store(false);
        lv_display_flush_ready(d);
    }
}
Status Renderer::present(RenderFrame frame) {
    if (!surface_)
        return Status::failure("display_unavailable", "Renderer not initialized");
    if (frame.nodes.size() > 1024)
        return Status::failure("resource_limit", "Render node ceiling");
    for (const auto &n : frame.nodes) {
        for (double v :
             {n.bounds.x, n.bounds.y, n.bounds.width, n.bounds.height, n.clip.x, n.clip.y, n.clip.width, n.clip.height})
            if (!std::isfinite(v) || std::abs(v) > 32767)
                return Status::failure("render_geometry_invalid", n.id);
        if (n.draw.size() > 4096)
            return Status::failure("resource_limit", "Canvas draw ceiling");
    }
    if (editor_ && (editor_->screen != frame.screen_instance_id || editor_->plugin != frame.plugin_session_id))
        cancel_editor();
    if (editor_) {
        auto node = std::find_if(frame.nodes.begin(), frame.nodes.end(),
                                 [&](const auto &n) { return n.id == editor_->node_id; });
        if (node == frame.nodes.end() || !node->interaction.enabled ||
            node->kind != (editor_->numeric ? PrimitiveKind::number_input : PrimitiveKind::text_input))
            cancel_editor();
    }
    recovery_visible_ = false;
    recovery_choices_.clear();
    // The single UI owner calls present only between completed LVGL handler turns.
    frame_assets_.clear();
    for (const auto &n : frame.nodes)
        if (n.asset)
            if (auto asset = assets_.find(*n.asset))
                frame_assets_.push_back(std::move(asset));
    if (frame.theme_tokens)
        theme_tokens(*frame.theme_tokens);
    for (const auto &n : frame.nodes)
        for (const auto &p : n.draw)
            if (p.kind == DrawPrimitive::Kind::image)
                if (auto asset = assets_.find({package_revision_, p.asset}))
                    frame_assets_.push_back(std::move(asset));
    frame_ = std::move(frame);
    lv_obj_invalidate(surface_);
    return {};
}
void Renderer::tick() {
    if (!display_)
        return;
    if (flush_pending_.load() && flushes_done_.exchange(0)) {
        flush_pending_.store(false);
        lv_display_flush_ready(display_);
    }
    lv_timer_handler();
}
Status Renderer::shutdown() {
    // IO deletion waits for pending panel transfers before DMA buffers are freed.
    if (io_ && flush_pending_.load()) {
        while (!flushes_done_.exchange(0))
            vTaskDelay(1);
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
