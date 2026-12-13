#pragma once
// Theme colour lookup for the LVGL painter. The core already resolves every authored colour of a node into
// `RenderNode::style` hex; this resolves what it does not: the colours the painter itself needs (border,
// accent, raised surface, on_accent, error, overlay, outline ...) and any token name that reaches the
// painter unresolved. The derived-token chains are components-v0.1 section 6 and mirror
// native/core/src/part_style.cpp (`kDerived`), so firmware and core agree on every fallback.
//
// Pure (no LVGL): the host suite exercises it directly.
#include <smoothie_control/contracts.hpp>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace smoothie_control::platform::palette {

struct Rgba {
    std::uint8_t r = 0, g = 0, b = 0, a = 255;
    bool operator==(const Rgba &o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
    std::uint32_t packed() const { return (std::uint32_t(r) << 16) | (std::uint32_t(g) << 8) | b; } // 0xRRGGBB
};

// "#rgb", "#rgba", "#rrggbb", "#rrggbbaa" (case-insensitive). Anything else is not a colour.
inline std::optional<Rgba> parse(std::string_view text) {
    if (text.empty() || text.front() != '#')
        return std::nullopt;
    text.remove_prefix(1);
    if (text.size() != 3 && text.size() != 4 && text.size() != 6 && text.size() != 8)
        return std::nullopt;
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return -1;
    };
    int digits[8];
    for (std::size_t i = 0; i < text.size(); ++i)
        if ((digits[i] = nibble(text[i])) < 0)
            return std::nullopt;
    Rgba out;
    if (text.size() <= 4) {
        out.r = std::uint8_t(digits[0] * 17);
        out.g = std::uint8_t(digits[1] * 17);
        out.b = std::uint8_t(digits[2] * 17);
        if (text.size() == 4)
            out.a = std::uint8_t(digits[3] * 17);
    } else {
        out.r = std::uint8_t(digits[0] * 16 + digits[1]);
        out.g = std::uint8_t(digits[2] * 16 + digits[3]);
        out.b = std::uint8_t(digits[4] * 16 + digits[5]);
        if (text.size() == 8)
            out.a = std::uint8_t(digits[6] * 16 + digits[7]);
    }
    return out;
}

// The only literal colours in the painter. They exist for the moments before any theme has reached the
// renderer (recovery shell on a fresh boot) and for a node whose foreground is missing, which the core never
// produces (layout.cpp always resolves it). Once a theme is delivered none of these is read, except for a
// token the theme and its fallback chain leave undefined.
struct Emergency {
    static constexpr Rgba foreground{0xe9, 0xee, 0xf4, 255};
    static constexpr Rgba surface{0x10, 0x14, 0x19, 255};
    static constexpr Rgba raised{0x26, 0x34, 0x46, 255};
    static constexpr Rgba border{0x68, 0x79, 0x8b, 255};
    static constexpr Rgba accent{0x69, 0xad, 0xff, 255};
    static constexpr Rgba on_accent{0x10, 0x14, 0x19, 255};
    static constexpr Rgba error{0xff, 0x85, 0x94, 255};
    static constexpr Rgba overlay{0x15, 0x19, 0x1f, 255};
    static constexpr Rgba selected{0x2c, 0x46, 0x64, 255};
    static constexpr Rgba key{0x24, 0x34, 0x47, 255};
};

class Palette {
  public:
    explicit Palette(const ThemeTokens *tokens = nullptr) : tokens_(tokens) {}
    bool themed() const { return tokens_ != nullptr; }

    // A theme colour by token name: the entry itself (a hex value or another token), else the first present
    // fallback of section 6. `transparent` is always known. Undefined: nullopt.
    std::optional<Rgba> token(std::string_view name, int depth = 0) const {
        if (depth > 6)
            return std::nullopt;
        if (name == "transparent")
            return Rgba{0, 0, 0, 0};
        if (tokens_) {
            const auto found = tokens_->colors.find(std::string(name));
            if (found != tokens_->colors.end()) {
                if (auto hex = parse(found->second))
                    return hex;
                if (found->second != name)
                    if (auto alias = token(found->second, depth + 1))
                        return alias;
            }
        }
        for (const auto &derived : kDerived) {
            if (name != derived.name)
                continue;
            for (const char *const *next = derived.next; *next; ++next)
                if (auto resolved = token(*next, depth + 1))
                    return resolved;
            break;
        }
        return std::nullopt;
    }
    Rgba token_or(std::string_view name, Rgba fallback) const { return token(name).value_or(fallback); }

