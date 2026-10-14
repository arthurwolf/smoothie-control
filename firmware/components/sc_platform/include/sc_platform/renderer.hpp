#pragma once
#include "storage.hpp"
#include <lvgl.h>
// Pinned LVGL9.2 exposes the owned decoder descriptor in this private header.
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <src/draw/lv_image_decoder_private.h>
namespace smoothie_control::platform {
class AssetCache {
  public:
    struct Entry {
        AssetReference reference;
        std::string digest;
        Bytes encoded;
        lv_image_decoder_dsc_t decoded{};
        lv_image_dsc_t source{}, image{};
        size_t cost = 0;
        uint64_t used = 0;
        bool opened = false;
        ~Entry() {
            lv_image_cache_drop(&source);
            lv_image_cache_drop(&image);
            if (opened)
                lv_image_decoder_close(&decoded);
        }
    };

  private:
    RevisionStore &store_;
    size_t limit_, bytes_ = 0;
    uint64_t sequence_ = 0;
    std::map<std::string, std::shared_ptr<Entry>> entries_;

  public:
    AssetCache(RevisionStore &store, size_t limit) : store_(store), limit_(limit) {}
    Status ingest(const AssetReference &, const std::string &digest, Bytes, std::shared_ptr<Entry> &);
    std::shared_ptr<Entry> find(const AssetReference &);
    void trim();
    void clear() {
        entries_.clear();
        bytes_ = 0;
    }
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
    std::atomic<unsigned> flushes_done_{0};
    std::atomic<bool> flush_pending_{false};
    std::string package_revision_;
    std::map<std::string, ThemeTokens> font_themes_;
    RenderFrame frame_;
    std::vector<std::shared_ptr<AssetCache::Entry>> frame_assets_;
    std::optional<DialogDefinition> dialog_;
    std::function<void(std::string, JsonValue)> dialog_result_;
    size_t dialog_selection_ = 0;
    std::string dialog_text_;
    double dialog_last_y_ = 0;
    bool dialog_dragging_ = false, dialog_joystick_pressed_ = false;
    struct Editor {
        std::string node_id, draft;
        bool numeric = false;
        size_t max_length = 256;
        std::optional<U32> screen, plugin;
    };
    std::optional<Editor> editor_;
    std::optional<std::string> pressed_node_;
    double pointer_x_ = 0, pointer_y_ = 0, pointer_start_x_ = 0, pointer_start_y_ = 0;
    bool dragging_ = false;
    int keyboard_joystick_direction_ = 0;
    std::optional<size_t> pressed_key_, pressed_choice_;
    bool composing_ = false;
    std::string composition_text_;
    bool keyboard_visible_ = false;
    unsigned keyboard_page_ = 0;
    size_t keyboard_selection_ = 0;
    std::vector<std::string> keyboard_keys() const;
    void paint_keyboard(lv_layer_t *);
    bool keyboard_input(const InputEvent &, std::string &, size_t, bool, std::function<void()>);
    std::function<void(InputEvent)> editor_result_;
    std::vector<std::pair<std::string, std::function<void()>>> recovery_choices_;
    bool recovery_visible_ = false;
    size_t recovery_selection_ = 0;
    void invalidate() {
        if (surface_)
            lv_obj_invalidate(surface_);
    }
    static bool transferred(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *);
    static void flush(lv_display_t *, const lv_area_t *, uint8_t *);
    static void draw(lv_event_t *);
    void paint(lv_layer_t *);
    void paint_node(lv_layer_t *, const RenderNode &);
    const lv_font_t *font(const std::string &, const std::string &) const;
    int32_t line_spacing(const std::string &, const std::string &) const;

  public:
    Renderer(Board &b, AssetCache &a, Diagnostics &d) : board_(b), assets_(a), diagnostics_(d) {}
    ~Renderer() {
        retain_until_detached([this] { return shutdown(); });
    }
    Status initialize(unsigned partial_lines);
    Status present(RenderFrame frame);
    void package_revision(std::string revision) {
        package_revision_ = std::move(revision);
    }
    void theme_tokens(const ThemeTokens &tokens) {
        if (font_themes_.size() >= 32 && !font_themes_.count(tokens.id))
            font_themes_.clear();
        font_themes_[tokens.id] = tokens;
    }
    void tick();
    Status show_dialog(DialogDefinition, std::function<void(std::string, JsonValue)>);
    bool dialog_input(const InputEvent &);
    // Converts native editor gestures into canonical draft/commit input; the core
    // still owns validation, focus, list selection, scrolling and activation.
    bool input_owner(std::optional<U32> screen, std::optional<U32> plugin) const {
        return recovery_visible_ || (frame_.screen_instance_id == screen && frame_.plugin_session_id == plugin);
    }
    std::pair<std::optional<U32>, std::optional<U32>> visible_owner() const {
        return {frame_.screen_instance_id, frame_.plugin_session_id};
    }
    bool content_input(const InputEvent &, std::function<void(InputEvent)>);
    void cancel_editor();
    bool recovery_input(const InputEvent &);
    void cancel_dialog();
    void recovery(const std::string &text, std::vector<std::pair<std::string, std::function<void()>>> choices = {});
    Result<TextMetrics> measure_text(const TextMeasureRequest &) override;
    Result<AssetMetrics> measure_asset(const AssetReference &) override;
    bool busy() const {
        return flush_pending_.load();
    }
    Status shutdown();
};
} // namespace smoothie_control::platform
