#pragma once

#include <smoothie_control/contracts.hpp>
#include <algorithm>
#include <cstddef>

namespace smoothie_control::platform {
// Recovery chrome remains available without loaded content. Drawing and
// touch must use the same rectangles on every display.
struct RecoveryGeometry {
    Rect text, reading_hint;
    double choice_x, choice_y, choice_width;
    Rect choice(std::size_t index) const {
        return {choice_x, choice_y + static_cast<double>(index) * 28.0, choice_width, 26.0};
    }
};

inline RecoveryGeometry recovery_geometry(double width, double height, bool has_choices) {
    width = std::max(0.0, width);
    height = std::max(0.0, height);
    const double choice_y = std::min(216.0, std::max(0.0, height - 96.0));
    const double text_top = std::min(70.0, std::max(0.0, choice_y - 146.0));
    const double text_width = std::min(250.0, std::max(0.0, width - 24.0));
    const double text_x = (width - text_width) / 2.0;
    const bool hint_beside_text = has_choices && text_top < 22.0 && text_x >= 180.0;
    const double text_y = hint_beside_text ? text_top : std::max(text_top, std::min(24.0, height));
    const double text_bottom = has_choices ? choice_y - 6.0 : height - 12.0;
    const double choice_width = std::min(200.0, std::max(0.0, width - 24.0));
    const Rect reading_hint = hint_beside_text
        ? Rect{text_x + text_width + 8.0, text_y, text_x - 20.0, 20.0}
        : Rect{text_x, std::max(0.0, text_y - 22.0), text_width, 20.0};
    return {{text_x, text_y, text_width,
             std::min(140.0, std::max(0.0, text_bottom - text_y))},
            reading_hint, (width - choice_width) / 2.0, choice_y, choice_width};
}

// Keep the full list and its fixed return action inside the round panel's
// inscribed square. Rectangular panels use the available width.
struct RecoveryListGeometry {
    static constexpr double row_height = 36;
    static constexpr double row_step = 40;
    Rect title, list, back;

    Rect row(std::size_t index, double offset) const {
        return {list.x, list.y + index * row_step - offset, list.width, row_height};
    }

    double scroll_limit(std::size_t count) const {
        const double content_height = count ? count * row_step - (row_step - row_height) : 0;
        return std::max(0.0, content_height - list.height);
    }
};

inline RecoveryListGeometry recovery_list_geometry(double width, double height, bool round) {
    const double safe_width = round ? std::min(width, height) * 0.70710678 : width;
    const double safe_height = round ? safe_width : height;
    const double inner_width = std::clamp(safe_width - 16, 0.0, 360.0);
    const double left = (width - inner_width) / 2;
    const double top = (height - safe_height) / 2 + 4;
    const double bottom = (height + safe_height) / 2 - 4;
    return {{left, top, inner_width, 24},
            {left, top + 28, inner_width, std::max(0.0, bottom - top - 68)},
            {left, bottom - 36, inner_width, 36}};
}
}
