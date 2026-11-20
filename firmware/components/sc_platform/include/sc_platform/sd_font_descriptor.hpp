#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace smoothie_control::platform {
struct FontImportDescriptor {
    unsigned size = 0;
    uint64_t length = 0;
    std::string sha256;
    std::string staging_id;
};
inline bool valid_font_import_descriptor(const FontImportDescriptor& descriptor) {
    constexpr std::array<unsigned,9> sizes{12,14,16,18,20,22,24,28,32};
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
