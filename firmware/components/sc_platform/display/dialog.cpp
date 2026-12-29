#include "alarm_overlay.hpp"
#include "sc_platform/renderer.hpp"
#include "sc_platform/recovery_geometry.hpp"
#include "sc_platform/screen_edit_dialog_geometry.hpp"
#include "sc_platform/sd_fonts.hpp"
#include <cmath>
#include <cstdlib>
namespace smoothie_control::platform {
Status Renderer::show_dialog(DialogDefinition d, std::function<void(std::string, JsonValue)> result) {
    if (!surface_)
        return Status::failure("display_unavailable", "Dialog cannot be presented without a display");
    if (dialog_)
        return Status::failure("dialog_busy", "A platform modal is already active");
    if (d.text.size() > 4096 || d.choices.empty() || d.choices.size() > 256)
        return Status::failure("resource_limit", "Platform dialog bounds");
    cancel_editor();
    dialog_layout_.reset();
    dialog_ = std::move(d);
    dialog_result_ = std::move(result);
    dialog_selection_ = 0;
    dialog_text_.clear();
    dialog_description_offset_ = 0;
    dialog_focus_ = DialogFocus::choice;
    dialog_description_reading_ = false;
    dialog_description_pointer_.reset();
    dialog_dragging_ = false;
    dialog_joystick_pressed_ = false;
    keyboard_joystick_direction_ = 0;
    if (dialog_->input)
        begin_dialog_entry(entry_touch_ && dialog_->input->kind == DialogInput::Kind::text);
    pressed_choice_.reset();
    pressed_key_.reset();
    invalidate();
    return {};
}
Status Renderer::show_screen_edit_review(DialogDefinition dialog, std::optional<RenderFrame> preview,
                                          std::function<void(std::string, JsonValue)> result) {
    auto status = show_dialog(std::move(dialog), std::move(result));
    if (status.ok()) screen_edit_preview_ = preview ? std::make_shared<const RenderFrame>(std::move(*preview)) : nullptr;
    return status;
}
bool Renderer::screen_edit_review_visible() const {
    return dialog_ && dialog_->id == "screen_ai_review";
}
bool Renderer::screen_ai_dialog_visible() const {
    return !screen_ai_dialog_id().empty();
}
std::string_view Renderer::screen_ai_dialog_id() const {
    if (!dialog_ || dialog_->id.compare(0, 10, "screen_ai_") != 0) return {};
    return dialog_->id;
}
const char* Renderer::dialog_description_role() const {
    const auto& viewport = frame_->viewport;
    constexpr double compact_round_dialog_width = 200;
    return viewport.shape == Viewport::Shape::round && viewport.width > 0 &&
        viewport.width < compact_round_dialog_width ? "caption" : "body";
}

ScreenEditDialogGeometry Renderer::dialog_geometry() {
    const bool fonts = sd_fonts::loaded();
    if (dialog_layout_ && dialog_frame_.lock() == frame_ && dialog_epoch_ == theme_epoch_ && dialog_fonts_ == fonts)
        return *dialog_layout_;
    dialog_layout_.reset();
    dialog_frame_ = frame_;
    dialog_epoch_ = theme_epoch_;
    dialog_fonts_ = fonts;
    const bool review = screen_edit_review_visible();
    const bool has_input = dialog_->input.has_value();
    auto geometry = platform_dialog_geometry(frame_->viewport, dialog_->choices.size(), review, has_input);
    if (review || dialog_->text.empty())
        return geometry;
    const auto theme = frame_->theme_tokens ? frame_->theme_tokens->id : std::string{};
    auto measure = [&](double width) {
        return measure_text({dialog_->text, dialog_description_role(), std::floor(width), theme, 0, {}, {}});
    };
    const auto measured = measure(geometry.description.width);
    if (!measured.ok) return geometry;
    if (measured.value.height <= geometry.description.height)
        return dialog_layout_.emplace(geometry);
    geometry = platform_dialog_geometry(frame_->viewport, dialog_->choices.size(), review, has_input,
                                       measured.value.height);
    if (measured.value.height > geometry.description.height && geometry.description.width > 12) {
        geometry.description.width -= 6;
        const auto with_gutter = measure(geometry.description.width);
        geometry.description_content_height = with_gutter.ok ? with_gutter.value.height : measured.value.height;
    }
    return dialog_layout_.emplace(geometry);
}
void Renderer::begin_dialog_entry(bool opened_by_pointer) {
    entry::Config config;
    config.charset = dialog_->input->kind == DialogInput::Kind::number ? entry::Charset::number : entry::Charset::text;
    config.max_length = dialog_->input->max_length.value_or(256);
    config.title = dialog_->text;
    config.wrap_title_on_portrait = true;
    config.initial = dialog_text_;
    dialog_focus_ = DialogFocus::choice;
    dialog_description_reading_ = false;
    config.mode = entry::derive_mode(entry_scheme_, entry_touch_, opened_by_pointer);
    entry_.emplace(std::move(config));
    keyboard_joystick_direction_ = 0;
    pressed_key_.reset();
    pressed_choice_.reset();
}
void Renderer::finish_dialog_entry() {
    dialog_text_ = entry_->draft();
    cancel_editor();
}
bool Renderer::dialog_input(const InputEvent &incoming) {
    if (alarm_overlay_visible()) return false;
    if (!dialog_)
        return false;
    if (dialog_->id == "screen_ai_saving") return true;
    const bool back = incoming.kind == InputEvent::Kind::back ||
                      (incoming.kind == InputEvent::Kind::key && incoming.pressed && incoming.key == "Escape");
    if (back) {
        if (dialog_description_reading_) {
            dialog_description_reading_ = false;
            invalidate();
        } else if (dialog_->cancelable)
            cancel_dialog();
        else if (entry_)
            finish_dialog_entry();
        return true;
    }
    if (entry_) {
        return entry_input(incoming, [this] { finish_dialog_entry(); }, [this] {
            if (dialog_->cancelable)
                cancel_dialog();
            else
                cancel_editor();
        });
    }
    InputEvent e = incoming;
    if (e.kind == InputEvent::Kind::key && e.pressed) {
        if ((e.key == "Enter" || e.key == " ") && !e.repeat)
            e.kind = InputEvent::Kind::activate;
        else if (e.key == "Tab" || e.key == "ArrowRight" || e.key == "ArrowDown" || e.key == "ArrowLeft" ||
                 e.key == "ArrowUp") {
            const bool reverse = e.key == "ArrowLeft" || e.key == "ArrowUp" ||
                                 std::find(e.modifiers.begin(), e.modifiers.end(), "shift") != e.modifiers.end();
            e.kind = reverse ? InputEvent::Kind::focus_previous : InputEvent::Kind::focus_next;
        }
    }
    if (e.kind == InputEvent::Kind::joystick) {
        const double axis = std::abs(e.y) >= std::abs(e.x) ? e.y : e.x;
        const int direction = std::abs(axis) > 0.5 ? (axis < 0 ? -1 : 1) : 0;
        const bool pressed = e.pressed && !dialog_joystick_pressed_;
        dialog_joystick_pressed_ = e.pressed;
        if (pressed)
            e.kind = InputEvent::Kind::activate;
        else if (direction && direction != keyboard_joystick_direction_)
            e.kind = direction < 0 ? InputEvent::Kind::focus_previous : InputEvent::Kind::focus_next;
        keyboard_joystick_direction_ = direction;
    }
    if (e.kind == InputEvent::Kind::focus_move) {
        const bool reverse = e.direction == InputEvent::Direction::up || e.direction == InputEvent::Direction::left;
        e.kind = reverse ? InputEvent::Kind::focus_previous : InputEvent::Kind::focus_next;
    }
    const auto geometry = dialog_geometry();
    const double scroll_limit = geometry.description_scroll_limit();
    auto scroll_description = [&](double delta) {
        dialog_description_offset_ = std::clamp(dialog_description_offset_ + delta, 0.0, scroll_limit);
        invalidate();
    };
    if (scroll_limit > 0) {
        if (e.kind == InputEvent::Kind::pointer_down && geometry.hit_description(e.x, e.y)) {
            pressed_choice_.reset();
            dialog_description_pointer_ = e.id;
            dialog_last_y_ = e.y;
            return true;
        }
        if (dialog_description_pointer_ == e.id) {
            if (e.kind == InputEvent::Kind::pointer_move) {
                scroll_description(dialog_last_y_ - e.y);
                dialog_last_y_ = e.y;
                return true;
            }
            if (e.kind == InputEvent::Kind::pointer_up || e.kind == InputEvent::Kind::pointer_cancel) {
                dialog_description_pointer_.reset();
                return true;
            }
        }
        if (e.kind == InputEvent::Kind::scroll && geometry.hit_description(e.x, e.y)) {
            scroll_description(e.dy);
            return true;
        }
    } else {
        if (dialog_focus_ == DialogFocus::description)
            dialog_focus_ = DialogFocus::choice;
        dialog_description_reading_ = false;
    }
    if (e.kind == InputEvent::Kind::scroll) {
        e.kind = InputEvent::Kind::adjust;
        e.delta = e.dy < 0 ? -1 : 1;
    }
    const bool previous = e.kind == InputEvent::Kind::focus_previous ||
                          (e.kind == InputEvent::Kind::adjust && e.delta < 0);
    const bool next = e.kind == InputEvent::Kind::focus_next ||
                      (e.kind == InputEvent::Kind::adjust && e.delta >= 0);
    if (dialog_description_reading_ && (previous || next)) {
        scroll_description((previous ? -1 : 1) * std::max(14.0, geometry.description.height / 2));
        return true;
    }
    if (dialog_focus_ == DialogFocus::description && e.kind == InputEvent::Kind::activate) {
        dialog_description_reading_ = !dialog_description_reading_;
        invalidate();
        return true;
    }
    if (dialog_focus_ == DialogFocus::input && e.kind == InputEvent::Kind::activate) {
        begin_dialog_entry(false);
        invalidate();
        return true;
    }
    if (previous || next) {
        const size_t choices = dialog_->choices.size();
        const size_t description_index = choices + (dialog_->input ? 1 : 0);
        const size_t stops = description_index + (scroll_limit > 0 ? 1 : 0);
        const size_t current = dialog_focus_ == DialogFocus::description ? description_index :
            dialog_focus_ == DialogFocus::input ? choices : dialog_selection_;
        const size_t target = (current + stops + (previous ? stops - 1 : 1)) % stops;
        if (target < choices) {
            dialog_focus_ = DialogFocus::choice;
            dialog_selection_ = target;
        } else {
            dialog_focus_ = target == description_index ? DialogFocus::description : DialogFocus::input;
        }
    }
    auto choice_at = [&]() -> std::optional<size_t> {
        const auto hit = geometry.hit_choice(e.x, e.y);
        if (!hit) return {};
        const size_t first = dialog_selection_ > 3 ? dialog_selection_ - 3 : 0, row = first + *hit;
        return row < dialog_->choices.size() ? std::optional<size_t>{row} : std::nullopt;
    };
    if (e.kind == InputEvent::Kind::pointer_down) {
        dialog_last_y_ = e.y;
        dialog_dragging_ = false;
        pressed_choice_ = choice_at();
        if (dialog_->input && geometry.hit_input(e.x, e.y)) {
            begin_dialog_entry(true);
        }
    }
    if (e.kind == InputEvent::Kind::pointer_move && (pressed_choice_ || dialog_dragging_) &&
        std::abs(e.y - dialog_last_y_) >= 12) {
        const int direction = e.y < dialog_last_y_ ? 1 : -1;
        dialog_selection_ =
            size_t(std::clamp<int>(int(dialog_selection_) + direction, 0, int(dialog_->choices.size()) - 1));
        dialog_last_y_ = e.y;
        dialog_dragging_ = true;
        pressed_choice_.reset();
        invalidate();
        return true;
    }
    if (e.kind == InputEvent::Kind::pointer_cancel) {
        pressed_choice_.reset();
        dialog_dragging_ = false;
    }
    if (e.kind == InputEvent::Kind::pointer_up && dialog_dragging_) {
        dialog_dragging_ = false;
        pressed_choice_.reset();
        return true;
    }
    bool activate = e.kind == InputEvent::Kind::activate;
    if (e.kind == InputEvent::Kind::pointer_up) {
        auto row = choice_at();
        activate = row && pressed_choice_ && *row == *pressed_choice_;
        if (activate) {
            dialog_focus_ = DialogFocus::choice;
            dialog_description_reading_ = false;
            dialog_selection_ = *row;
        }
        pressed_choice_.reset();
    }
    if (activate) {
        JsonValue::Object payload;
        payload["choice"] = dialog_->choices[dialog_selection_].id;
        if (dialog_->input) {
            if (dialog_->input->kind == DialogInput::Kind::number) {
                char *end = nullptr;
                double value = std::strtod(dialog_text_.c_str(), &end);
                if (dialog_text_.empty() || !end || *end || !std::isfinite(value) ||
                    value < dialog_->input->min.value_or(-1e300) || value > dialog_->input->max.value_or(1e300)) {
                    begin_dialog_entry(false);
                    invalidate();
                    return true;
                }
                payload["value"] = value;
            } else
                payload["value"] = dialog_text_;
        }
        auto callback = std::move(dialog_result_);
        auto id = dialog_->id;
        dialog_.reset();
        preview_plan_.clear();
        screen_edit_preview_.reset();
        if (callback)
            callback(id, JsonValue(std::move(payload)));
    }
    invalidate();
    return true;
}
void Renderer::cancel_dialog() {
    if (!dialog_)
        return;
    auto callback = std::move(dialog_result_);
    auto id = dialog_->id;
    dialog_.reset();
    preview_plan_.clear();
    screen_edit_preview_.reset();
    dialog_text_.clear();
    cancel_editor();
    pressed_choice_.reset();
    pressed_key_.reset();
    if (callback)
        callback(id, JsonValue{});
    invalidate();
}
void Renderer::recovery(const std::string &text, std::vector<std::pair<std::string, std::function<void()>>> choices,
                        std::function<void()> back) {
    cancel_editor();
    recovery_visible_ = true;
    recovery_choices_ = std::move(choices);
    if (recovery_choices_.size() > 3)
        recovery_choices_.resize(3);
    recovery_selection_ = 0;
    recovery_scroll_offset_ = 0;
    recovery_scroll_limit_ = 0;
    recovery_drag_pointer_.reset();
    recovery_reading_ = false;
    pressed_choice_.reset();
    RenderFrame shell;
    shell.viewport.width = board_.profile().width;
    shell.viewport.height = board_.profile().height;
    shell.viewport.shape = board_.profile().round_panel ? Viewport::Shape::round : Viewport::Shape::rect;
    shell.viewport.pixels_per_mm = board_.profile().pixels_per_mm;
    RenderNode n;
    n.id = "platform_recovery";
    n.kind = PrimitiveKind::text;
    n.bounds = recovery_geometry(board_.profile().width, board_.profile().height, !recovery_choices_.empty()).text;
    n.clip = n.bounds;
    constexpr std::size_t max_recovery_message_bytes = 4096;
    std::size_t end = std::min(text.size(), max_recovery_message_bytes);
    if (end < text.size()) {
        while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80) --end;
    }
    n.text = "Smoothie Control\n" + board_.profile().id + "\n" + text.substr(0, end);
    if (end < text.size()) *n.text += "\n[message truncated]";
    n.text_wrap = "word";
    TextMeasureRequest request;
    request.text = *n.text;
    request.max_width = n.bounds.width;
    request.wrap = n.text_wrap;
    const auto measured = measure_text(request);
    if (measured.ok && std::isfinite(measured.value.height)) {
        n.bounds.height = std::max(n.bounds.height, measured.value.height);
        recovery_scroll_limit_ = std::max(0.0, n.bounds.height - n.clip.height);
    }
    recovery_reading_ = recovery_choices_.empty() && recovery_scroll_limit_ > 0;
    n.style.foreground = "#e9eef4";
    n.style.background = "#101419";
    shell.nodes.push_back(std::move(n));
    auto saved = std::move(recovery_choices_);
    stage_frame(std::move(shell));
    recovery_visible_ = true;
    recovery_choices_ = std::move(saved);
    recovery_back_ = std::move(back);
}
void Renderer::scroll_recovery(double delta) {
    if (!std::isfinite(delta) || frame_->nodes.empty()) return;
    const double next = std::clamp(recovery_scroll_offset_ + delta, 0.0, recovery_scroll_limit_);
    if (next == recovery_scroll_offset_) return;
    auto shell = *frame_;
    shell.nodes[0].bounds.y = shell.nodes[0].clip.y - next;
    auto saved = std::move(recovery_choices_);
    auto back = std::move(recovery_back_);
    const auto status = stage_frame(std::move(shell));
    recovery_visible_ = true;
    recovery_choices_ = std::move(saved);
    recovery_back_ = std::move(back);
    if (status.ok()) recovery_scroll_offset_ = next;
}
void Renderer::recovery_list(std::vector<std::string> labels, std::function<void(std::size_t, double)> open,
                             std::function<void()> back, std::size_t selected, double scroll) {
    cancel_editor();
    RenderFrame shell;
    const auto &profile = board_.profile();
    shell.viewport.width = profile.width;
    shell.viewport.height = profile.height;
    shell.viewport.shape = profile.round_panel ? Viewport::Shape::round : Viewport::Shape::rect;
    shell.viewport.pixels_per_mm = profile.pixels_per_mm;
    const auto geometry = recovery_list_geometry(profile.width, profile.height, profile.round_panel);
    const auto count = labels.size();
    if (!stage_frame(std::move(shell)).ok())
        return;
    recovery_list_.emplace();
    auto &list = *recovery_list_;
    list.labels = std::move(labels);
    list.open = std::move(open);
    list.back = std::move(back);
    list.selected = std::min(selected, count);
    list.scroll = std::clamp(scroll, 0.0, geometry.scroll_limit(count));
    recovery_visible_ = true;
}
} // namespace smoothie_control::platform
