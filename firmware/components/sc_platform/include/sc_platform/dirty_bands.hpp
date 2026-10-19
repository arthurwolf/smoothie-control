#pragma once
#include <smoothie_control/contracts.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
// Repaint areas of a partial frame. No LVGL types, so the host tests exercise every edge.
namespace smoothie_control::platform::dirty_bands {
// Inclusive pixel box in surface coordinates; empty when a corner is inverted.
struct Box {
    int32_t x1 = 0, y1 = 0, x2 = -1, y2 = -1;
    bool empty() const { return x2 < x1 || y2 < y1; }
};
inline bool overlaps(const Box &a, const Box &b) {
    return !a.empty() && !b.empty() && a.x1 <= b.x2 && b.x1 <= a.x2 && a.y1 <= b.y2 && b.y1 <= a.y2;
}
inline Box intersection(const Box &a, const Box &b) {
    return {std::max(a.x1, b.x1), std::max(a.y1, b.y1), std::min(a.x2, b.x2), std::min(a.y2, b.y2)};
}
inline Box merged(const Box &a, const Box &b) {
    if (a.empty())
        return b;
    if (b.empty())
        return a;
    return {std::min(a.x1, b.x1), std::min(a.y1, b.y1), std::max(a.x2, b.x2), std::max(a.y2, b.y2)};
}
inline Box grown(const Box &a, int32_t by) {
    return a.empty() ? a : Box{a.x1 - by, a.y1 - by, a.x2 + by, a.y2 + by};
}
// One area per engine dirty region, padded by two pixels (focus ring, anti-aliased edges). The rows are the region's;
// the columns are the whole surface when `full_width`, else the region's own plus the horizontal reach of every
// `ink` box (the text runs of the frame being left and of the frame being shown) that touches the padded region, so a
// run is repainted across its full measured width wherever its glyphs overhang their node. A region covering the
// whole surface collapses to one whole-surface area. `ink` is clamped to the surface here.
inline std::vector<Box> bands(const std::vector<Rect> &regions, double width, double height, const std::vector<Box> &ink,
                              bool full_width) {
    std::vector<Box> out;
    for (const auto &r : regions) {
        const double y1 = std::max(0.0, std::floor(r.y) - 2), y2 = std::min(height, std::ceil(r.y + r.height) + 2);
        double x1 = 0, x2 = width;
        if (!full_width) {
            x1 = std::max(0.0, std::floor(r.x) - 2);
            x2 = std::min(width, std::ceil(r.x + r.width) + 2);
        }
        if (!(r.width >= 0) || !(r.height >= 0) || x2 <= x1 || y2 <= y1)
            continue;
        Box band{int32_t(x1), int32_t(y1), int32_t(x2) - 1, int32_t(y2) - 1};
        if (!full_width) {
            const Box padded = band;
            for (const auto &box : ink)
                if (overlaps(padded, box))
                    band = merged(band, intersection(box, {0, band.y1, int32_t(width) - 1, band.y2}));
        }
        if (band.x1 <= 0 && band.y1 <= 0 && band.x2 >= int32_t(width) - 1 && band.y2 >= int32_t(height) - 1)
            return {{0, 0, int32_t(width) - 1, int32_t(height) - 1}};
        out.push_back(band);
    }
    return out;
}
} // namespace smoothie_control::platform::dirty_bands