    // An authored colour value: hex, else a token name. Absent or unknown: nullopt.
    std::optional<Rgba> resolve_text(std::string_view value) const {
        if (value.empty())
            return std::nullopt;
        if (auto hex = parse(value))
            return hex;
        return token(value);
    }
    std::optional<Rgba> resolve(const std::optional<std::string> &value) const {
        return value ? resolve_text(*value) : std::nullopt;
    }

  private:
    struct Derived {
        const char *name;
        const char *next[3];
    };
    static constexpr Derived kDerived[] = {
        {"surface_variant", {"raised", "surface", nullptr}}, {"outline", {"border", "foreground", nullptr}},
        {"on_accent", {"background", nullptr}},               {"success", {"accent", nullptr}},
        {"warning", {"accent", nullptr}},                     {"info", {"accent", nullptr}},
        {"heat_cold", {"info", "accent", nullptr}},           {"heat_hot", {"error", nullptr}},
        {"grid", {"border", "outline", nullptr}},             {"axis_x", {"error", nullptr}},
        {"axis_y", {"success", "accent", nullptr}},           {"axis_z", {"info", "accent", nullptr}},
        {"axis_e", {"warning", "accent", nullptr}},           {"overlay", {"surface", nullptr}},
        {"scrim", {"background", nullptr}},                   {"border", {"foreground", nullptr}},
        {"raised", {"surface", nullptr}},                     {"muted", {"disabled", nullptr}},
        {"focus", {"accent", nullptr}},                       {"danger_surface", {"surface", nullptr}},
        {"diagram", {"accent", nullptr}}};
    const ThemeTokens *tokens_;
};

// Colours of the host-drawn chrome (dialog, editor, on-screen keyboard, recovery shell). It is not authored
// content, so it has no node style: it reads the active theme's tokens and uses the emergency colours only
// for a token the theme and its fallback chain leave undefined (or before any theme was delivered).
struct Chrome {
    Rgba panel, panel_border, text, selected_fill, selected_text, selected_border, key, key_text, recovery_fill,
        recovery_border;
};
inline Chrome chrome(const Palette &theme) {
    Chrome out;
    out.text = theme.token_or("foreground", Emergency::foreground);
    out.panel = theme.token_or("overlay", Emergency::overlay);
    out.panel_border = theme.token_or("outline", Emergency::border);
    // The selection pair stays legible: a themed accent comes with its on_accent, the emergency one with plain text.
    if (const auto accent = theme.token("accent")) {
        out.selected_fill = *accent;
        out.selected_text = theme.token_or("on_accent", Emergency::on_accent);
    } else {
        out.selected_fill = Emergency::selected;
        out.selected_text = out.text;
    }
    out.selected_border = out.text;
    out.key = theme.token_or("surface_variant", Emergency::key);
    out.key_text = out.text;
    out.recovery_fill = theme.token_or("surface_variant", Emergency::raised);
    out.recovery_border = out.panel_border;
    return out;
}

// Opacity of a colour's alpha byte combined with a node/draw opacity (0..255 each).
inline std::uint8_t combined_alpha(const std::optional<Rgba> &color, std::uint8_t opacity) {
    return color ? std::uint8_t(unsigned(opacity) * color->a / 255) : opacity;
}

// Opacity a node paints with. The engine already folds the theme's disabled opacity into `style.opacity`, so painters
// must not dim a disabled node a second time.
inline std::uint8_t node_opacity(const RenderNode &node) {
    const double value = node.style.opacity.value_or(1.0);
    return std::uint8_t(255 * (value < 0 ? 0.0 : value > 1 ? 1.0 : value));
}

} // namespace smoothie_control::platform::palette
