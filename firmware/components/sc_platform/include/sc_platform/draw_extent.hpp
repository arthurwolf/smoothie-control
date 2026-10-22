#pragma once
#include "dirty_bands.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
// The surface pixels one canvas primitive can reach, so a repaint strip that misses it never sets up its draw
// descriptor. Conservative: padded for anti-aliasing, stroke caps and transformed edges, and unbounded for anything
// whose reach LVGL decides (images). A primitive the painter skips outright has the empty box. No LVGL types, so the
// host tests exercise every kind.
namespace smoothie_control::platform::draw_extent {
using dirty_bands::Box;
constexpr int32_t unbounded = 1 << 28;
inline Box everywhere() {
    return {-unbounded, -unbounded, unbounded, unbounded};
}
// Box around the inclusive corner coordinates, grown by `pad`. A non-finite value cannot be bounded.
inline Box around(double x1, double y1, double x2, double y2, double pad) {
    if (!std::isfinite(x1) || !std::isfinite(y1) || !std::isfinite(x2) || !std::isfinite(y2))
        return everywhere();
    const auto pixel = [](double value) { return int32_t(std::clamp(value, -double(unbounded), double(unbounded))); };
    return {pixel(std::floor(x1 - pad)), pixel(std::floor(y1 - pad)), pixel(std::ceil(x2 + pad)),
            pixel(std::ceil(y2 + pad))};
}
// Where a canvas text line lands, with the quarter line that italic and kerned glyphs bleed outward.
inline Box text_line(double left, double top, double width, double line_height) {
    return around(left, top, left + width + 2, top + line_height, line_height / 4 + 1);
}
// `node_x` and `node_y` are the node's top-left; primitive coordinates are relative to it. Text is measured by the
// caller (text_line); an image is scaled around a pivot LVGL chooses.
inline Box of(double node_x, double node_y, const DrawPrimitive &p) {
    const double x = node_x + p.x, y = node_y + p.y;
    switch (p.kind) {
    case DrawPrimitive::Kind::rect:
    case DrawPrimitive::Kind::rounded_rect:
    case DrawPrimitive::Kind::gradient_rect:
        return p.width > 0 && p.height > 0 ? around(x, y, x + p.width, y + p.height, 1) : Box{};
    case DrawPrimitive::Kind::circle:
        return p.radius > 0 ? around(x - p.radius, y - p.radius, x + p.radius, y + p.radius, 1) : Box{};
    case DrawPrimitive::Kind::ellipse:
        return p.rx > 0 && p.ry > 0 ? around(x - p.rx, y - p.ry, x + p.rx, y + p.ry, 1) : Box{};
    case DrawPrimitive::Kind::arc:
    case DrawPrimitive::Kind::ring:
        // The outer radius, with the pixel rounding of the centre and radius.
        return p.radius > 0 ? around(x - p.radius, y - p.radius, x + p.radius, y + p.radius, 2) : Box{};
    case DrawPrimitive::Kind::triangle:
    case DrawPrimitive::Kind::line:
    case DrawPrimitive::Kind::polyline: {
        const bool triangle = p.kind == DrawPrimitive::Kind::triangle;
        if (triangle ? p.points.size() != 3 : p.points.size() < 2)
            return Box{};
        Box box{};
        for (const auto &point : p.points) {
            const double px = node_x + point.x, py = node_y + point.y;
            box = dirty_bands::merged(box, around(px, py, px, py, 0));
        }
        // A stroke reaches half its width past the points, more at a mitred corner or a cap.
        return dirty_bands::grown(box, triangle ? 2 : int32_t(std::clamp(std::isfinite(p.width) ? p.width : 0.0, 1.0, 4096.0)) + 2);
    }
    case DrawPrimitive::Kind::text:
    case DrawPrimitive::Kind::image:
        break;
    }
    return everywhere();
}
} // namespace smoothie_control::platform::draw_extent
