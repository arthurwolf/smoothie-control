#pragma once
// Shared by the sc-compile CLI (main.cpp) and the browser compiler module (native/wasm/compiler): both must name targets
// and escape JSON identically, because their outputs are compared byte for byte.
#include <smoothie_control/screen_compiler.hpp>
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#ifndef SC_BOARD_TARGETS
#error "SC_BOARD_TARGETS (comma-separated target keys from tools/screen-compiler/targets.txt) must be defined by the build"
#endif

namespace smoothie_control::compiler_cli {
inline std::string json_string(const std::string& text) {
    std::string out = "\"";
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') { out += '\\'; out += char(c); }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20) { char buffer[8]; std::snprintf(buffer, sizeof buffer, "\\u%04x", c); out += buffer; }
        else out += char(c);
    }
    return out + "\"";
}

/** The viewport of a target key (`adaptive`, `round-<d>`, `rect-<w>x<h>`); nothing for any other text. */
inline std::optional<Viewport> parse_target(const std::string& key) {
    if (key == kAdaptivePackTarget) return Viewport{};
    auto number = [](const std::string& text) -> std::optional<double> {
        if (text.empty() || text.size() > 5 || !std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; })) return std::nullopt;
        return double(std::stoi(text));
    };
    Viewport v;
    if (key.rfind("round-", 0) == 0) {
        const auto d = number(key.substr(6));
        if (!d) return std::nullopt;
        v.shape = Viewport::Shape::round; v.width = v.height = *d;
    } else if (key.rfind("rect-", 0) == 0) {
        const auto x = key.find('x', 5);
        if (x == std::string::npos) return std::nullopt;
        const auto w = number(key.substr(5, x - 5)), h = number(key.substr(x + 1));
        if (!w || !h) return std::nullopt;
        v.shape = Viewport::Shape::rect; v.width = *w; v.height = *h;
    } else return std::nullopt;
    if (target_key(v) != key) return std::nullopt;
    return v;
}

inline std::vector<std::string> board_targets() {
    std::vector<std::string> out;
    const std::string list = SC_BOARD_TARGETS;
    std::size_t start = 0;
    while (start < list.size()) {
        const auto comma = std::min(list.find(',', start), list.size());
        if (comma > start) out.push_back(list.substr(start, comma - start));
        start = comma + 1;
    }
    return out;
}
}
