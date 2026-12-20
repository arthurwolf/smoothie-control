#include "sc_platform/renderer.hpp"
#include "sc_platform/debug.hpp"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <driver/spi_master.h>
#include <sdkconfig.h>
#if !CONFIG_IDF_TARGET_ESP32C6
#include <esp_lcd_st77916.h>
#endif
#include "sh8601.hpp"
#include "axs15231b.h"
#include <esp_log.h>
#include <esp_system.h>
#include <esp_rom_sys.h>
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
#include <esp_rom_uart.h>
#endif
#include <cstdio>
#if CONFIG_IDF_TARGET_ESP32S3
#include <esp_lcd_panel_rgb.h>
#include <esp_lcd_panel_ops.h>
#endif
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
#include <esp_attr.h>
#include <esp_timer.h>
#include <esp_system.h>
#include <esp_attr.h>
#endif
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
// LVGL schedules animations on this timer; present() marks the surface dirty and tick() refreshes it after staging.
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
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
// Picks the tallest pair of scan-out bounce buffers that still leaves internal DMA RAM for the rest of the application.
// Each extra row gives the pixel clock more time before an interrupt or memory stall can starve it (a visible glitch).
// Rows must divide the panel height; the probe runs first because a failed heap_caps_malloc trips the allocation boundary.
static unsigned choose_bounce_rows(unsigned width, unsigned height) {
    constexpr unsigned candidates[] = {20, 16, 12, 10, 8, 6, 5};
    constexpr unsigned minimum_rows = 4;
    constexpr size_t reserve_bytes = 16 * 1024;
    const auto caps = MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL;
    for (unsigned rows : candidates) {
        const size_t bytes = size_t(width) * rows * sizeof(uint16_t);
        if (height % rows != 0 || heap_caps_get_largest_free_block(caps) < bytes ||
            heap_caps_get_free_size(caps) < 2 * bytes + reserve_bytes)
            continue;
        // The driver needs two separate blocks. Reserve the first, then require a second contiguous block, so a
        // fragmented heap (the largest block alone is not enough) selects a smaller pair instead of failing the boot.
        void *first = heap_caps_malloc(bytes, caps);
        const bool pair_fits = first && heap_caps_get_largest_free_block(caps) >= bytes + 1024;
        heap_caps_free(first);
        if (pair_fits)
            return rows;
    }
    return minimum_rows;
}
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50 && CONFIG_SC_CROW_DOUBLE_BUFFER
// Survives the software reset that follows a failed self-check, so the next boot starts in single-buffer mode.
static constexpr uint32_t crow_single_buffer_token = 0x53424646;
static RTC_NOINIT_ATTR uint32_t crow_single_buffer_magic;
#endif
// Runs `fn` on the given CPU (a short-lived pinned task) and waits for it. The RGB panel's interrupts are allocated on
// the CPU that creates it, so this chooses where the bounce-buffer refill runs. Runs inline when already there.
static esp_err_t run_on_core(BaseType_t core, esp_err_t (*fn)(void *), void *arg) {
    if (xPortGetCoreID() == core)
        return fn(arg);
    struct Call {
        esp_err_t (*fn)(void *);
        void *arg;
        esp_err_t result;
        SemaphoreHandle_t done;
    } call{fn, arg, ESP_FAIL, xSemaphoreCreateBinary()};
    if (!call.done)
        return fn(arg);
    const auto entry = [](void *p) {
        auto *c = static_cast<Call *>(p);
        c->result = c->fn(c->arg);
        xSemaphoreGive(c->done);
        vTaskDelete(nullptr);
    };
    if (xTaskCreatePinnedToCore(entry, "sc_rgb_init", 6144, &call, tskIDLE_PRIORITY + 5, nullptr, core) != pdPASS) {
        vSemaphoreDelete(call.done);
        return fn(arg);
    }
    xSemaphoreTake(call.done, portMAX_DELAY);
    vSemaphoreDelete(call.done);
    return call.result;
}
struct RgbBringUp {
    const esp_lcd_rgb_panel_config_t *config;
    esp_lcd_panel_handle_t *panel;
    Renderer *owner;
    bool (*vsync)(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *);
    bool (*frame)(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *);
    const char *failed_step;
};
// Creates, hooks, resets and starts the panel. Callbacks are registered before the first frame is scanned.
static esp_err_t bring_up_rgb_panel(void *arg) {
    auto *b = static_cast<RgbBringUp *>(arg);
    esp_err_t err = esp_lcd_new_rgb_panel(b->config, b->panel);
    if (err != ESP_OK) { b->failed_step = "RGB panel"; return err; }
#if CONFIG_SC_CROW_SCAN_STATS || CONFIG_SC_CROW_DOUBLE_BUFFER
    esp_lcd_rgb_panel_event_callbacks_t callbacks{};
    callbacks.on_vsync = b->vsync;
    callbacks.on_frame_buf_complete = b->frame;
    err = esp_lcd_rgb_panel_register_event_callbacks(*b->panel, &callbacks, b->owner);
    if (err != ESP_OK) { b->failed_step = "RGB panel callbacks"; return err; }
#endif
    err = esp_lcd_panel_reset(*b->panel);
    if (err != ESP_OK) { b->failed_step = "RGB panel reset"; return err; }
    err = esp_lcd_panel_init(*b->panel);
    if (err != ESP_OK) b->failed_step = "RGB panel initialize";
    return err;
}
static bool IRAM_ATTR crow_vsync_cb(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *ctx) {
    return static_cast<Renderer *>(ctx)->scan_vsync_isr();
}
static bool IRAM_ATTR crow_frame_cb(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *ctx) {
    return static_cast<Renderer *>(ctx)->scan_frame_isr();
}
bool IRAM_ATTR Renderer::scan_vsync_isr() {
    scan_counters_.record_vsync(static_cast<uint32_t>(esp_timer_get_time()));
    return false;
}
// The driver has queued the last chunk of a frame and adopted any framebuffer requested since: a pending flip is done.
bool IRAM_ATTR Renderer::scan_frame_isr() {
    scan_counters_.frames.fetch_add(1, std::memory_order_relaxed);
    if (!flip_.on_frame())
        return false;
    flushes_done_.fetch_add(1);
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(flush_done_, &woken);
    if (auto task = wake_task_.load())
        vTaskNotifyGiveFromISR(task, &woken);
    return woken == pdTRUE;
}
#endif
std::string Renderer::scan_stats_line() const {
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50 && CONFIG_SC_CROW_SCAN_STATS
    if (!panel_)
        return {};
    char text[200];
    snprintf(text, sizeof text, "scan mode=%s vsyncs=%u frames=%u long_frames=%u max_period_us=%u nominal_us=%u flips=%u flip_wait_max_ms=%u",
             direct_mode_ ? "double" : "single", unsigned(scan_counters_.vsyncs.load()), unsigned(scan_counters_.frames.load()),
             unsigned(scan_counters_.long_frames.load()), unsigned(scan_counters_.max_period_us.load()), unsigned(scan_nominal_us_),
             unsigned(scan_flips_), unsigned(scan_flip_wait_max_ms_));
    return text;
#else
    return {};
#endif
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
    // The RGB driver copies render strips into its PSRAM framebuffer; only its scanout bounce buffers need DMA RAM.
    unsigned rows = lines;
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50 && CONFIG_SC_CROW_DOUBLE_BUFFER
    if (esp_reset_reason() == ESP_RST_POWERON)
        crow_single_buffer_magic = 0; // RTC_NOINIT memory is undefined after a power cycle
    const bool double_buffer_refused = crow_single_buffer_magic == crow_single_buffer_token;
    if (double_buffer_refused)
        ESP_LOGE("sc_display", "Double framebuffer refused after a blank self-check on the previous boot: single buffer");
    // LVGL draws straight into the panel's two framebuffers when its row stride equals the framebuffer's.
    direct_mode_ = p.panel == PanelKind::rgb_parallel && !double_buffer_refused &&
                   lv_draw_buf_width_to_stride(p.width, LV_COLOR_FORMAT_RGB565) == rgb_scanout::stride_bytes(p.width, 2);
    if (p.panel == PanelKind::rgb_parallel && !direct_mode_)
        ESP_LOGW("sc_display", "LVGL stride differs from the framebuffer stride: single-buffer strips");
#endif
    for (; !direct_mode_;) {
        buffer_bytes_ = size_t(p.width) * rows * 2;
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
        const auto allocate_strip = [](size_t bytes) -> DmaBuffer {
            if (heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) < bytes) return {};
            return DmaBuffer(static_cast<uint8_t*>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
        };
        first_ = allocate_strip(buffer_bytes_);
        second_ = first_ ? allocate_strip(buffer_bytes_) : DmaBuffer{};
#else
        first_ = allocate_dma_if_free(buffer_bytes_);
        second_ = first_ ? allocate_dma_if_free(buffer_bytes_) : DmaBuffer{};
#endif
        if (second_)
            break;
        first_.reset();
        if (rows == min_strip_rows)
            return Status::failure("resource_limit", "Display partial buffers");
        // Quarter steps keep the strips as tall as the free block allows: halving threw away up to half of it.
        rows = std::max(min_strip_rows, rows - std::max(1u, rows / 4));
    }
    if (rows != lines)
        ESP_LOGW("sc_display", "Partial buffers reduced from %u to %u rows: insufficient memory", lines, rows);
    flush_done_ = xSemaphoreCreateBinary();
    if (!flush_done_)
        return Status::failure("resource_limit", "LCD completion semaphore");
    // Emulation: no panel IO exists. flush() draws nothing and completes at once; the debug tap holds the pixels.
    Status s;
    if (p.panel == PanelKind::rgb_parallel) {
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
        // Parallel RGB565 panel scanned out of one PSRAM framebuffer. The panel has no command interface, so there is
        // no IO handle: draw_bitmap copies each strip into the framebuffer and the flush completes at once (see flush()).
        esp_lcd_rgb_panel_config_t rgb{};
        rgb.clk_src = LCD_CLK_SRC_DEFAULT;
        rgb.data_width = 16;
        rgb.bits_per_pixel = 16;
        rgb.num_fbs = direct_mode_ ? 2 : 1;
        rgb.flags.fb_in_psram = true;
        // Internal bounce buffers give the panel time to tolerate PSRAM/cache contention during scanout.
        unsigned bounce_rows = choose_bounce_rows(p.width, p.height);
#if CONFIG_SC_CROW_BOUNCE_ROWS > 0
        if (rgb_scanout::bounce_rows_valid(p.height, CONFIG_SC_CROW_BOUNCE_ROWS))
            bounce_rows = CONFIG_SC_CROW_BOUNCE_ROWS;
#endif
        rgb.bounce_buffer_size_px = p.width * bounce_rows;
        ESP_LOGW("sc_display", "RGB bounce buffers: %u rows each; internal DMA free %u bytes, largest block %u; PSRAM free %u, largest %u",
                 bounce_rows, (unsigned)heap_caps_get_free_size(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL),
                 (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL),
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
        rgb.timings.pclk_hz = p.rgb_pclk_hz;
        rgb.timings.h_res = p.width;
        rgb.timings.v_res = p.height;
        rgb.timings.hsync_front_porch = p.rgb_hporch[0];
        rgb.timings.hsync_pulse_width = p.rgb_hporch[1];
        rgb.timings.hsync_back_porch = p.rgb_hporch[2];
        rgb.timings.vsync_front_porch = p.rgb_vporch[0];
        rgb.timings.vsync_pulse_width = p.rgb_vporch[1];
        rgb.timings.vsync_back_porch = p.rgb_vporch[2];
        rgb.timings.flags.pclk_active_neg = false;
        rgb.timings.flags.pclk_idle_high = true;
        rgb.hsync_gpio_num = p.rgb_hsync;
        rgb.vsync_gpio_num = p.rgb_vsync;
        rgb.de_gpio_num = p.rgb_de;
        rgb.pclk_gpio_num = p.rgb_pclk;
        rgb.disp_gpio_num = -1;
        for (size_t i = 0; i < p.rgb_data.size(); ++i)
            rgb.data_gpio_nums[i] = p.rgb_data[i];
        const rgb_scanout::Timing timing{unsigned(p.width), unsigned(p.height), unsigned(p.rgb_pclk_hz),
                                         unsigned(p.rgb_hporch[0]), unsigned(p.rgb_hporch[1]), unsigned(p.rgb_hporch[2]),
                                         unsigned(p.rgb_vporch[0]), unsigned(p.rgb_vporch[1]), unsigned(p.rgb_vporch[2])};
        scan_nominal_us_ = uint32_t(timing.frame_period_us());
        scan_counters_.nominal_us.store(scan_nominal_us_);
        ESP_LOGW("sc_display", "RGB scan-out: pclk %d Hz, %u x %u clocks, frame %u us, bounce buffer %u us, %s, blanking in common window: %s",
                 p.rgb_pclk_hz, timing.line_clocks(), timing.frame_lines(), unsigned(scan_nominal_us_),
                 unsigned(timing.bounce_period_us(bounce_rows)), direct_mode_ ? "two framebuffers" : "one framebuffer",
                 rgb_scanout::blanking_in_common_window(timing) ? "yes" : "no");
        RgbBringUp bring_up{&rgb, &panel_, this, &crow_vsync_cb, &crow_frame_cb, ""};
#if CONFIG_SC_CROW_LCD_ISR_CORE0
        const esp_err_t bring_up_error = run_on_core(0, &bring_up_rgb_panel, &bring_up);
#else
        const esp_err_t bring_up_error = bring_up_rgb_panel(&bring_up);
#endif
        s = idf_status(bring_up_error, bring_up.failed_step);
        if (!s.ok())
            return s;
        if (direct_mode_) {
            void *f0 = nullptr, *f1 = nullptr;
            s = idf_status(esp_lcd_rgb_panel_get_frame_buffer(panel_, 2, &f0, &f1), "RGB panel framebuffers");
            if (!s.ok())
                return s;
            fb_[0] = static_cast<uint8_t *>(f0);
            fb_[1] = static_cast<uint8_t *>(f1);
            buffer_bytes_ = rgb_scanout::stride_bytes(p.width, 2) * p.height;
            memset(fb_[0], 0, buffer_bytes_);
            memset(fb_[1], 0, buffer_bytes_);
        }
#endif
    } else if (p.panel == PanelKind::axs15231b) {
        // AXS15231B QSPI panel (Waveshare 3.49 bar): quad command framing as the vendor driver, SPI mode 3 at 40 MHz.
        esp_lcd_panel_io_spi_config_t config{};
        config.cs_gpio_num = p.lcd_cs;
        config.dc_gpio_num = -1;
        config.spi_mode = 3;
        config.pclk_hz = 40 * 1000 * 1000;
        config.trans_queue_depth = 2;
        config.on_color_trans_done = &Renderer::transferred;
        config.user_ctx = this;
        config.lcd_cmd_bits = 32;
        config.lcd_param_bits = 8;
        config.flags.quad_mode = 1;
        s = idf_status(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST), &config, &io_),
                       "AXS15231B panel IO");
        if (!s.ok())
            return s;
        esp_lcd_panel_dev_config_t dev{};
        dev.reset_gpio_num = p.lcd_reset.number;
        dev.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        dev.bits_per_pixel = 16;
        dev.flags.reset_active_high = p.lcd_reset.active_high;
        s = idf_status(esp_lcd_new_panel_axs15231b(io_, &dev, &panel_), "AXS15231B panel");
        if (!s.ok())
            return s;
        // The RST button (EN pin) reports the same reset reason as a cold power-up, so the reason cannot select a
        // gentler path: always give the panel supply and QSPI lines extra settle time, and pulse every reset line the
        // board has before the driver's own pulse and software reset. The reason is logged for the record.
        ESP_LOGI("sc_display", "panel bring-up after reset reason %d", int(esp_reset_reason()));
        vTaskDelay(pdMS_TO_TICKS(100));
        board_.pulse_alt_lcd_reset();
        s = idf_status(esp_lcd_panel_reset(panel_), "AXS15231B reset");
        if (!s.ok())
            return s;
        s = idf_status(esp_lcd_panel_init(panel_), "AXS15231B initialize");
        if (!s.ok())
            return s;
        s = idf_status(esp_lcd_panel_disp_on_off(panel_, true), "AXS15231B display on");
        if (!s.ok())
            return s;
        // GRAM holds random data after a reset (RST button): paint it black while the backlight is still off, so the
        // first lit frame is never the green-bar garbage. Each strip waits for its own transfer-done signal.
        memset(first_.get(), 0, buffer_bytes_);
        const unsigned clear_rows = unsigned(buffer_bytes_ / (size_t(p.width) * 2));
        for (unsigned y = 0; clear_rows && y < unsigned(p.height); y += clear_rows) {
            const unsigned end = std::min<unsigned>(y + clear_rows, unsigned(p.height));
            s = idf_status(esp_lcd_panel_draw_bitmap(panel_, 0, int(y), p.width, int(end), first_.get()), "AXS15231B clear");
            if (!s.ok())
                return s;
            if (xSemaphoreTake(flush_done_, pdMS_TO_TICKS(500)) != pdTRUE)
                return Status::failure("display_timeout", "AXS15231B clear transfer");
        }
        flushes_done_.store(0); // the clear strips are not LVGL flushes
    } else if (p.panel == PanelKind::rm690b0) {
#if CONFIG_SC_BOARD_WS_241_AMOLED
        // RM690B0 AMOLED (Waveshare 2.41): SH8601-style QSPI framing, SPI mode 0, no reset line handled here (Board pulsed it).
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
        vTaskDelay(pdMS_TO_TICKS(100));
        board_.pulse_alt_lcd_reset(); // revision 2 wiring (EXIO0); a no-op when the expander is silent
        s = idf_status(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST), &config, &io_), "LCD panel IO");
        if (!s.ok())
            return s;
        s = new_panel_rm690b0(io_, &panel_);
        if (!s.ok())
            return s;
        s = idf_status(esp_lcd_panel_init(panel_), "RM690B0 initialize");
        if (!s.ok())
            return s;
        // GRAM is random after a reset: paint it black while brightness is still 0, then raise brightness.
        memset(first_.get(), 0, buffer_bytes_);
        const unsigned clear_rows = unsigned(buffer_bytes_ / (size_t(p.width) * 2)) & ~1u;
        for (unsigned y = 0; clear_rows && y < unsigned(p.height); y += clear_rows) {
            const unsigned end = std::min<unsigned>(y + clear_rows, unsigned(p.height));
            s = idf_status(esp_lcd_panel_draw_bitmap(panel_, 0, int(y), p.width, int(end), first_.get()), "RM690B0 clear");
            if (!s.ok())
                return s;
            if (xSemaphoreTake(flush_done_, pdMS_TO_TICKS(500)) != pdTRUE)
                return Status::failure("display_timeout", "RM690B0 clear transfer");
        }
        flushes_done_.store(0); // the clear strips are not LVGL flushes
        s = sh8601_set_brightness(io_, 0xFF);
        if (!s.ok())
            return s;
