#pragma once
#include "storage.hpp"
#include "geometry.hpp"
#include "palette.hpp"
#include "text_layout.hpp"
#include "entry_model.hpp"
#include "screen_edit_dialog_geometry.hpp"
#include "dirty_bands.hpp"
#include "draw_extent.hpp"
#include "text_run_cache.hpp"
#include "sdkconfig.h"
#include "rgb_scanout.hpp"
#include <algorithm>
#include <lvgl.h>
// Pinned LVGL9.2 exposes the owned decoder descriptor in this private header.
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <src/draw/lv_image_decoder_private.h>
#ifndef CONFIG_SC_DISPLAY_TEXT_CACHE_ENTRIES
#define CONFIG_SC_DISPLAY_TEXT_CACHE_ENTRIES 128
#endif
namespace smoothie_control::platform {
class AssetCache {
  public:
    struct Entry {
        std::string digest;
        Bytes encoded;
        lv_image_decoder_dsc_t decoded{};
        // RGB565 / RGB565A8 copy of the decoded pixels (compact()): the format the panel blends, at 2 or 3 bytes a pixel.
        lv_draw_buf_t *packed = nullptr;
        lv_image_dsc_t source{}, image{};
        size_t cost = 0;
        uint64_t used = 0;
        bool opened = false;
        bool compact();
        void use_decoded_image();
        ~Entry() {
            lv_image_cache_drop(&source);
            lv_image_cache_drop(&image);
            if (opened)
                lv_image_decoder_close(&decoded);
            if (packed)
                lv_draw_buf_destroy(packed);
        }
    };

  private:
    Volume &store_;
    size_t limit_, bytes_ = 0;
    uint64_t sequence_ = 0;
    // Own each name only once, in the map. A repaint can look up an
    // image using the frame's strings without allocating a composite key.
    using Name = std::pair<std::string, std::string>;
    using Lookup = std::pair<std::string_view, std::string_view>;
    struct Less {
        using is_transparent = void;
        bool operator()(Lookup a, Lookup b) const { return a < b; }
    };
    std::map<Name, std::shared_ptr<Entry>, Less> entries_;
    bool evict_oldest();

