#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace smoothie_control::platform {
// Standard padded base64. Reject non-zero pad bits and interior padding.
// Decode straight into the caller's byte vector or binary string.
template<class Buffer>
bool append_transfer_base64(std::string_view s, Buffer& out) {
    const auto start = out.size();
    if (s.size() % 4) return false;
    if (s.empty()) return true;
    const auto bytes = s.size() / 4 * 3 - (s.back() == '=') - (s[s.size() - 2] == '=');
    if (bytes > out.max_size() - start) return false;
    out.reserve(start + bytes);
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    for (size_t i = 0; i < s.size(); i += 4) {
        int a = val(s[i]), b = val(s[i + 1]);
        const bool p2 = s[i + 2] == '=', p3 = s[i + 3] == '=';
        int c = p2 ? 0 : val(s[i + 2]), d = p3 ? 0 : val(s[i + 3]);
        if (a < 0 || b < 0 || c < 0 || d < 0 || (p2 && (!p3 || (b & 15))) || (p3 && (c & 3))
            || ((p2 || p3) && i + 4 != s.size())) {
            out.resize(start);
            return false;
        }
        uint32_t v = a << 18 | b << 12 | c << 6 | d;
        out.push_back(v >> 16); if (!p2) out.push_back(v >> 8 & 255); if (!p3) out.push_back(v & 255);
    }
    return true;
}

template<class Buffer>
bool decode_transfer_base64(std::string_view s, Buffer& out) {
    out.clear();
    return append_transfer_base64(s, out);
}
}  // namespace smoothie_control::platform
