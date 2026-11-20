#pragma once

#include <smoothie_control/contracts.hpp>
#include <algorithm>
#include <cstddef>

namespace smoothie_control::platform {
// Recovery chrome remains available without loaded content. Drawing and
// touch must use the same rectangles on every display.
struct RecoveryGeometry {
    Rect text;
    double choice_x, choice_y, choice_width;
    Rect choice(std::size_t index) const {
        return {choice_x, choice_y + static_cast<double>(index) * 28.0, choice_width, 26.0};
    }
};

inline RecoveryGeometry recovery_geometry(double width, double height) {
    width = std::max(0.0, width);
    height = std::max(0.0, height);
    const double choice_y = std::min(216.0, std::max(0.0, height - 96.0));
    const double text_y = std::min(70.0, std::max(0.0, choice_y - 146.0));
    const double text_width = std::min(250.0, std::max(0.0, width - 24.0));
    const double choice_width = std::min(200.0, std::max(0.0, width - 24.0));
    return {{(width - text_width) / 2.0, text_y, text_width,
             std::min(140.0, std::max(0.0, choice_y - text_y - 6.0))},
            (width - choice_width) / 2.0, choice_y, choice_width};
}
}