#endif
    } else if (!p.emulated) {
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
    if (direct_mode_) // The first frame is drawn into the hidden buffer (index 1); buffer 0 is on screen, black.
        lv_display_set_buffers(display_, fb_[1], fb_[0], buffer_bytes_, LV_DISPLAY_RENDER_MODE_DIRECT);
    else
        lv_display_set_buffers(display_, first_.get(), second_.get(), buffer_bytes_, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display_, &Renderer::flush);
#if CONFIG_SC_BOARD_WS_349_BAR
    // The AXS15231B advances rows sequentially. Every refresh must start at
    // row zero and finish the last row, including editor and focus updates.
    lv_display_add_event_cb(display_, [](lv_event_t *event) {
        auto *self = static_cast<Renderer *>(lv_event_get_user_data(event));
        auto *area = static_cast<lv_area_t *>(lv_event_get_param(event));
        const auto &panel = self->board_.profile();
        *area = {0, 0, int32_t(panel.width) - 1, int32_t(panel.height) - 1};
    }, LV_EVENT_INVALIDATE_AREA, this);
#endif
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50 && CONFIG_SC_CROW_DOUBLE_BUFFER && CONFIG_SC_CROW_ALIGN_DIRTY_AREAS
    // Whole-cache-line repaint areas: the scan-out interrupt reads the same PSRAM while LVGL and its buffer sync write.
    if (direct_mode_)
        lv_display_add_event_cb(display_, [](lv_event_t *event) {
            auto *self = static_cast<Renderer *>(lv_event_get_user_data(event));
            auto *area = static_cast<lv_area_t *>(lv_event_get_param(event));
            const auto grown = rgb_scanout::align_to_cache_lines({area->x1, area->y1, area->x2, area->y2}, self->board_.profile().width, 2);
            area->x1 = grown.x1;
            area->x2 = grown.x2;
        }, LV_EVENT_INVALIDATE_AREA, this);
#endif
#if CONFIG_SC_BOARD_WS_C6_AMOLED_216 || CONFIG_SC_BOARD_WS_241_AMOLED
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
            if (self->direct_mode_ && now_ms() - started >= 250 && self->flip_.target.exchange(0) != 0) {
                // Cancel only if the interrupt has not already claimed this flip.
                // Otherwise its completion must arrive before another frame starts.
                debug_fail_frame(); // An unconfirmed flip must not become a screenshot.
                self->debug_direct_capture_pending_ = false;
                self->flushes_done_.fetch_add(1);
                ESP_LOGE("sc_display", "Framebuffer flip not confirmed within 250 ms");
                continue;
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
    auto *self = static_cast<Renderer *>(lv_event_get_user_data(event));
    self->refresh_requested_ = true;
#if CONFIG_SC_BOARD_WS_349_BAR
    self->unchanged_rows_ = 0;
#endif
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
    if (!self->direct_mode_)
        debug_flush(area->x1,area->y1,area->x2,area->y2,pixels,lv_display_flush_is_last(d),self->frame_->revision);
    if (!self->panel_) { // Emulated board: the strip is "transferred" as soon as the debug tap has copied it.
        xSemaphoreTake(self->flush_done_, 0);
        self->flush_pending_.store(true);
        self->flushes_done_.fetch_add(1);
        xSemaphoreGive(self->flush_done_);
        if (auto task = self->wake_task_.load())
            xTaskNotifyGive(task);
        return;
    }
    const bool rgb_panel = self->board_.profile().panel == PanelKind::rgb_parallel;
    if (self->direct_mode_) {
        // The areas were drawn into the hidden framebuffer. Only the last one asks the panel to show it; that request
        // completes when the scan-out adopts it (scan_frame_isr), the others complete at once.
        xSemaphoreTake(self->flush_done_, 0);
        self->flush_pending_.store(true);
        if (!lv_display_flush_is_last(d)) {
            self->flushes_done_.fetch_add(1);
            xSemaphoreGive(self->flush_done_);
            if (auto task = self->wake_task_.load())
                xTaskNotifyGive(task);
            return;
        }
        const auto &p = self->board_.profile();
        // In direct mode pixels points to the complete framebuffer even when
        // LVGL reports a small dirty area. Capture it once, on the final flush;
        // completion is reported only when scan-out has adopted the buffer.
        debug_flush(0, 0, p.width - 1, p.height - 1, pixels, true, self->frame_->revision);
        self->debug_direct_capture_pending_ = true;
        auto s = idf_status(esp_lcd_panel_draw_bitmap(self->panel_, 0, 0, p.width, p.height, pixels), "LCD flip");
        if (!s.ok()) {
            debug_fail_frame();
            self->debug_direct_capture_pending_ = false;
            self->diagnostics_.record("display_flush", s);
            self->flush_pending_.store(false);
            lv_display_flush_ready(d);
            return;
        }
        self->scan_flip_pixels_ = pixels;
        self->scan_flip_requested_ms_ = now_ms();
        self->flip_.requested();
        return;
    }
    if (!rgb_panel) // The RGB panel takes host-endian pixels; the SPI panels take wire order.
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
        return;
    }
    if (!rgb_panel)
        self->pending_spi_bytes_ = static_cast<uint32_t>(count * 2);
    if (rgb_panel) { // draw_bitmap has copied the strip into the framebuffer: complete as the emulated path does.
        self->flushes_done_.fetch_add(1);
        xSemaphoreGive(self->flush_done_);
        if (auto task = self->wake_task_.load())
            xTaskNotifyGive(task);
    }
}
void Renderer::diag_dump_framebuffer() {
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
    void *fb = nullptr;
    if (!panel_ || esp_lcd_rgb_panel_get_frame_buffer(panel_, 1, &fb) != ESP_OK || !fb)
        return;
    const auto &p = board_.profile();
    const uint16_t *px = static_cast<const uint16_t *>(fb);
    const size_t total = size_t(p.width) * p.height;
    size_t runs = 0;
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < total;) { // pass 1: count runs and hash the encoded stream
        size_t j = i + 1;
        while (j < total && px[j] == px[i] && j - i < 65535) ++j;
        const uint16_t run = uint16_t(j - i), v = px[i];
        for (uint8_t b : {uint8_t(run), uint8_t(run >> 8), uint8_t(v), uint8_t(v >> 8)})
            hash = (hash ^ b) * 16777619u;
        ++runs;
        i = j;
    }
    printf("\nFBDUMP1 %u %u %u %u\n", unsigned(p.width), unsigned(p.height), unsigned(runs), unsigned(hash));
    fflush(stdout);
    for (size_t i = 0; i < total;) {
        size_t j = i + 1;
        while (j < total && px[j] == px[i] && j - i < 65535) ++j;
        const uint16_t run = uint16_t(j - i), v = px[i];
        for (uint8_t b : {uint8_t(run), uint8_t(run >> 8), uint8_t(v), uint8_t(v >> 8)})
            esp_rom_output_tx_one_char(b);
        i = j;
    }
    esp_rom_output_tx_wait_idle(0);
    printf("\nFBDUMPEND\n");
