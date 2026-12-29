#pragma once
#include "internal.hpp"

namespace smoothie_control::detail::value_fit {
// Size the resolved value, including units, without feeding it back into flex
// or moving neighbouring controls when the number of digits changes.
template<class Measure>
void place(RenderFrame& frame, const ThemeTokens& theme, const Measure& measure) {
    for (auto& n : frame.nodes) {
        const auto role = n.style.text_role.value_or("body");
        const auto base = role.substr(role.rfind('_') + 1);
        const bool reading = n.kind == PrimitiveKind::text && (base == "metric" || base == "mono");
        if (!reading && n.kind != PrimitiveKind::number_input && n.kind != PrimitiveKind::value) continue;
        if (reading && (!n.text || n.text->find_first_of("0123456789") > 3 || n.text->find_first_of("/:") != std::string::npos)) continue;
        if (!reading || !n.text_align) n.text_align = "center";
        if (!n.text || n.text->empty() || n.text_rotation || n.interaction.error_reason ||
            n.text->find_first_of("\r\n") != std::string::npos) continue;
        const auto token = theme.text.find(role);
        if (token == theme.text.end()) continue;
        const double width = n.bounds.width - std::max(8., n.inset.left)
            - std::max(8., n.inset.right) - n.content_inset_right - 4;
        const double height = std::min(n.bounds.height * .82, n.bounds.height - n.inset.top - n.inset.bottom);
        int low = int(std::ceil(token->second.size)) + 1;
        int high = int(std::min(56., height));
        while (low <= high) {
            const int size = (low + high) / 2;
            const auto m = measure(*n.text, role, size);
            if (m.ok && m.value.width <= width && m.value.height <= height) {
                n.font_size = size;
                low = size + 1;
            } else high = size - 1;
        }
    }
}
}
