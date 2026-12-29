#pragma once

#include <string_view>

namespace smoothie_control::linux_host {
inline bool valid_installation_id(std::string_view value) {
    return value.size() == 32 && value.find_first_not_of("0123456789abcdef") == std::string_view::npos;
}

inline bool valid_firmware_version(std::string_view value) {
    if (value.empty() || value.size() > 128 || value.front() == ' ' || value.back() == ' ') return false;
    for (unsigned char c : value)
        if (c < 32 || c > 126 || c == ',') return false;
    return true;
}

inline bool valid_usb_identity(std::string_view value) {
    return !value.empty() && value.size() <= 256 &&
           value.find_first_of("\r\n") == std::string_view::npos && value.find('\0') == std::string_view::npos;
}
} // namespace smoothie_control::linux_host
