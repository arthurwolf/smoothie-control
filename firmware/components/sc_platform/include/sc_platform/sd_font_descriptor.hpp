#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <string>

namespace smoothie_control::platform {
namespace sd_fonts {
inline constexpr std::array<unsigned, 9> kSizes{12, 14, 16, 18, 20, 22, 24, 28, 32};

// Available sizes must be ascending. Ties use the smaller face except
// when the preferred fallback is the higher neighbour (compiled 14 px).
template<class SizeAt>
inline size_t closest_face(double pixels, size_t count, SizeAt size_at, size_t preferred = 0) {
    if (!std::isfinite(pixels)) return preferred;
    size_t first = 0, last = count - 1;
    while (first < last) {
        const auto mid = first + (last - first) / 2;
        const double boundary = (size_at(mid) + size_at(mid + 1)) * 0.5;
        if (pixels > boundary || (pixels == boundary && preferred == mid + 1)) first = mid + 1;
        else last = mid;
    }
    return first;
}
} // namespace sd_fonts

struct FontImportDescriptor {
    unsigned size = 0;
    uint64_t length = 0;
    std::string sha256;
    std::string staging_id;
};
inline bool valid_font_import_descriptor(const FontImportDescriptor& descriptor) {
    const auto& sizes = sd_fonts::kSizes;
    const auto hex=[](const std::string& text,size_t length) {
        if (text.size()!=length) return false;
        for (char c:text) if (!((c>='0'&&c<='9') || (c>='a'&&c<='f'))) return false;
        return true;
    };
    return std::find(sizes.begin(),sizes.end(),descriptor.size)!=sizes.end() &&
           descriptor.length>=48 && descriptor.length<=256*1024 &&
           hex(descriptor.sha256,64) && hex(descriptor.staging_id,32);
}
} // namespace smoothie_control::platform
