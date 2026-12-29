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
class Band {
public:
    Band() = default;
    Band(const Rect& r, double width, double height, bool full_width) {
        const double y1 = std::max(0.0, std::floor(r.y) - 2), y2 = std::min(height, std::ceil(r.y + r.height) + 2);
        double x1 = 0, x2 = width;
        if (!full_width) {
            x1 = std::max(0.0, std::floor(r.x) - 2);
            x2 = std::min(width, std::ceil(r.x + r.width) + 2);
        }
        if (!(r.width >= 0) || !(r.height >= 0) || x2 <= x1 || y2 <= y1)
            return;
        padded_ = {int32_t(x1), int32_t(y1), int32_t(x2) - 1, int32_t(y2) - 1};
        area_ = padded_;
        right_ = int32_t(width) - 1;
    }
    // Always compare with the original padding. Widening for old ink must
    // not make unrelated new text on the same row count as damage.
    void include(const Box& box) {
        if (overlaps(padded_, box))
            area_ = merged(area_, intersection(box, {0, padded_.y1, right_, padded_.y2}));
    }
    Box area() const { return area_; }
private:
    Box padded_, area_;
    int32_t right_ = -1;
};

inline std::vector<Box> bands(const std::vector<Rect> &regions, double width, double height, const std::vector<Box> &ink,
                              bool full_width) {
    std::vector<Box> out;
    for (const auto &r : regions) {
        Band region(r, width, height, full_width);
        if (region.area().empty()) continue;
        if (!full_width)
            for (const auto &box : ink) region.include(box);
        const auto band = region.area();
        if (band.x1 <= 0 && band.y1 <= 0 && band.x2 >= int32_t(width) - 1 && band.y2 >= int32_t(height) - 1)
            return {{0, 0, int32_t(width) - 1, int32_t(height) - 1}};
        out.push_back(band);
    }
    return out;
}
// The bar's AXS15231B driver has no row address command. RAMWR starts at
// row zero and RAMWRC only continues from the end of the preceding strip.
// Submit one contiguous prefix so LVGL cannot split it into disjoint windows.
inline Box axs15231b_prefix(const std::vector<Rect> &regions, int width, int height, int *unchanged_rows = nullptr) {
    int bottom = 0, top = height;
    for (const auto &r : regions) {
        if (!(r.width >= 0 && r.height >= 0 && r.x < width + 2 && r.x + r.width > -2 &&
              r.y < height + 2 && r.y + r.height > -2))
            continue;
        top = std::min(top, int(std::max(0.0, std::floor(double(r.y)) - 2)));
        bottom = std::max(bottom, int(std::min(double(height), std::ceil(double(r.y + r.height)) + 2)));
    }
    if (unchanged_rows) *unchanged_rows = bottom > top ? top : 0;
    return {0, 0, width - 1, bottom - 1};
}
} // namespace smoothie_control::platform::dirty_bands