#endif
}
void Renderer::scan_self_check() {
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50 && CONFIG_SC_CROW_DOUBLE_BUFFER
    if (scan_self_checked_ || !direct_mode_ || !scan_flip_pixels_)
        return;
    scan_self_checked_ = true;
    const auto &p = board_.profile();
    const auto stride = rgb_scanout::stride_bytes(p.width, 2);
    const auto *shown = static_cast<const uint16_t *>(scan_flip_pixels_);
    const auto sample = rgb_scanout::sample_buffer(shown, p.width, p.height, stride);
    const auto *hidden = reinterpret_cast<const uint16_t *>(shown == reinterpret_cast<const uint16_t *>(fb_[0]) ? fb_[1] : fb_[0]);
    const auto other = rgb_scanout::sample_buffer(hidden, p.width, p.height, stride);
    ESP_LOGW("sc_display", "Scan self-check: shown fb %p (first px 0x%04x, %u distinct of %u), other fb %p (first px 0x%04x, %u distinct)",
             shown, sample.first, sample.distinct, sample.samples, hidden, other.first, other.distinct);
    if (!sample.blank())
        return;
    ESP_LOGE("sc_display", "SELF-CHECK FAILED: the framebuffer handed to the panel is blank after the first render. Restarting in single-buffer mode");
    crow_single_buffer_magic = crow_single_buffer_token;
    esp_restart();
#endif
}
void Renderer::complete_flush() {
    if (!display_)
        return;
    if (flush_pending_.load() && flushes_done_.exchange(0)) {
        completed_spi_bytes_ += pending_spi_bytes_;
        pending_spi_bytes_ = 0;
        const bool capture_submitted = !direct_mode_ || debug_direct_capture_pending_;
        debug_direct_capture_pending_ = false;
        if (direct_mode_ && scan_flip_requested_ms_) {
            ++scan_flips_;
            scan_flip_wait_max_ms_ = std::max<uint32_t>(scan_flip_wait_max_ms_, uint32_t(now_ms() - scan_flip_requested_ms_));
            scan_flip_requested_ms_ = 0;
            scan_self_check();
        }
        flush_pending_.store(false);
        if (capture_submitted)
            debug_complete();
        lv_display_flush_ready(display_);
    }
}
void Renderer::refresh_now() {
    if (!display_ || !refresh_requested_)
        return;
    refresh_requested_ = false;
    DebugSpan debug_draw("lvgl");
#if CONFIG_SC_BOARD_WS_349_BAR
    // The scheduler owns both capture and rendering. Borrow only a completed
    // image for this refresh. Strips are read before their own capture writes.
    const auto &p = board_.profile();
    if (unchanged_rows_ && plan_current()) {
        previous_pixels_.header.magic = LV_IMAGE_HEADER_MAGIC;
        previous_pixels_.header.cf = LV_COLOR_FORMAT_RGB565;
        previous_pixels_.header.w = p.width;
        previous_pixels_.header.h = p.height;
        previous_pixels_.header.stride = p.width * 2;
        previous_pixels_.data_size = size_t(p.width) * p.height * 2;
        previous_pixels_.data = reinterpret_cast<const uint8_t *>(debug_completed_pixels(p.width,p.height));
    }
#endif
    lv_refr_now(display_);
#if CONFIG_SC_BOARD_WS_349_BAR
    previous_pixels_.data = nullptr;
    unchanged_rows_ = 0;
#endif
}
void Renderer::tick() {
    if (!display_)
        return;
    complete_flush();
    refresh_now();
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50 && CONFIG_SC_CROW_SCAN_STATS
    if (panel_ && tick_clock() - scan_stats_logged_ms_ >= 30000) {
        scan_stats_logged_ms_ = tick_clock();
        ESP_LOGW("sc_scan", "%s", scan_stats_line().c_str());
    }
#endif
    DebugSpan debug_timers("lvgl_timers");
    lv_timer_handler();
}
Status Renderer::shutdown() {
    // IO deletion waits for pending panel transfers before DMA buffers are freed.
    if (io_ && flush_pending_.load()) {
        while (!flushes_done_.exchange(0))
            xSemaphoreTake(flush_done_, pdMS_TO_TICKS(100));
        completed_spi_bytes_ += pending_spi_bytes_;
        pending_spi_bytes_ = 0;
        flush_pending_.store(false);
        if (display_)
            lv_display_flush_ready(display_);
    }
    cancel_dialog();
    cancel_editor();
    recovery_choices_.clear();
    recovery_back_ = {};
    recovery_list_.reset();
    frame_assets_.clear();
    static const RenderFrame empty;
    frame_ = std::shared_ptr<const RenderFrame>(std::shared_ptr<const RenderFrame>{}, &empty);
    plan_.clear();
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
