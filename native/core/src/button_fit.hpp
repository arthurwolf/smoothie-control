#pragma once
#include "internal.hpp"

// Page fitting runs after layout. It may change paint boxes, never hit targets,
// scroll extents or the next intrinsic measurement.
namespace smoothie_control::detail::button_fit {
inline bool fixed(const JsonValue::Object& extensions) {
    auto it = extensions.find("smoothie:button-fit");
    if (it == extensions.end()) return false;
    const auto* mode = std::get_if<std::string>(&it->second.data);
    return mode && *mode == "fixed";
}

inline double pixels(const JsonValue::Object& extensions, const char* key) {
    const auto it = extensions.find(key);
    if (it == extensions.end()) return 0;
    const auto* value = std::get_if<double>(&it->second.data);
    return value && *value >= 1 && *value <= 512 ? *value : 0;
}

struct Member {
    RenderNode* node;
    Rect room;
    double width = 0, height = 0;
};
struct Fit {
    double size = 0, icon = 0;
    bool stack = false;
};
using Measure = std::function<Result<TextMetrics>(const std::string&, const std::string&, double)>;

inline void fit_group(std::vector<Member>& group, const std::string& role, double base,
                      double original_icon, const Measure& measure) {
    const double limit = std::floor(std::min(36., base * 1.85));
    if (limit < base) return;
    bool has_icons = false;
    double ratio = 0, shortest = group.front().node->bounds.height;
    for (auto& m : group) {
        const auto& b = m.node->bounds;
        if (m.room.width <= 0 || m.room.height <= 0) return;
        if (m.node->asset) {
            has_icons = true;
            ratio = std::max(ratio, b.width / b.height);
        }
        shortest = std::min(shortest, b.height);
    }
    // Ask the host for real advances, including discrete device font sizes.
    // The last check also records the exact dimensions used for painting.
    auto capacity = [&](double size, bool stack, double side) {
        const double gap = std::ceil(size * .30);
        for (auto& m : group) {
            const auto metric = measure(*m.node->text, role, size);
            if (!metric.ok || !std::isfinite(metric.value.width) || !std::isfinite(metric.value.height)
                || metric.value.width <= 0 || metric.value.height <= 0) return 0.;
            m.width = std::ceil(metric.value.width) + 2;
            m.height = std::ceil(metric.value.height);
            if (m.width > m.room.width || m.height > m.room.height) return 0.;
            if (!m.node->asset) continue;
            side = std::min(side, stack ? std::min(m.room.width, m.room.height - m.height - gap)
                                        : std::min(m.room.height, m.room.width - m.width - gap));
            if (side < original_icon) return 0.;
        }
        return std::floor(side);
    };
    auto largest = [&](bool stack) {
        Fit result;
        int lo = int(std::ceil(base)), hi = int(limit);
        while (lo <= hi) {
            const int size = (lo + hi) / 2;
            const double icon = capacity(size, stack, std::floor(size * (stack ? 2 : 1.45)));
            if (icon >= std::max(original_icon, std::ceil(size * .85))) {
                result = {double(size), icon, stack};
                lo = size + 1;
            } else hi = size - 1;
        }
        return result;
    };
    const auto top = has_icons ? largest(true) : Fit{}, left = largest(false);
    const auto fit = top.size > left.size || (ratio <= 2.6 && top.size >= left.size - 1) ? top : left;
    if (!fit.size) return;
    const double used = fit.stack ? fit.icon + std::ceil(.3 * fit.size) + fit.size : (has_icons ? std::max(fit.icon, fit.size) : fit.size);
    const double scale = used < .48 * shortest ? .9 : .8;
    const double size = std::max(base, std::round(scale * fit.size));
    const double icon = std::max(original_icon, std::round(scale * fit.icon));
    const double gap = std::ceil(.3 * size);
    // Recheck actual space, not the pre-scaling ratio cap. Independent rounding can shift it by one pixel.
    if ((size == base && (!has_icons || icon == original_icon)) || capacity(size, fit.stack, icon) < icon) return;
    for (const auto& m : group) {
        auto& n = *m.node;
        const auto& r = m.room;
        n.font_size = size;
        if (!n.asset) continue; // Normal caption alignment and padding, no phantom icon gap.
        const double spare = r.width - icon - gap - m.width;
        const double x = r.x + (n.text_align == "start" ? 0 : n.text_align == "end" ? spare : spare / 2);
        const double y = r.y + (r.height - icon - gap - m.height) / 2;
        n.icon_stack = fit.stack;
        n.icon_box = Rect{snap(fit.stack ? r.x + (r.width - icon) / 2 : x),
                          snap(fit.stack ? y : r.y + (r.height - icon) / 2), icon, icon};
        n.label_box = Rect{snap(fit.stack ? r.x + (r.width - m.width) / 2 : x + icon + gap),
                           snap(fit.stack ? y + icon + gap : r.y + (r.height - m.height) / 2), m.width, m.height};
    }
}

inline void place(SceneResult& scene, const ScreenDefinition& screen, const ThemeTokens& theme, const Measure& measure) {
    std::map<std::string, std::vector<Member>> groups;
    const bool page = !fixed(screen.extensions);
    for (auto& n : scene.frame.nodes) {
        const auto def = scene.definitions.find(n.id);
        const auto* source = def == scene.definitions.end() ? nullptr : def->second.get();
        const auto* ext = source && n.kind == PrimitiveKind::button ? &source->widget->extensions : nullptr;
        const double icon = ext ? pixels(*ext, "smoothie:icon-size") : 0;
        if (ext) n.font_size = pixels(*ext, "smoothie:font-size");
        apply_content_boxes(n, theme, [&](const std::string& text, const std::string& role) {
            return measure(text, role, n.font_size);
        }, icon);
        if (!page || !ext || n.font_size || icon || fixed(*ext) || !n.text || n.text->empty()
            || n.text_rotation || n.text->find_first_of("\r\n") != std::string::npos) continue;
        // Check the untranslated caption so changing locale cannot promote a footer action.
        const auto& b = n.bounds;
        const auto& label = source->text;
        if ((label == "Back" || label == "Home" || label == "Setup" || label == "Stop" ||
             label == "Stop…" || label == "Send stop" || label == "Refresh")
            && b.y + b.height > scene.frame.viewport.height * .87) continue;
        const double px = std::max({6., std::ceil(.055 * b.width), n.inset.left, n.inset.right});
        const double py = std::max({4., std::ceil(.12 * b.height), n.inset.top, n.inset.bottom});
        groups[n.style.text_role.value_or("body")].push_back({&n,
            {b.x + px, b.y + py, b.width - n.content_inset_right - 2 * px, b.height - 2 * py}});
    }
    for (auto& entry : groups) {
        auto token = theme.text.find(entry.first);
        if (token == theme.text.end()) token = theme.text.find("body");
        if (token != theme.text.end())
            fit_group(entry.second, entry.first, token->second.size, button_icon_size(theme, entry.first).first, measure);
    }
    // Step controls put the amount first on a short row. Reuse the fitted
    // pair's outer edges and gap, including the fallback for compact panels.
    for (auto& n : scene.frame.nodes) {
        if (n.kind != PrimitiveKind::button || !n.text) continue;
        const auto def = scene.definitions.find(n.id);
        if (def == scene.definitions.end() || !def->second) continue;
        const auto& extensions = def->second->widget->extensions;
        const auto it = extensions.find("smoothie:step-sign");
        if (it == extensions.end()) continue;
        const auto* sign = std::get_if<std::string>(&it->second.data);
        if (!sign || (*sign != "+" && *sign != "−")) continue;
        // The resolved caption may change with the selected jog increment.
        if (!def->second->a11y.label) {
            const auto& caption = *n.text;
            const bool axis = caption.size() > 2 && caption[1] == ' ' &&
                std::string_view("XYZABC").find(caption[0]) != std::string_view::npos;
            n.a11y.label = axis ? caption.substr(0, 2) + *sign + caption.substr(2) : *sign + " " + caption;
        }
        if (!n.icon_box || !n.label_box) continue;
        auto& icon = *n.icon_box;
        auto& label = *n.label_box;
        if (icon.x + icon.width <= label.x) {
            const double left = icon.x;
            icon.x = label.x + label.width - icon.width;
            label.x = left;
        }
    }
}
}
