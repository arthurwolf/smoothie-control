#pragma once
// Pure drawing geometry shared by the LVGL painter and the host suite.
#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>

namespace smoothie_control::platform::geometry {

// Angles are degrees clockwise from +x in screen space (components-v0.1 section 3.1, canvas_primitives.ts
// `sweep_of`). A sweep of 360 degrees or more is a full turn; a negative sweep runs counter-clockwise from
// `start` to `end`, which is the clockwise band from `end` to `start`. LVGL arcs always run clockwise from
// `from` to `to`, with `from` in [0, 360) and `to` up to one turn later. A zero sweep paints nothing.
struct ArcSpan {
    double from = 0, to = 0;
    bool full = false;
};
inline std::optional<ArcSpan> arc_span(double start, double end) {
    if (!std::isfinite(start) || !std::isfinite(end))
        return std::nullopt;
    const double sweep = end - start;
    if (sweep == 0)
        return std::nullopt;
    if (std::abs(sweep) >= 360)
        return ArcSpan{0, 360, true};
    double from = sweep < 0 ? end : start;
    from -= 360 * std::floor(from / 360);
    return ArcSpan{from, from + std::abs(sweep), false};
}

// Top edge of a text line box for a canvas `baseline` (default alphabetic: y is the baseline). `ascent` is the
// distance from the top of the line box to the baseline.
inline double text_top(double y, const char *baseline, double line_height, double ascent) {
    const std::string_view mode = baseline ? baseline : "";
    if (mode == "top" || mode == "hanging")
        return y;
    if (mode == "middle")
        return y - line_height / 2;
    if (mode == "bottom" || mode == "ideographic")
        return y - line_height;
    return y - ascent;
}
// Left edge of a canvas text line of `width` for an `anchor` (start / middle / end).
inline double text_left(double x, const char *anchor, double width) {
    const std::string_view mode = anchor ? anchor : "";
    return mode == "middle" ? x - width / 2 : mode == "end" ? x - width : x;
}

} // namespace smoothie_control::platform::geometry
