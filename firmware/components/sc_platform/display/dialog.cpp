#include "sc_platform/renderer.hpp"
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
    dialog_ = std::move(d);
    dialog_result_ = std::move(result);
    dialog_selection_ = 0;
    dialog_text_.clear();
    dialog_dragging_ = false;
    dialog_joystick_pressed_ = false;
    keyboard_joystick_direction_ = 0;
    keyboard_visible_ = bool(dialog_->input);
    keyboard_page_ = 0;
    keyboard_selection_ = 0;
    pressed_choice_.reset();
    pressed_key_.reset();
    if (surface_)
        lv_obj_invalidate(surface_);
    return {};
}
bool Renderer::dialog_input(const InputEvent &incoming) {
    if (!dialog_)
        return false;
    InputEvent e = incoming;
    if (e.kind == InputEvent::Kind::key && e.pressed) {
        if (e.key == "Escape")
            e.kind = InputEvent::Kind::back;
        else if (!keyboard_visible_ && (e.key == "Enter" || e.key == " ") && !e.repeat)
            e.kind = InputEvent::Kind::activate;
        else if (e.key == "Tab" || e.key == "ArrowRight" || e.key == "ArrowDown" || e.key == "ArrowLeft" ||
                 e.key == "ArrowUp") {
            const bool reverse = e.key == "ArrowLeft" || e.key == "ArrowUp" ||
                                 std::find(e.modifiers.begin(), e.modifiers.end(), "shift") != e.modifiers.end();
            e.kind = reverse ? InputEvent::Kind::focus_previous : InputEvent::Kind::focus_next;
        }
    }
    if (e.kind == InputEvent::Kind::joystick && !keyboard_visible_) {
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
    if (e.kind == InputEvent::Kind::scroll) {
        e.kind = InputEvent::Kind::adjust;
        e.delta = e.dy < 0 ? -1 : 1;
    }
    if (e.kind == InputEvent::Kind::back) {
        if (dialog_->cancelable)
            cancel_dialog();
        else {
            composing_ = false;
            composition_text_.clear();
            keyboard_visible_ = false;
            invalidate();
        }
        return true;
    }
    if (dialog_->input && keyboard_visible_) {
        keyboard_input(e, dialog_text_, dialog_->input->max_length.value_or(256),
                       dialog_->input->kind == DialogInput::Kind::number, [this] {
                           keyboard_visible_ = false;
                           invalidate();
                       });
        return true;
    }
    if (e.kind == InputEvent::Kind::focus_next || e.kind == InputEvent::Kind::adjust)
        dialog_selection_ =
            (dialog_selection_ + dialog_->choices.size() + (e.delta < 0 ? -1 : 1)) % dialog_->choices.size();
    if (e.kind == InputEvent::Kind::focus_previous)
        dialog_selection_ = (dialog_selection_ + dialog_->choices.size() - 1) % dialog_->choices.size();
    auto choice_at = [&]() -> std::optional<size_t> {
        if (e.x < 100 || e.x >= 260 || e.y < 258 || e.y >= 330)
            return {};
        const size_t first = dialog_selection_ > 3 ? dialog_selection_ - 3 : 0, row = first + size_t((e.y - 258) / 18);
        return row < dialog_->choices.size() ? std::optional<size_t>{row} : std::nullopt;
    };
    if (e.kind == InputEvent::Kind::pointer_down) {
        dialog_last_y_ = e.y;
        dialog_dragging_ = false;
        pressed_choice_ = choice_at();
        if (dialog_->input && e.y >= 116 && e.y < 144) {
            keyboard_visible_ = true;
            pressed_choice_.reset();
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
        if (activate)
            dialog_selection_ = *row;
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
                    keyboard_visible_ = true;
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
        keyboard_visible_ = false;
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
    dialog_text_.clear();
    composing_ = false;
    composition_text_.clear();
    keyboard_visible_ = false;
    pressed_choice_.reset();
    pressed_key_.reset();
    if (callback)
        callback(id, JsonValue{});
    if (surface_)
        lv_obj_invalidate(surface_);
}
void Renderer::recovery(const std::string &text, std::vector<std::pair<std::string, std::function<void()>>> choices) {
    cancel_editor();
    recovery_visible_ = true;
    recovery_choices_ = std::move(choices);
    if (recovery_choices_.size() > 3)
        recovery_choices_.resize(3);
    recovery_selection_ = 0;
    pressed_choice_.reset();
    RenderFrame shell;
    shell.viewport.width = board_.profile().width;
    shell.viewport.height = board_.profile().height;
    shell.viewport.shape = board_.profile().round_panel ? Viewport::Shape::round : Viewport::Shape::rect;
    RenderNode n;
    n.id = "platform_recovery";
    n.kind = PrimitiveKind::text;
    const double dx = (board_.profile().width - 360) / 2.0, dy = (board_.profile().height - 360) / 2.0;
    n.bounds = {55 + dx, 70 + dy, 250, 140};
    n.clip = n.bounds;
    n.text = "Smoothie Control\n" + board_.profile().id + "\n" + text.substr(0, 512);
    n.style.foreground = "#e9eef4";
    n.style.background = "#101419";
    shell.nodes.push_back(std::move(n));
    auto saved = std::move(recovery_choices_);
    stage_frame(std::move(shell));
    recovery_visible_ = true;
    recovery_choices_ = std::move(saved);
}
} // namespace smoothie_control::platform
