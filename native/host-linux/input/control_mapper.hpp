// Maps a named keyboard key to engine input, as the "arrow keys" (cross) control scheme does on the panels and in the browser host
// (packages/browser-platform/src/input/control_scheme.ts, keyboard_adapter.ts). Pure: no devices, no engine instance.
//   Arrows            spatial focus move (cross scheme; list selection steps with Up/Down)
//   Enter, Space      activate the focused control (Space types a space while a text field is focused)
//   Escape, Delete    back once (cancels a text edit first); Backspace too, except while a text field is focused (erases a character)
//   Tab, Shift+Tab    next / previous focus
//   + / - (= / _)     adjust the focused number, toggle or surface by one step (Shift: ten steps)
//   Page Up/Down      scroll the focused control's container by most of a screen
//   Home              go to the home screen          Alt+Left   history back
//   Menu, Shift+F10   screen context menu            F1         help for the focused item
//   any printable key types into a focused text or number field
#pragma once
#include "keyboard_input.hpp"
#include <optional>
#include <smoothie_control/contracts.hpp>
#include <smoothie_control/gestures.hpp>
#include <string>
#include <vector>
namespace smoothie_control::linux_host {
struct FocusInfo {
    enum class Kind { none, text, number, modal_entry, adjustable, surface, other } kind = Kind::none;
    std::string id;   // focused node id, empty when nothing is focused
};
struct ControlOutput {
    std::vector<InputEvent> inputs;
    std::optional<GestureAction> gesture;   // executed through CoreGesture
};
inline GestureAction gesture_of(GestureAction::Kind kind) { GestureAction action; action.kind = kind; return action; }

inline ControlOutput map_key(const HostKey& key, const FocusInfo& focus, std::uint64_t now_ms, double viewport_height) {
    ControlOutput out;
    if (!key.pressed) return out;   // every control fires on press; releases carry nothing
    const bool modal_entry = focus.kind == FocusInfo::Kind::modal_entry;
    const bool text_field = modal_entry || focus.kind == FocusInfo::Kind::text || focus.kind == FocusInfo::Kind::number;
    auto base = [&](InputEvent::Kind kind, InputEvent::Source source = InputEvent::Source::keyboard) {
        InputEvent event; event.kind = kind; event.source = source; event.timestamp = now_ms; event.repeat = key.repeat; return event;
    };
    auto once = [&](InputEvent::Kind kind) { if (!key.repeat) out.inputs.push_back(base(kind)); };
    auto move = [&](InputEvent::Direction direction) { auto e = base(InputEvent::Kind::focus_move, InputEvent::Source::button); e.direction = direction; out.inputs.push_back(e); };
    auto adjust = [&](double delta) { auto e = base(InputEvent::Kind::adjust); e.delta = delta * (key.shift ? 10 : 1); out.inputs.push_back(e); };
    if (key.control) return out;   // shortcuts belong to the system
    const std::string& name = key.name;
    if (key.alt) {
        if (name == "ArrowLeft" && !key.repeat) out.gesture = gesture_of(GestureAction::Kind::history_back);
        else if (name == "Home" && !key.repeat) out.gesture = gesture_of(GestureAction::Kind::home);
        return out;
    }
    if (name == "ArrowUp") move(InputEvent::Direction::up);
    else if (name == "ArrowDown") move(InputEvent::Direction::down);
    else if (name == "ArrowLeft") move(InputEvent::Direction::left);
    else if (name == "ArrowRight") move(InputEvent::Direction::right);
    else if (name == "Enter") {
        if (modal_entry && !key.repeat) {
            auto event = base(InputEvent::Kind::key);
            event.key = name;
            event.pressed = true;
            out.inputs.push_back(std::move(event));
        } else if (!modal_entry) once(InputEvent::Kind::activate);
    }
    else if (name == "Escape" || name == "Delete") once(InputEvent::Kind::back);
    else if (name == "Backspace") {
        if (text_field) { auto e = base(InputEvent::Kind::key); e.key = "Backspace"; e.pressed = true; out.inputs.push_back(e); }
        else once(InputEvent::Kind::back);
    }
    else if (name == "Tab") out.inputs.push_back(base(key.shift ? InputEvent::Kind::focus_previous : InputEvent::Kind::focus_next));
    else if (name == "Home") { if (!key.repeat) out.gesture = gesture_of(GestureAction::Kind::home); }
    else if (name == "ContextMenu" || (name == "F10" && key.shift)) { if (!key.repeat) out.gesture = gesture_of(GestureAction::Kind::screen_context_menu); }
    else if (name == "F1") { if (!key.repeat) out.gesture = gesture_of(GestureAction::Kind::item_help); }
    else if (name == "PageUp" || name == "PageDown") {
        if (!focus.id.empty() && viewport_height > 0) {
            auto e = base(InputEvent::Kind::scroll, InputEvent::Source::keyboard); e.node_id = focus.id; e.dy = (name == "PageUp" ? -0.8 : 0.8) * viewport_height; out.inputs.push_back(e);
        }
    }
    else if (text_field && !key.text.empty()) {
        std::string text = key.text;
        if (focus.kind == FocusInfo::Kind::number && text.find_first_not_of("0123456789-.") != std::string::npos) return out;
        auto e = base(InputEvent::Kind::text); e.text = std::move(text); e.edit_mode = InputEvent::EditMode::append; out.inputs.push_back(e);
    }
    else if (name == " ") once(InputEvent::Kind::activate);
    else if ((name == "+" || name == "=") && focus.kind != FocusInfo::Kind::none && focus.kind != FocusInfo::Kind::other) adjust(1);
    else if ((name == "-" || name == "_") && focus.kind != FocusInfo::Kind::none && focus.kind != FocusInfo::Kind::other) adjust(-1);
    return out;
}
}