  public:
    AssetCache(Volume &store, size_t limit) : store_(store), limit_(limit) {}
    Status ingest(const AssetReference &, const std::string &digest, Bytes, std::shared_ptr<Entry> &);
    std::shared_ptr<Entry> find(std::string_view interface_id, std::string_view path);
    std::shared_ptr<Entry> find(const AssetReference& ref) { return find(ref.interface_id, ref.path); }
    void trim();
    bool empty() const { return entries_.empty(); }
    // Transfer decoded images without replacing the cache bound to the renderer.
    void swap_contents(AssetCache& other) {
        entries_.swap(other.entries_);
        std::swap(bytes_, other.bytes_);
        std::swap(sequence_, other.sequence_);
        std::swap(limit_, other.limit_);
    }
    void clear() {
        entries_.clear();
        bytes_ = 0;
    }
};
// Where the text of one node goes. Decided once per presented frame; the painter only draws it.
struct TextPlan {
    enum class Align : uint8_t { start, center, end };
    enum class Mode : uint8_t { none, legacy, runs };
    Mode mode = Mode::none;
    Align align = Align::start;
    int32_t tracking = 0;  // letter spacing in px
    bool authored = false; // legacy: the node named its alignment (LVGL LEFT instead of AUTO)
    // Legacy: the label area, already centred vertically. Runs: the box the lines are placed in.
    lv_area_t box{};
    int32_t first_y = 0;                      // runs: top of the first line
    std::shared_ptr<const TextLayout> layout; // runs: the lines to draw
};
// What one node paints that does not change between the repaint strips of one frame. Renderer::plan_frame decides it
// once per presented frame, so a strip repaint culls nodes and draws them without measuring anything.
// What one canvas primitive paints that does not change between strips: where it can reach, and for a text line the
// face, measured width and top-left it is drawn at.
struct DrawPlan {
    std::optional<palette::Rgba> color;
    dirty_bands::Box extent;
    const lv_font_t *face = nullptr;
    int32_t text_x = 0, text_y = 0, text_width = 0;
};
// The colours and opacity of one node, resolved against the theme once per presented frame.
struct NodeColors {
    palette::Rgba foreground, edge, part, accent;
    std::optional<palette::Rgba> background, border;
    lv_opa_t opacity = LV_OPA_COVER;
};
struct NodePlan {
    dirty_bands::Box extent, ink; // surface pixels: all the node can draw / where its text can draw
    NodeColors colors;
    std::vector<DrawPlan> draws;  // one per canvas primitive of an svg or canvas node
    std::string text;             // value_text of the node
    const lv_font_t *face = nullptr;
    int32_t spacing = 0;
    std::weak_ptr<AssetCache::Entry> asset; // button icon, image or icon node; frame_assets_ keeps it alive
    lv_area_t icon{};                       // button icon: source-sized area at its final top-left
    lv_area_t rotated_label{};
    int32_t icon_side = 0;                  // button icon: drawn edge in pixels
    TextPlan caption;                       // text, value and button text; the toggle caption
    std::optional<size_t> key_hint;
    bool paint_with_owner = false;
};
class Renderer final : public MeasurementPort {
    Board &board_;
    AssetCache &assets_;
    Diagnostics &diagnostics_;
    esp_lcd_panel_io_handle_t io_ = nullptr;
    esp_lcd_panel_handle_t panel_ = nullptr;
    lv_display_t *display_ = nullptr;
    lv_obj_t *surface_ = nullptr;
    bool lvgl_owned_ = false;
    DmaBuffer first_, second_;
    size_t buffer_bytes_ = 0;
    // Scheduler-owned, one in-flight LVGL strip. Never count the startup clear.
    uint32_t pending_spi_bytes_ = 0;
    uint32_t completed_spi_bytes_ = 0;
    std::atomic<unsigned> flushes_done_{0};
    std::atomic<bool> flush_pending_{false};
    // RGB panel scan-out (CrowPanel): interrupt-side counters and the pending buffer flip. In direct mode LVGL draws
    // straight into one of two panel framebuffers (fb_[]) and a flush of the last area asks for it to be shown.
    rgb_scanout::Counters scan_counters_;
    rgb_scanout::FlipTracker flip_;
    bool direct_mode_ = false;
    bool debug_direct_capture_pending_ = false;
    uint8_t *fb_[2]{nullptr, nullptr};
    uint32_t scan_nominal_us_ = 0, scan_flips_ = 0, scan_flip_wait_max_ms_ = 0, scan_stats_logged_ms_ = 0;
    uint64_t scan_flip_requested_ms_ = 0;
    const void *scan_flip_pixels_ = nullptr; // framebuffer last handed to the panel for display
    bool scan_self_checked_ = false;
    // Given by the transfer-done ISR so the flush wait sleeps until the DMA finishes instead of polling.
    SemaphoreHandle_t flush_done_ = nullptr;
    std::atomic<TaskHandle_t> wake_task_{nullptr};
    // Set by LVGL or renderer-owned invalidation; tick() renders after the scheduler has staged its latest frame.
    bool refresh_requested_ = false;
#if CONFIG_SC_BOARD_WS_349_BAR
    int unchanged_rows_ = 0;
    lv_image_dsc_t previous_pixels_{};
#endif
    std::string interface_id_;
    using TextStyles = std::map<std::string, TextToken>;
    std::map<std::string, TextStyles> font_themes_;
    static bool same_text_styles(const TextStyles &a, const TextStyles &b) {
        return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto &x, const auto &y) {
            return x.first == y.first && x.second.size == y.second.size && x.second.weight == y.second.weight &&
                   x.second.line_height == y.second.line_height &&
                   x.second.letter_spacing == y.second.letter_spacing && x.second.uppercase == y.second.uppercase;
        });
    }
    std::shared_ptr<const RenderFrame> frame_ = std::make_shared<const RenderFrame>();
    std::shared_ptr<const RenderFrame> screen_edit_preview_;
    std::vector<std::shared_ptr<AssetCache::Entry>> frame_assets_;
    // One entry per frame_ node. Valid for the theme fonts and font files it was made with (plan_current).
    std::vector<NodePlan> plan_;
    uint32_t theme_epoch_ = 0, plan_epoch_ = 0;
    bool plan_fonts_ = false;
    std::vector<NodePlan> preview_plan_;
    uint32_t preview_epoch_ = 0;
    bool preview_fonts_ = false;
    std::optional<ScreenEditDialogGeometry> dialog_layout_;
    std::weak_ptr<const RenderFrame> dialog_frame_;
    uint32_t dialog_epoch_ = 0;
    bool dialog_fonts_ = false;
    std::vector<uint16_t> round_insets_;
    std::weak_ptr<const ThemeTokens> gradient_theme_;
    std::vector<palette::Rgba> gradient_stops_;
    bool gradient_vertical_ = false, gradient_reversed_ = false;
    TextLayoutCache text_layouts_{size_t(CONFIG_SC_DISPLAY_TEXT_CACHE_ENTRIES)};
    std::optional<DialogDefinition> dialog_;
    std::function<void(std::string, JsonValue)> dialog_result_;
    size_t dialog_selection_ = 0;
    std::string dialog_text_;
    ScreenEditDialogGeometry dialog_geometry();
    const char* dialog_description_role() const;
    double dialog_last_y_ = 0;
    double dialog_description_offset_ = 0;
    enum class DialogFocus { choice, input, description };
    DialogFocus dialog_focus_ = DialogFocus::choice;
    bool dialog_description_reading_ = false;
    std::optional<I32> dialog_description_pointer_;
    bool dialog_dragging_ = false, dialog_joystick_pressed_ = false;
    struct Editor {
        std::string node_id, draft;
        bool numeric = false;
        size_t max_length = 256;
        std::optional<U32> screen, plugin;
    };
    std::optional<Editor> editor_;
    std::optional<std::string> pressed_node_, pressed_row_key_;
    // Both touch and paint use the engine's full list bounds, even after clipping.
    static double list_row_height(const RenderNode &node, double fallback) {
        const bool table = node.id == "controller_files" || node.id == "file_select" ||
                           node.id == "file_play" || node.id == "local_programs_entries" || node.id == "mounted_programs_entries";
        return table && node.bounds.height > 0 && !node.list_items.empty()
            ? node.bounds.height / node.list_items.size() : fallback;
    }
    double pointer_x_ = 0, pointer_y_ = 0, pointer_start_x_ = 0, pointer_start_y_ = 0;
    bool dragging_ = false;
    int keyboard_joystick_direction_ = 0;
    std::optional<size_t> pressed_key_, pressed_choice_;
    bool composing_ = false;
    std::string composition_text_;
    void begin_dialog_entry(bool opened_by_pointer);
    void finish_dialog_entry();
    /// Paints the whole adaptive text-entry screen when an editor is open.
    bool paint_editor(lv_layer_t *);
    std::function<void(InputEvent)> editor_result_;
    // Text entry screen (entry_model.hpp): present while an editor is open. The model owns the draft; the
    // renderer only paints its layout and maps input events onto model steps.
    std::optional<entry::Model> entry_;
    std::function<void(bool, std::string)> host_entry_result_;
    ControlScheme entry_scheme_ = ControlScheme::none;
    bool entry_touch_ = false;
    lv_timer_t *reveal_timer_ = nullptr;
    static int64_t entry_clock_ms();
    entry::View entry_view();
    void paint_entry(lv_layer_t *);
    bool entry_input(const InputEvent &, const std::function<void()> &, const std::function<void()> &cancel = {});
    void arm_reveal_timer();
    void drop_reveal_timer();
    static void reveal_expired(lv_timer_t *);
    std::vector<std::pair<std::string, std::function<void()>>> recovery_choices_;
    std::function<void()> recovery_back_;
    bool recovery_visible_ = false;
    size_t recovery_selection_ = 0;
    double recovery_scroll_offset_ = 0, recovery_scroll_limit_ = 0, recovery_drag_y_ = 0;
    std::optional<I32> recovery_drag_pointer_;
    bool recovery_reading_ = false;
    struct RecoveryList {
        std::vector<std::string> labels;
        std::function<void(std::size_t, double)> open;
        std::function<void()> back;
        std::size_t selected = 0;
        double scroll = 0, pointer_y = 0, down_y = 0;
        std::optional<I32> pointer;
        std::optional<std::size_t> pressed;
        bool dragging = false;
    };
    std::optional<RecoveryList> recovery_list_;
    bool recovery_list_input(const InputEvent &);
    void paint_recovery_list(lv_layer_t *);
    void scroll_recovery(double delta);
    void invalidate() {
#if CONFIG_SC_BOARD_WS_349_BAR
        unchanged_rows_ = 0;
#endif
        if (surface_) {
            lv_obj_invalidate(surface_);
            refresh_requested_ = true;
        }
    }
    static bool transferred(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *);
    static void refresh_request(lv_event_t *);
    static void flush(lv_display_t *, const lv_area_t *, uint8_t *);
    static void draw(lv_event_t *);
    /// Renders the pending invalidation now instead of waiting for LVGL's refresh timer.
    void refresh_now();
    /// present() without the render: recovery() still adds its choices to the shell before the first paint.
    Status stage_frame(RenderFrame frame) { return stage_frame(std::make_shared<const RenderFrame>(std::move(frame))); }
    Status stage_frame(std::shared_ptr<const RenderFrame> frame);
    void paint(lv_layer_t *);
    void plan_frame(const RenderFrame *previous = nullptr);
    bool plan_current() const;
    NodePlan plan_node(const RenderNode &, const std::string &theme_id);
    DrawPlan plan_draw(const RenderNode &, const DrawPrimitive &, const std::string &theme_id) const;
    void paint_shadows(lv_layer_t *, const RenderNode &, const NodePlan &, const lv_area_t &strip);
    void paint_node(lv_layer_t *, const RenderNode &, const NodePlan &);
    void paint_extended_draw(lv_layer_t *,const RenderNode &,const DrawPrimitive &,lv_color_t,lv_opa_t);
    void paint_canvas_text(lv_layer_t *, const DrawPrimitive &, const DrawPlan &, lv_color_t, lv_opa_t);
    // Colours resolve against the theme of the frame on screen (palette.hpp); nothing else supplies a colour.
    palette::Palette theme_palette() const {
        return palette::Palette(frame_->theme_tokens ? &*frame_->theme_tokens : nullptr);
    }
    palette::Chrome chrome() const { return palette::chrome(theme_palette()); }
    const lv_font_t *font(const std::string &, const std::string &, double size_px = 0) const;
    int32_t line_spacing(const std::string &, const std::string &, double size_px = 0) const;
    const TextToken *text_token(const std::string &role, const std::string &theme) const;
    void paint_backdrop(lv_layer_t *);

  public:
    Renderer(Board &b, AssetCache &a, Diagnostics &d) : board_(b), assets_(a), diagnostics_(d) {}
    ~Renderer() {
        retain_until_detached([this] { return shutdown(); });
    }
    Status initialize(unsigned partial_lines);
    /// Scheduler-owned capture request: invalidate now; paint only from the next normal tick.
    void request_repaint() { invalidate(); }
    /// Stages the frame and starts painting its dirty areas at once; the last strip may still be in flight on return.
    Status present(RenderFrame frame) { return stage_frame(std::move(frame)); }
    Status present(std::shared_ptr<const RenderFrame> frame);
    void interface_id(std::string revision) {
        interface_id_ = std::move(revision);
    }
    // Only the text styles are kept (faces and spacing are all this table serves), and the plans are invalidated only
    // when they change: every presented frame hands over its theme again, and copying the whole theme each time cost
    // more than the frame needed.
    void theme_tokens(const ThemeTokens &tokens) {
        if (font_themes_.size() >= 32 && !font_themes_.count(tokens.id))
            font_themes_.clear();
        auto known = font_themes_.find(tokens.id);
        if (known != font_themes_.end() && same_text_styles(known->second, tokens.text))
            return;
        font_themes_[tokens.id] = tokens.text;
        ++theme_epoch_;
    }
    void complete_flush();
    /// Task notified (vTaskNotifyGiveFromISR) from the transfer-done ISR, so a scheduler sleeping in ulTaskNotifyTake wakes at flush completion; null clears it.
    void wake_on_flush(TaskHandle_t task) {
        wake_task_.store(task);
    }
    void tick();
    Status show_dialog(DialogDefinition, std::function<void(std::string, JsonValue)>);
    Status show_screen_edit_review(DialogDefinition, std::optional<RenderFrame>,
                                  std::function<void(std::string, JsonValue)>);
    bool screen_edit_review_visible() const;
    bool screen_ai_dialog_visible() const;
    std::string_view screen_ai_dialog_id() const;
    bool dialog_entry_active() const { return dialog_ && entry_; }
    bool text_entry_active() const { return entry_.has_value(); }
    bool dialog_input(const InputEvent &);
    bool alarm_overlay_visible() const;
    // Converts native editor gestures into canonical draft/commit input; the core
    // still owns validation, focus, list selection, scrolling and activation.
    bool input_owner(std::optional<U32> screen, std::optional<U32> plugin) const {
        return recovery_visible_ || (frame_->screen_instance_id == screen && frame_->plugin_session_id == plugin);
    }
    std::pair<std::optional<U32>, std::optional<U32>> visible_owner() const {
        return {frame_->screen_instance_id, frame_->plugin_session_id};
    }
    bool content_input(const InputEvent &, std::function<void(InputEvent)>);
    // Controls attached to this board; the entry screen derives grid or scan mode from them (touch = a touch panel is present).
    void entry_controls(ControlScheme scheme, bool touch_present) {
        entry_scheme_ = scheme;
        entry_touch_ = touch_present;
    }
    void cancel_editor();
    Status show_text_entry(entry::Config, std::function<void(bool, std::string)>);
    void cancel_host_text_entry();
    bool recovery_input(const InputEvent &);
    void cancel_dialog();
    void recovery(const std::string &text, std::vector<std::pair<std::string, std::function<void()>>> choices = {},
                  std::function<void()> back = {});
    void recovery_list(std::vector<std::string> labels, std::function<void(std::size_t, double)> open,
                       std::function<void()> back, std::size_t selected, double scroll);
    Result<TextMetrics> measure_text(const TextMeasureRequest &) override;
    Result<AssetMetrics> measure_asset(const AssetReference &) override;
    // Scheduler-only acknowledgement after tick: all invalidated raster work and DMA flush have drained.
    bool frame_flushed() const {return !refresh_requested_ && !flush_pending_.load();}
    // RGB565 payload only. Take unsigned deltas across counter wrap.
    uint32_t completed_spi_bytes() const { return completed_spi_bytes_; }
    bool busy() const {
        return flush_pending_.load();
    }
    Status shutdown();
    /// Bring-up diagnostic (CrowPanel only): run-length encoded copy of the RGB framebuffer on UART0. No-op elsewhere.
    void diag_dump_framebuffer();
    /// One log line of the scan-out counters (vsyncs, frames, long frames, longest frame period, flips). Empty when the
    /// panel is not the RGB panel or SC_CROW_SCAN_STATS is off.
    std::string scan_stats_line() const;
    /// Panel interrupt entry points (internal RAM). True when a higher-priority task was woken.
    bool scan_vsync_isr();
    void scan_self_check();
    bool scan_frame_isr();
};
} // namespace smoothie_control::platform
