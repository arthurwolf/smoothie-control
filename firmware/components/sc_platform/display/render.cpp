#include "sc_platform/renderer.hpp"
#include <src/misc/lv_area_private.h>
#include <cmath>
#include <cstdlib>
namespace smoothie_control::platform {
namespace {
std::string text_tail(const std::string &text, size_t bytes) {
    size_t start = text.size() > bytes ? text.size() - bytes : 0;
    while (start < text.size() && (static_cast<unsigned char>(text[start]) & 0xc0) == 0x80)
        ++start;
    return text.substr(start);
}
lv_color_t color(const std::optional<std::string> &s, uint32_t fallback) {
    if (!s || (s->size() != 7 && s->size() != 9) || (*s)[0] != '#')
        return lv_color_hex(fallback);
    const auto rgb = s->substr(1, 6);
    char *end = nullptr;
    const auto value = strtoul(rgb.c_str(), &end, 16);
    return end && !*end ? lv_color_hex(value) : lv_color_hex(fallback);
}

lv_opa_t alpha(const std::optional<std::string> &value, lv_opa_t opacity) {
    if (!value || value->size() != 9 || (*value)[0] != '#')
        return opacity;
    const auto hex = value->substr(7, 2);
    char *end = nullptr;
    auto channel = strtoul(hex.c_str(), &end, 16);
    return end && !*end ? lv_opa_t(unsigned(opacity) * channel / 255) : opacity;
}
lv_area_t area(const Rect &r) {
    return {int32_t(std::floor(r.x)), int32_t(std::floor(r.y)), int32_t(std::ceil(r.x + r.width)) - 1,
            int32_t(std::ceil(r.y + r.height)) - 1};
}
void rectangle(lv_layer_t *layer, lv_area_t bounds, lv_color_t fill, lv_opa_t opacity, int radius = 0,
               lv_color_t border = lv_color_black(), int width = 0, lv_opa_t border_opacity = LV_OPA_COVER) {
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = fill;
    d.bg_opa = opacity;
    d.radius = radius;
    d.border_color = border;
    d.border_width = width;
    d.border_opa = width ? border_opacity : LV_OPA_TRANSP;
    lv_draw_rect(layer, &d, &bounds);
}
void label(lv_layer_t *layer, lv_area_t bounds, const std::string &text, lv_color_t c, lv_opa_t opacity = LV_OPA_COVER,
           const lv_font_t *font = LV_FONT_DEFAULT, int32_t line_space = 0) {
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.text = text.c_str();
    d.font = font;
    d.color = c;
    d.opa = opacity;
    d.line_space = line_space;
    d.text_local = 1;
    lv_draw_label(layer, &d, &bounds);
}
std::string value_text(const RenderNode &n) {
    if (n.text)
        return *n.text;
    if (n.interaction.unknown)
        return "Unknown";
    if (!n.value)
        return {};
    if (auto p = std::get_if<std::string>(&n.value->data))
        return *p;
    if (auto p = std::get_if<double>(&n.value->data)) {
        char buf[48];
        snprintf(buf, sizeof(buf), "%.8g", *p);
        return buf;
    }
    if (auto p = std::get_if<bool>(&n.value->data))
        return *p ? "On" : "Off";
    return {};
}
double fraction(const RenderNode &n) {
    if (!n.value)
        return 0;
    auto p = std::get_if<double>(&n.value->data);
    const double low = n.min.value_or(0), high = n.max.value_or(1);
    return p && std::isfinite(*p) && high > low ? std::clamp((*p - low) / (high - low), 0.0, 1.0) : 0;
}
} // namespace
void Renderer::draw(lv_event_t *e) try {
    static_cast<Renderer *>(lv_event_get_user_data(e))->paint(lv_event_get_layer(e));
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
} catch (const std::length_error &) {
    AllocationBoundary::failed();
}
void Renderer::paint(lv_layer_t *layer) {
    const lv_area_t original = layer->_clip_area;
    ScopeExit restore_clip([&] { layer->_clip_area = original; });
    // Clip every horizontal run to the physical circle, preserving core geometry.
    // The viewport stays 360x360; no global scaling hides layout defects.
    auto render = [&] {
        for (const auto &n : frame_.nodes)
            paint_node(layer, n);
        if (dialog_ || editor_) {
            rectangle(layer, area({35, 40, 290, 290}), lv_color_hex(0x15191f), LV_OPA_COVER, 8, lv_color_hex(0xd0d8e0),
                      2);
            label(layer, area({58, 52, 244, 58}), dialog_ ? dialog_->text : "Edit value", lv_color_hex(0xf0f4f8));
            if (editor_ || (dialog_ && dialog_->input)) {
                const auto draft = (editor_ ? editor_->draft : dialog_text_) + composition_text_;
                label(layer, area({62, 116, 236, 28}), text_tail(draft, 24) + "|", lv_color_hex(0xf0f4f8));
            }
            if (keyboard_visible_)
                paint_keyboard(layer);
            if (dialog_)
                for (size_t i = dialog_selection_ > 3 ? dialog_selection_ - 3 : 0, first = i;
                     i < dialog_->choices.size() && i < first + 4; ++i) {
                    auto choice = area({100, 258 + double(i - first) * 18, 160, 18});
                    if (!keyboard_visible_ && i == dialog_selection_)
                        rectangle(layer, choice, lv_color_hex(0x2c4664), LV_OPA_COVER, 2, lv_color_hex(0xffffff), 1);
                    label(layer, choice, dialog_->choices[i].label, lv_color_hex(0xf0f4f8));
                }
        }
        if (recovery_visible_)
            for (size_t i = 0; i < recovery_choices_.size(); ++i) {
                auto bounds = area({80, 216 + double(i) * 28, 200, 26});
                rectangle(layer, bounds, lv_color_hex(0x263446), LV_OPA_COVER, 3,
                          lv_color_hex(i == recovery_selection_ ? 0xffffff : 0x68798b),
                          i == recovery_selection_ ? 2 : 1);
                label(layer, bounds, recovery_choices_[i].first, lv_color_hex(0xe9eef4));
            }
    };
    render();
    if (frame_.viewport.shape == Viewport::Shape::round) {
        // Render each node once, then mask the two exterior runs per dirty row.
        // This avoids multiplying every canvas/image draw by display height.
        const double radius = board_.profile().width / 2.0;
        for (int y = original.y1; y <= original.y2; ++y) {
            const double dy = y + 0.5 - radius;
            const double half = std::abs(dy) < radius ? std::sqrt(radius * radius - dy * dy) : 0;
            const int left = int(std::ceil(radius - half)), right = int(std::floor(radius + half - 1));
            if (original.x1 < left)
                rectangle(layer, {original.x1, y, std::min<int32_t>(original.x2, left - 1), y}, lv_color_black(),
                          LV_OPA_COVER);
            if (original.x2 > right)
                rectangle(layer, {std::max<int32_t>(original.x1, right + 1), y, original.x2, y}, lv_color_black(),
                          LV_OPA_COVER);
        }
    }
    layer->_clip_area = original;
}
void Renderer::paint_node(lv_layer_t *layer, const RenderNode &n) {
    auto clip = area(n.clip);
    lv_area_t clipped;
    const auto saved = layer->_clip_area;
    if (!lv_area_intersect(&clipped, &saved, &clip))
        return;
    layer->_clip_area = clipped;
    const auto bounds = area(n.bounds);
    const auto fg = color(n.style.foreground, 0xe9eef4), bg = color(n.style.background, 0x101419),
               border = color(n.style.border_color, 0x7b8794);
    const lv_opa_t opacity = static_cast<lv_opa_t>(
        255 * std::clamp(n.style.opacity.value_or(1.0) *
                             (n.interaction.enabled
                                  ? 1.0
                                  : (frame_.theme_tokens ? frame_.theme_tokens->states.disabled_opacity : 0.5)),
                         0.0, 1.0));
    const auto foreground_opacity = alpha(n.style.foreground, opacity),
               background_opacity = alpha(n.style.background, opacity);
    const auto text = value_text(n);
    const auto face =
        font(n.style.text_role.value_or("body"), frame_.theme_tokens ? frame_.theme_tokens->id : std::string{});
    const auto spacing =
        line_spacing(n.style.text_role.value_or("body"), frame_.theme_tokens ? frame_.theme_tokens->id : std::string{});
    if (n.style.background || n.kind == PrimitiveKind::button || n.kind == PrimitiveKind::number_input ||
        n.kind == PrimitiveKind::text_input)
        rectangle(layer, bounds, bg, background_opacity, n.style.radius.value_or(0), border,
                  n.style.border_width.value_or(0), alpha(n.style.border_color, opacity));
    switch (n.kind) {
    case PrimitiveKind::container:
        break;
    case PrimitiveKind::text:
    case PrimitiveKind::value:
    case PrimitiveKind::button:
        label(layer, bounds, text, fg, foreground_opacity, face, spacing);
        break;
    case PrimitiveKind::number_input:
    case PrimitiveKind::text_input:
        label(layer, bounds, text.empty() ? n.placeholder.value_or("") : text, fg, foreground_opacity, face, spacing);
        break;
    case PrimitiveKind::list: {
        const double row_height = face->line_height + 6;
        for (size_t i = 0; i < n.list_items.size(); ++i) {
            const auto &item = n.list_items[i];
            auto row = area({n.bounds.x, n.bounds.y + i * row_height, n.bounds.width, row_height});
            if (row.y1 > bounds.y2)
                break;
            if (n.selected_key && *n.selected_key == item.key)
                rectangle(layer, row, bg, opacity, 2, fg, 1);
            label(layer, row, (n.selected_key && *n.selected_key == item.key ? "> " : "  ") + item.text, fg,
                  foreground_opacity, face, spacing);
        }
        break;
    }

    case PrimitiveKind::image:
    case PrimitiveKind::icon: {
        auto asset = n.asset ? assets_.find(*n.asset) : nullptr;
        if (asset) {
            lv_draw_image_dsc_t image;
            lv_draw_image_dsc_init(&image);
            image.src = &asset->image;
            image.opa = opacity;
            image.scale_x = std::max<int32_t>(1, int32_t(n.bounds.width * 256 / asset->image.header.w));
            image.scale_y = std::max<int32_t>(1, int32_t(n.bounds.height * 256 / asset->image.header.h));
            lv_draw_image(layer, &image, &bounds);
        } else {
            rectangle(layer, bounds, bg, opacity, 0, border, 1);
            label(layer, bounds, "Image unavailable", fg, opacity);
        }
        break;
    }
    case PrimitiveKind::progress: {
        rectangle(layer, bounds, bg, opacity, 3, border, 1);
        auto fill = bounds;
        fill.x2 = fill.x1 + int32_t(n.bounds.width * (n.interaction.unknown ? 0.25 : fraction(n))) - 1;
        if (fill.x2 >= fill.x1)
            rectangle(layer, fill, fg, opacity, 3);
        if (n.interaction.unknown)
            label(layer, bounds, "Unknown", fg, opacity);
        break;
    }
    case PrimitiveKind::toggle: {
        bool checked = false;
        if (n.value)
            if (auto v = std::get_if<bool>(&n.value->data))
                checked = *v;
        auto box = bounds;
        box.x2 = std::min(box.x2, box.x1 + 20);
        box.y2 = std::min(box.y2, box.y1 + 20);
        rectangle(layer, box, checked ? fg : bg, opacity, 2, border, 2);
        if (checked)
            label(layer, box, "+", bg, opacity);
        auto caption = bounds;
        caption.x1 += 26;
        label(layer, caption, text.empty() ? (checked ? "On" : "Off") : text, fg, opacity);
        break;
    }
    case PrimitiveKind::canvas: {
        for (const auto &primitive : n.draw) {
            lv_area_t draw_bounds =
                area({n.bounds.x + primitive.x, n.bounds.y + primitive.y, primitive.width, primitive.height});
            const auto c = color(primitive.color, 0xe9eef4);
            const auto draw_opacity = alpha(primitive.color, opacity);
            switch (primitive.kind) {
            case DrawPrimitive::Kind::rect:
            case DrawPrimitive::Kind::rounded_rect:
                rectangle(layer, draw_bounds, c, draw_opacity,
                          primitive.kind == DrawPrimitive::Kind::rounded_rect ? primitive.radius : 0);
                break;
            case DrawPrimitive::Kind::circle:
                draw_bounds =
                    area({n.bounds.x + primitive.x - primitive.radius, n.bounds.y + primitive.y - primitive.radius,
                          primitive.radius * 2, primitive.radius * 2});
                rectangle(layer, draw_bounds, c, draw_opacity, LV_RADIUS_CIRCLE);
                break;
            case DrawPrimitive::Kind::arc: {
                lv_draw_arc_dsc_t arc;
                lv_draw_arc_dsc_init(&arc);
                arc.color = c;
                arc.opa = draw_opacity;
                arc.width = std::max(1, int(primitive.width));
                arc.center = {int32_t(n.bounds.x + primitive.x), int32_t(n.bounds.y + primitive.y)};
                arc.radius = primitive.radius;
                arc.start_angle = primitive.start_angle;
                arc.end_angle = primitive.end_angle;
                lv_draw_arc(layer, &arc);
                break;
            }
            case DrawPrimitive::Kind::line:
            case DrawPrimitive::Kind::polyline: {
                for (size_t i = 1; i < primitive.points.size(); ++i) {
                    lv_draw_line_dsc_t line;
                    lv_draw_line_dsc_init(&line);
                    line.color = c;
                    line.opa = draw_opacity;
                    line.width = std::max(1, int(primitive.width));
                    line.p1 = {lv_value_precise_t(n.bounds.x + primitive.points[i - 1].x),
                               lv_value_precise_t(n.bounds.y + primitive.points[i - 1].y)};
                    line.p2 = {lv_value_precise_t(n.bounds.x + primitive.points[i].x),
                               lv_value_precise_t(n.bounds.y + primitive.points[i].y)};
                    lv_draw_line(layer, &line);
                }
                break;
            }
            case DrawPrimitive::Kind::text: {
                auto face = font(primitive.text_role, frame_.theme_tokens ? frame_.theme_tokens->id : std::string{});
                draw_bounds =
                    area({n.bounds.x + primitive.x, n.bounds.y + primitive.y,
                          std::max(0.0, n.bounds.width - primitive.x), std::max(0.0, n.bounds.height - primitive.y)});
                label(layer, draw_bounds, primitive.text, c, draw_opacity, face,
                      line_spacing(primitive.text_role, frame_.theme_tokens ? frame_.theme_tokens->id : std::string{}));
                break;
            }
            case DrawPrimitive::Kind::image: {
                AssetReference ref{package_revision_, primitive.asset};
                auto asset = assets_.find(ref);
                if (asset) {
                    lv_draw_image_dsc_t image;
                    lv_draw_image_dsc_init(&image);
                    image.src = &asset->image;
                    image.opa = draw_opacity;
                    image.scale_x = std::max<int32_t>(1, int32_t(primitive.width * 256 / asset->image.header.w));
                    image.scale_y = std::max<int32_t>(1, int32_t(primitive.height * 256 / asset->image.header.h));
                    lv_draw_image(layer, &image, &draw_bounds);
                } else
                    label(layer, draw_bounds, "Image unavailable", c, opacity);
                break;
            }
            }
        }
        break;
    }
    }
    if (n.interaction.focused)
        rectangle(layer, bounds, bg, LV_OPA_TRANSP, 2,
                  frame_.theme_tokens ? color(frame_.theme_tokens->focus.color, 0x69adff) : fg,
                  frame_.theme_tokens ? frame_.theme_tokens->focus.width : 2);
    if (n.interaction.busy)
        label(layer, bounds, (frame_.theme_tokens ? frame_.theme_tokens->states.busy_label : "Busy") + " " + text, fg,
              opacity);
    if (n.interaction.error_reason)
        label(layer, bounds, *n.interaction.error_reason, lv_color_hex(0xff8594), opacity);
    if (n.interaction.disabled_reason)
        diagnostics_.record("disabled_node", {"disabled", *n.interaction.disabled_reason});
    layer->_clip_area = saved;
}
const lv_font_t *Renderer::font(const std::string &role, const std::string &theme) const {
    double size = 14;
    auto tokens = font_themes_.find(theme);
    if (tokens != font_themes_.end()) {
        auto style = tokens->second.text.find(role);
        if (style == tokens->second.text.end())
            style = tokens->second.text.find("body");
        if (style != tokens->second.text.end())
            size = style->second.size;
    }
    // A declared, finite font subset; layout measures the actual selected face.
    if (size >= 24)
        return &lv_font_montserrat_28;
    if (size >= 17)
        return &lv_font_montserrat_20;
    return &lv_font_montserrat_14;
}
int32_t Renderer::line_spacing(const std::string &role, const std::string &theme) const {
    double ratio = 1;
    auto tokens = font_themes_.find(theme);
    if (tokens != font_themes_.end()) {
        auto text = tokens->second.text.find(role);
        if (text == tokens->second.text.end())
            text = tokens->second.text.find("body");
        if (text != tokens->second.text.end())
            ratio = text->second.line_height;
    }
    if (!std::isfinite(ratio))
        ratio = 1;
    return int32_t(std::round(font(role, theme)->line_height * (std::clamp(ratio, 0.5, 4.0) - 1)));
}
Result<TextMetrics> Renderer::measure_text(const TextMeasureRequest &request) {
    if (request.text.size() > 16384 || !std::isfinite(request.max_width) || request.max_width < 0)
        return Result<TextMetrics>::failure(sc_error("resource_limit", "Text measurement bound"));
    const auto face = font(request.text_role, request.theme_id);
    lv_point_t size{};
    lv_text_get_size(&size, request.text.c_str(), face, 0, line_spacing(request.text_role, request.theme_id),
                     request.max_width ? std::min<double>(request.max_width, 32767) : 32767, LV_TEXT_FLAG_NONE);
    return Result<TextMetrics>::success({double(size.x), double(size.y), double(face->line_height - face->base_line)});
}
Result<AssetMetrics> Renderer::measure_asset(const AssetReference &reference) {
    auto entry = assets_.find(reference);
    if (!entry)
        return Result<AssetMetrics>::success({32, 32});
    return Result<AssetMetrics>::success({double(entry->image.header.w), double(entry->image.header.h)});
}
} // namespace smoothie_control::platform
