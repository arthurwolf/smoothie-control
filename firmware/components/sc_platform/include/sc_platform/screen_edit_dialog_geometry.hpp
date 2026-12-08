#pragma once

#include <smoothie_control/contracts.hpp>
#include <algorithm>

namespace smoothie_control::platform {

struct ScreenEditDialogGeometry {
    Rect panel;
    Rect description;
    Rect choices;
    double row_height;
    Rect input;
    double description_content_height = 0;

    double description_scroll_limit() const {
        return std::max(0.0, description_content_height - description.height);
    }

    bool hit_description(double x, double y) const {
        return x >= description.x && x < description.x + description.width &&
            y >= description.y && y < description.y + description.height;
    }

    bool hit_input(double x, double y) const {
        return x >= input.x && x < input.x + input.width && y >= input.y && y < input.y + input.height;
    }

    Rect choice(std::size_t row) const {
        return {choices.x, choices.y + row * row_height, choices.width, row_height};
    }

    std::optional<std::size_t> hit_choice(double x, double y) const {
        if (x < choices.x || x >= choices.x + choices.width ||
            y < choices.y || y >= choices.y + choices.height) return {};
        return static_cast<std::size_t>((y - choices.y) / row_height);
    }
};

inline ScreenEditDialogGeometry platform_dialog_geometry(const Viewport& viewport, std::size_t choices,
                                                          bool review, bool has_input,
                                                          double measured_description_height = 0) {
    const double width = viewport.width > 0 ? viewport.width : 360;
    const double height = viewport.height > 0 ? viewport.height : 360;
    const auto rows = std::min<std::size_t>(4, choices);
    const bool round = viewport.shape == Viewport::Shape::round;
    const double safe_height = round ? height * 0.7 : std::max(1.0, height - 16.0);
    const double panel_width = std::min(440.0, round ? width * 0.7 : std::max(1.0, width - 16.0));
    const double row_height = std::min(26.0, safe_height / (has_input ? 7.0 : 6.0));
    const double inset = std::min(8.0, std::min(panel_width, safe_height) / 20.0);
    const double input_height = has_input ? row_height : 0.0;
    const double input_space = has_input ? input_height + inset : 0.0;
    const double description_height = review ? row_height :
        std::min(std::max(76.0, measured_description_height),
                 safe_height - rows * row_height - 3 * inset - input_space);
    const double panel_height = description_height + rows * row_height + 3 * inset + input_space;
    const double left = (width - panel_width) / 2.0;
    const double top = review ? (height + safe_height) / 2.0 - panel_height : (height - panel_height) / 2.0;
    const double inner_width = panel_width - 2 * inset;
    return {{left, top, panel_width, panel_height},
            {left + inset, top + inset, inner_width, description_height},
            {left + inset, top + 2 * inset + description_height + input_space, inner_width, rows * row_height},
            row_height,
            {left + inset, top + 2 * inset + description_height, inner_width, input_height}};
}

} // namespace smoothie_control::platform
