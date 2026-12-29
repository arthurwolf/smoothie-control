#pragma once
#include <charconv>
#include <cstdint>
#include <string_view>

namespace smoothie_control::platform::shell_fields {
// Views borrow from a single live request or reply. Only retain fields that
// must outlive the line (e.g. names from multiple directory pages).
inline std::string_view take(std::string_view& input, char separator) {
    const auto at = input.find(separator);
    const auto field = input.substr(0, at);
    input.remove_prefix(at == input.npos ? input.size() : at + 1);
    return field;
}

inline std::string_view word(std::string_view& line, bool skip_machine = false) {
    constexpr auto whitespace = " \t\r\n\v\f";
    for (;;) {
        const auto start = line.find_first_not_of(whitespace);
        if (start == line.npos) {
            line = {};
            return {};
        }
        line.remove_prefix(start);
        const auto token = line.substr(0, line.find_first_of(whitespace));
        line.remove_prefix(token.size());
        if (!skip_machine || token != "--machine") return token;
    }
}

template<typename Number>
inline bool decimal(std::string_view field, Number& value) {
    if (field.empty()) return false;
    const auto* end = field.data() + field.size();
    const auto result = std::from_chars(field.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

struct MemoryInfo {
    uint64_t internal_free = 0, internal_min = 0, internal_largest = 0, external_free = 0, uptime_us = 0;

    explicit MemoryInfo(std::string_view reply) {
        while (!reply.empty()) {
            auto field = word(reply);
            const auto key = take(field, '=');
            uint64_t value = 0;
            if (!decimal(field, value)) continue;
            if (key == "int8_free") internal_free = value;
            else if (key == "int8_min") internal_min = value;
            else if (key == "int8_largest") internal_largest = value;
            else if (key == "ext8_free") external_free = value;
            else if (key == "uptime_us") uptime_us = value;
        }
    }
};
}  // namespace smoothie_control::platform::shell_fields
