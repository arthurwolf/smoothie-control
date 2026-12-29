#pragma once
#include <string_view>

namespace smoothie_control::platform::http_encoding {
enum class Coding { identity, deflate, unacceptable };

namespace detail {
inline std::string_view trim(std::string_view value) {
    const auto first = value.find_first_not_of(" \t");
    if (first == std::string_view::npos) return {};
    return value.substr(first, value.find_last_not_of(" \t") - first + 1);
}
inline bool equals(std::string_view token, std::string_view lower) {
    if (token.size() != lower.size()) return false;
    for (size_t i = 0; i < token.size(); ++i) {
        char c = token[i];
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        if (c != lower[i]) return false;
    }
    return true;
}
// HTTP weights have at most three fractional digits. Invalid weights do
// not opt a client into receiving a compressed body.
inline int quality(std::string_view options) {
    if (!equals(options.substr(0, 2), "q=") || options.size() < 3 || options.size() > 7) return 0;
    options.remove_prefix(2);
    if (options.front() != '0' && options.front() != '1') return 0;
    int weight = options.front() == '1' ? 1000 : 0;
    if (options.size() > 1 && options[1] != '.') return 0;
    int place = 100;
    for (size_t i = 2; i < options.size(); ++i) {
        if (options[i] < '0' || options[i] > '9') return 0;
        weight += (options[i] - '0') * place;
        place /= 10;
    }
    return weight <= 1000 ? weight : 0;
}
}  // namespace detail

// RFC 9110 section 12.5.3. Keep the unencoded representation for clients
// that omit Accept-Encoding, including existing diagnostic tools.
inline Coding choose(std::string_view header) {
    int deflate = -1, identity = -1, wildcard = -1;
    while (!header.empty()) {
        const auto comma = header.find(',');
        const auto item = header.substr(0, comma);
        const auto separator = item.find(';');
        const auto token = detail::trim(item.substr(0, separator));
        const int weight = separator == std::string_view::npos ? 1000 :
                           detail::quality(detail::trim(item.substr(separator + 1)));
        if (detail::equals(token, "deflate")) deflate = weight;
        else if (detail::equals(token, "identity")) identity = weight;
        else if (token == "*") wildcard = weight;
        if (comma == std::string_view::npos) break;
        header.remove_prefix(comma + 1);
    }
    if (deflate < 0) deflate = wildcard;
    if (deflate > 0 && deflate >= identity) return Coding::deflate;
    if (!identity || (identity < 0 && wildcard == 0)) return Coding::unacceptable;
    return Coding::identity;
}
}  // namespace smoothie_control::platform::http_encoding
