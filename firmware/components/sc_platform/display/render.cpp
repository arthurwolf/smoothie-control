#include "alarm_overlay.hpp"
#include "sc_platform/renderer.hpp"
#include "sc_platform/recovery_geometry.hpp"
#include "sc_platform/screen_edit_dialog_geometry.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/sd_fonts.hpp"
#include <src/misc/lv_area_private.h>
#include <cmath>
#include <cstdlib>
#include <unordered_map>
namespace smoothie_control::platform {
namespace {
using palette::Rgba;
namespace shared = text_layout;

std::string text_tail(const std::string &text, size_t bytes) {
    size_t start = text.size() > bytes ? text.size() - bytes : 0;
    while (start < text.size() && (static_cast<unsigned char>(text[start]) & 0xc0) == 0x80)
        ++start;
    return text.substr(start);
}
lv_color_t lv(const Rgba &c) {
    return lv_color_hex(c.packed());
}
// Alpha byte of a resolved colour folded into a node or draw opacity.
lv_opa_t opa(const std::optional<Rgba> &c, lv_opa_t opacity) {
    return palette::combined_alpha(c, opacity);
}
int32_t pixels(double value, double low = 0, double high = 1e6) {
    return std::isfinite(value) ? int32_t(std::lround(std::clamp(value, low, high))) : int32_t(low);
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
    d.border_opa = width ? border_opacity : lv_opa_t(LV_OPA_TRANSP);
    lv_draw_rect(layer, &d, &bounds);
}
// LVGL's own label layout: single style, wraps at the area width. Used for every text that did not author
// `wrap` or `max_lines` (section 10.2 "legacy"), and for single-line chrome such as input fields.
void label(lv_layer_t *layer, lv_area_t bounds, const std::string &text, lv_color_t c, lv_opa_t opacity = LV_OPA_COVER,
           const lv_font_t *font = sd_fonts::face(14), int32_t line_space = 0, bool centered = false,
           lv_text_align_t align = LV_TEXT_ALIGN_AUTO, int32_t letter_space = 0) {
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.text = text.c_str();
    d.font = font;
    d.color = c;
    d.opa = opacity;
    d.line_space = line_space;
    d.letter_space = letter_space;
    d.align = align;
    if (centered) {
        lv_point_t measured{};
        lv_text_get_size(&measured, text.c_str(), font, letter_space, line_space, std::max<int32_t>(1, bounds.x2 - bounds.x1 + 1),
                         LV_TEXT_FLAG_NONE);
        const int32_t height = bounds.y2 - bounds.y1 + 1;
        bounds.y1 += std::max<int32_t>(0, (height - measured.y) / 2);
    }
    d.text_local = 1;
    lv_draw_label(layer, &d, &bounds);
}

void rotated_caption(lv_layer_t *layer, const lv_area_t &bounds, const std::string &text,
                     lv_color_t color, lv_opa_t opacity, const lv_font_t *font, int degrees) {
    const auto width = lv_area_get_width(&bounds);
    const auto height = lv_area_get_height(&bounds);
    const auto x = bounds.x1 + (width - height) / 2;
    const auto y = bounds.y1 + (height - width) / 2;
    const lv_area_t source{x, y, x + height - 1, y + width - 1};
    auto *caption_layer = lv_draw_layer_create(layer, LV_COLOR_FORMAT_ARGB8888, &source);
    if (!caption_layer) return;

    lv_draw_label_dsc_t caption;
    lv_draw_label_dsc_init(&caption);
    caption.text = text.c_str();
    caption.text_local = 1;
    caption.font = font;
    caption.color = color;
    caption.opa = opacity;
    caption.align = LV_TEXT_ALIGN_CENTER;
    caption.flag = LV_TEXT_FLAG_EXPAND;
    auto caption_bounds = source;
    caption_bounds.y1 += std::max<int32_t>(0, (width - font->line_height) / 2);
    lv_draw_label(caption_layer, &caption, &caption_bounds);

    lv_draw_image_dsc_t image;
    lv_draw_image_dsc_init(&image);
    image.src = caption_layer;
    image.rotation = degrees < 0 ? 2700 : 900;
    image.pivot = {height / 2, width / 2};
    lv_draw_layer(layer, &image, &source);
}

using dirty_bands::Box;
using Align = TextPlan::Align;
Box box_of(const lv_area_t &a) {
    return {a.x1, a.y1, a.x2, a.y2};
}

// ---- Text layout (section 10.2 / 10.13) -------------------------------------------------------------------
struct TextSpec {
    bool shared = false; // `wrap` or `max_lines` authored: the shared breaker measures and paints
    shared::Options options;
    std::optional<Align> authored;
    Align fallback = Align::start; // buttons centre their caption unless `text_align` says otherwise
    int32_t tracking = 0; // theme letter spacing in px
    Align effective() const { return authored.value_or(fallback); }
};
// Capitals for ASCII and the Latin-1 letters of UTF-8 text (theme `uppercase`); other scripts are left as they are.
std::string upper(std::string text) {
    for (size_t i = 0; i < text.size(); ++i) {
        const auto byte = static_cast<unsigned char>(text[i]);
        if (byte >= 'a' && byte <= 'z') {
            text[i] = char(byte - 32);
        } else if (byte == 0xc3 && i + 1 < text.size()) {
            const auto next = static_cast<unsigned char>(text[++i]);
            if (next >= 0xa0 && next <= 0xbe && next != 0xb7)
                text[i] = char(next - 0x20);
        }
    }
    return text;
}
shared::Wrap wrap_of(const std::optional<std::string> &value) {
    if (value && *value == "none")
        return shared::Wrap::none;
    if (value && (*value == "char" || *value == "character"))
        return shared::Wrap::character;
    return shared::Wrap::word;
}
size_t lines_of(const std::optional<size_t> &value) {
    return value ? std::min<size_t>(*value, 1024) : 0;
}
TextSpec spec_of(const RenderNode &n, Align fallback) {
    TextSpec spec;
    spec.shared = n.text_wrap || n.text_max_lines;
    spec.options.wrap = wrap_of(n.text_wrap);
    spec.options.max_lines = lines_of(n.text_max_lines);
    spec.options.ellipsis = n.text_overflow && *n.text_overflow == "ellipsis";
    spec.fallback = fallback;
    if (n.text_align)
        spec.authored = *n.text_align == "center" ? Align::center : *n.text_align == "end" ? Align::end : Align::start;
    return spec;
}
// Glyph advances of one face, including the kerning pair with the next scalar: exactly what lv_draw_label steps by.
struct Advance {
    const lv_font_t *face;
    int32_t tracking = 0;
    double operator()(uint32_t scalar, uint32_t next) const {
        return double(lv_font_get_glyph_width(face, scalar, next)) + tracking;
    }
};
struct BlockMetrics {
    double width = 0, height = 0, lines = 1, pitch = 0;
};
BlockMetrics measure_block(const std::string &text, const TextSpec &spec, const lv_font_t *face, int32_t spacing,
                           double max_width) {
    BlockMetrics m;
    m.pitch = double(face->line_height) + spacing;
    if (!spec.shared) {
        lv_point_t size{};
        lv_text_get_size(&size, text.c_str(), face, spec.tracking, spacing, max_width ? std::min<double>(max_width, 32767) : 32767,
                         LV_TEXT_FLAG_NONE);
        m.width = size.x;
        m.height = size.y;
        return m;
    }
    auto options = spec.options;
    options.max_width = max_width;
    const auto result = shared::layout(text, options, Advance{face, spec.tracking}, [](const shared::Line &) {});
    // A single scalar wider than the box still takes a line of its own; the box width is the cap otherwise.
    m.width = max_width > 0 && options.wrap != shared::Wrap::none ? std::min(result.width, max_width) : result.width;
    m.height = double(result.kept) * m.pitch;
    m.lines = double(result.total);
    return m;
}
struct FittedFace {
    const lv_font_t *face;
    int32_t spacing;
};
// Round-screen chord widths can be narrower than a theme's title role. Keep
// authored titles on one line by choosing the largest available face that fits.
FittedFace fit_title_face(const std::string &text, const lv_font_t *face, int32_t spacing, int32_t width,
                          int32_t height, int32_t tracking) {
    const auto fits = [&](const lv_font_t *candidate, int32_t candidate_spacing) {
        lv_point_t measured{};
        lv_text_get_size(&measured, text.c_str(), candidate, tracking, candidate_spacing, 32767, LV_TEXT_FLAG_NONE);
        return measured.x <= width && measured.y <= height;
    };
    if (fits(face, spacing))
        return {face, spacing};

    const double line_ratio = std::clamp(double(face->line_height + spacing) / std::max<int32_t>(1, face->line_height),
                                         0.5, 4.0);
    constexpr double sizes[] = {32, 28, 24, 22, 20, 18, 16, 14, 12};
    for (const double size : sizes) {
        const auto *candidate = sd_fonts::face(size);
        if (candidate == face || candidate->line_height >= face->line_height)
            continue;
        const int32_t candidate_spacing = int32_t(std::round(candidate->line_height * (line_ratio - 1.0)));
        if (fits(candidate, candidate_spacing))
            return {candidate, candidate_spacing};
    }
    return {face, spacing};
}
// Where a run of the shared breaker sits: lines wider than the box start at its edge.
lv_area_t run_area(const TextPlan &plan, const TextLine &line, int32_t y, const lv_font_t *face) {
    const int32_t slack = std::max<int32_t>(0, plan.box.x2 - plan.box.x1 + 1 - line.width);
    const int32_t x = plan.box.x1 + (plan.align == Align::center ? slack / 2 : plan.align == Align::end ? slack : 0);
    return {x, y, x + line.width + 2, y + face->line_height - 1};
}
void draw_single_line(lv_layer_t *layer, lv_area_t line, const std::string &text, lv_color_t c, lv_opa_t opacity,
                      const lv_font_t *face, int32_t letter_space) {
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.text = text.c_str();
    d.font = face;
    d.color = c;
    d.opa = opacity;
    d.align = LV_TEXT_ALIGN_LEFT;
    d.letter_space = letter_space;
    d.flag = LV_TEXT_FLAG_EXPAND; // the breaker already fitted this line; LVGL must not wrap it again
    d.text_local = 1;
    lv_draw_label(layer, &d, &line);
}
// Decides where `text` goes in `box`: the shared breaker for nodes that authored wrap/max_lines, LVGL's own label
// otherwise. The layouts are memoised across frames; a screen rebuild mostly lays out the same captions again.
TextPlan plan_text(TextLayoutCache &cache, lv_area_t box, const std::string &text, const TextSpec &spec,
                   const lv_font_t *face, int32_t spacing, bool center_vertically) {
    TextPlan plan;
    const int32_t box_width = box.x2 - box.x1 + 1, box_height = box.y2 - box.y1 + 1;
    if (box_width <= 0 || box_height <= 0)
        return plan;
    plan.align = spec.effective();
    plan.box = box;
    plan.tracking = spec.tracking;
    TextLayoutKey key{text, face, spacing, box_width, 0, 0, 0, false, spec.tracking};
    if (!spec.shared || text.size() > 16384) {
        plan.mode = TextPlan::Mode::legacy;
        plan.authored = spec.authored.has_value();
        plan.layout = cache.get(std::move(key), [&] {
            lv_point_t measured{};
            lv_text_get_size(&measured, text.c_str(), face, spec.tracking, spacing, box_width, LV_TEXT_FLAG_NONE);
            TextLayout layout;
            layout.width = measured.x;
            layout.height = measured.y;
            return layout;
        });
        if (center_vertically)
            plan.box.y1 += std::max<int32_t>(0, (box_height - plan.layout->height) / 2);
        return plan;
    }
    plan.mode = TextPlan::Mode::runs;
    auto options = spec.options;
    options.max_width = box_width;
    const int32_t pitch = face->line_height + spacing;
    // Lines past the bottom edge are clipped by the node clip anyway; do not keep what cannot show.
    const size_t visible = size_t((box_height + pitch - 1) / pitch);
    key.max_lines = options.max_lines;
    key.visible = visible;
    key.wrap = uint8_t(options.wrap);
    key.ellipsis = options.ellipsis;
    plan.layout = cache.get(std::move(key), [&] {
        TextLayout layout;
        size_t index = 0;
        const auto counted = shared::layout(text, options, Advance{face, spec.tracking}, [&](const shared::Line &line) {
            if (index++ >= visible)
                return;
            std::string piece;
            shared::append_line_text(piece, text, line);
            layout.lines.push_back({std::move(piece), int32_t(std::ceil(line.width))});
        });
        layout.kept = counted.kept;
        return layout;
    });
    const int32_t block = int32_t(plan.layout->kept) * face->line_height + int32_t(plan.layout->kept - 1) * spacing;
    plan.first_y = box.y1 + (center_vertically && block < box_height ? (box_height - block) / 2 : 0);
    return plan;
}
void paint_text(lv_layer_t *layer, const TextPlan &plan, const std::string &text, lv_color_t c, lv_opa_t opacity,
                const lv_font_t *face, int32_t spacing) {
    if (plan.mode == TextPlan::Mode::legacy) {
        label(layer, plan.box, text, c, opacity, face, spacing, false,
              plan.align == Align::center ? LV_TEXT_ALIGN_CENTER
              : plan.align == Align::end  ? LV_TEXT_ALIGN_RIGHT
                                          : LV_TEXT_ALIGN_LEFT,
              plan.tracking);
        return;
    }
    if (plan.mode != TextPlan::Mode::runs)
        return;
    int32_t y = plan.first_y;
    for (const auto &line : plan.layout->lines) {
        draw_single_line(layer, run_area(plan, line, y, face), line.text, c, opacity, face, plan.tracking);
        y += face->line_height + spacing;
    }
}
// Every pixel the text can reach, including glyphs that overhang their advance (italic and kerned shapes bleed a
// quarter of a line outward).
Box text_ink(const TextPlan &plan, const lv_font_t *face, int32_t spacing) {
    Box ink;
    if (plan.mode == TextPlan::Mode::legacy) {
        // An unbreakable word wider than the box overflows it on either side, depending on alignment.
        const int32_t overflow = std::max<int32_t>(0, plan.layout->width - (plan.box.x2 - plan.box.x1 + 1));
        ink = {plan.box.x1 - overflow, plan.box.y1, plan.box.x2 + overflow, plan.box.y1 + plan.layout->height - 1};
    } else if (plan.mode == TextPlan::Mode::runs) {
        int32_t y = plan.first_y;
        for (const auto &line : plan.layout->lines) {
            ink = dirty_bands::merged(ink, box_of(run_area(plan, line, y, face)));
            y += face->line_height + spacing;
        }
    }
    return dirty_bands::grown(ink, face->line_height / 4 + 1);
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
bool checked_of(const RenderNode &n) {
    if (n.value)
        if (auto v = std::get_if<bool>(&n.value->data))
            return *v;
    return false;
}
const std::string &toggle_caption(const std::string &text, bool checked) {
    static const std::string on{"On"}, off{"Off"};
    return text.empty() ? (checked ? on : off) : text;
}
// Resolved against the theme once per presented frame (plan_node); the painter reads them for every repaint strip.
NodeColors resolve_colors(const RenderNode &n, const palette::Palette &pal) {
    NodeColors c;
    c.background = pal.resolve(n.style.background);
    c.border = pal.resolve(n.style.border_color);
    // Every colour of a node comes from the core-resolved style, else from the active theme's tokens (section 6
    // fallback chains); emergency colours exist only for a theme that never arrived (palette.hpp).
    const auto foreground = pal.resolve(n.style.foreground);
    c.foreground = foreground ? *foreground : pal.token_or("foreground", palette::Emergency::foreground);
    c.edge = c.border ? *c.border : pal.token_or("border", c.foreground);
    c.opacity = palette::node_opacity(n);
    const bool has_fill = c.background && opa(c.background, c.opacity) > LV_OPA_TRANSP;
    // Fill of a control's own part (progress track, toggle box, list row) when the node has no visible surface.
    c.part = has_fill ? *c.background : pal.token_or("raised", palette::Emergency::raised);
    c.accent = pal.token_or("accent", c.foreground);
    return c;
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
    DebugSpan debug_paint("paint");
    const lv_area_t original = layer->_clip_area;
#if CONFIG_SC_BOARD_WS_349_BAR
    if (original.y2 < unchanged_rows_ && previous_pixels_.data) {
        lv_draw_image_dsc_t image;
        lv_draw_image_dsc_init(&image);
        image.src = &previous_pixels_;
        const lv_area_t screen{0, 0, int(previous_pixels_.header.w)-1, int(previous_pixels_.header.h)-1};
        lv_draw_image(layer, &image, &screen);
        return;
    }
#endif
    ScopeExit restore_clip([&] { layer->_clip_area = original; });
    // Preview is a paint-only override. Keep the live frame and its input ownership intact.
    const bool alarm = alarm_overlay_visible();
    const bool preview_active = !alarm && dialog_ && bool(screen_edit_preview_);
    auto toggle_preview = [&] {
        if (!preview_active) return;
        std::swap(frame_, screen_edit_preview_);
        plan_.swap(preview_plan_);
        std::swap(plan_epoch_, preview_epoch_);
        std::swap(plan_fonts_, preview_fonts_);
    };
    toggle_preview();
    ScopeExit restore_live([&] { toggle_preview(); });
    // Clip every horizontal run to the physical circle, preserving core geometry.
    // The viewport stays 360x360; no global scaling hides layout defects.
    if (!plan_current())
        plan_frame();
    auto render = [&] {
        // The editor fills the viewport opaquely before drawing its controls.
        const bool editing = !alarm && paint_editor(layer);
        if (!editing) {
            paint_backdrop(layer);
            for (size_t i = 0; i < frame_->nodes.size(); ++i)
                if (!plan_[i].paint_with_owner)
                    paint_node(layer, frame_->nodes[i], plan_[i]);
        }
        if (!alarm && !editing && dialog_) {
            const auto ink = chrome();
            const auto geometry = dialog_geometry();
            rectangle(layer, area(geometry.panel), lv(ink.panel), LV_OPA_COVER, 8, lv(ink.panel_border), 2);
            const auto theme = frame_->theme_tokens ? frame_->theme_tokens->id : std::string{};
            auto description = area(geometry.description);
            const double scroll_limit = geometry.description_scroll_limit();
            if (screen_edit_review_visible()) {
                label(layer, description, dialog_->text, lv(ink.text));
            } else {
                const auto original_clip = layer->_clip_area;
                lv_area_t clipped;
                if (lv_area_intersect(&clipped, &original_clip, &description)) {
                    layer->_clip_area = clipped;
                    const auto offset = std::clamp(dialog_description_offset_, 0.0, scroll_limit);
                    description.y1 -= int32_t(std::lround(offset));
                    description.y2 = std::max(description.y2,
                        description.y1 + int32_t(std::ceil(geometry.description_content_height)) - 1);
                    const auto role = dialog_description_role();
                    label(layer, description, dialog_->text, lv(ink.text), LV_OPA_COVER,
                          font(role, theme), line_spacing(role, theme));
                    layer->_clip_area = original_clip;
                }
                if (scroll_limit > 0) {
                    const auto &viewport = geometry.description;
                    const double track_x = viewport.x + viewport.width + 2;
                    const double thumb_height = std::min(viewport.height,
                        std::max(8.0, viewport.height * viewport.height / geometry.description_content_height));
                    const double proportion = std::clamp(dialog_description_offset_ / scroll_limit, 0.0, 1.0);
                    rectangle(layer, area({track_x, viewport.y, 3, viewport.height}),
                              lv(ink.panel_border), LV_OPA_COVER, 1);
                    rectangle(layer, area({track_x, viewport.y + proportion * (viewport.height - thumb_height), 3, thumb_height}),
                              lv(dialog_description_reading_ ? ink.selected_fill : ink.text), LV_OPA_COVER, 1);
                    if (dialog_focus_ == DialogFocus::description)
                        rectangle(layer, area({viewport.x - 2, viewport.y - 2, viewport.width + 9, viewport.height + 4}),
                                  lv(ink.panel), LV_OPA_TRANSP, 3, lv(ink.selected_border), 1);
                }
            }
            if (dialog_->input) {
                const auto input = area(geometry.input);
                const bool selected = dialog_focus_ == DialogFocus::input;
                if (selected)
                    rectangle(layer, input, lv(ink.selected_fill), LV_OPA_COVER, 2, lv(ink.selected_border), 1);
                label(layer, input, text_tail(dialog_text_, 24) + "|", lv(selected ? ink.selected_text : ink.text));
            }
            if (dialog_)
                for (size_t i = dialog_selection_ > 3 ? dialog_selection_ - 3 : 0, first = i;
                     i < dialog_->choices.size() && i < first + 4; ++i) {
                    auto choice = area(geometry.choice(i - first));
                    const bool selected = dialog_focus_ == DialogFocus::choice && i == dialog_selection_;
                    if (selected)
                        rectangle(layer, choice, lv(ink.selected_fill), LV_OPA_COVER, 2, lv(ink.selected_border), 1);
                    label(layer, choice, dialog_->choices[i].label, lv(selected ? ink.selected_text : ink.text));
                }
        }
        if (!alarm && recovery_list_) {
            paint_recovery_list(layer);
        } else if (!alarm && recovery_visible_) {
            const auto ink = chrome();
            const auto geometry =
                recovery_geometry(board_.profile().width, board_.profile().height, !recovery_choices_.empty());
            if (recovery_scroll_limit_ > 0) {
                const bool selected = recovery_reading_ || recovery_selection_ == recovery_choices_.size();
                if (selected)
                    rectangle(layer, area(geometry.text), lv(ink.recovery_fill), LV_OPA_TRANSP, 2, lv(ink.selected_border), 1);
                label(layer, area(geometry.reading_hint),
                      recovery_reading_ ? (recovery_choices_.empty() ? "Next down / Back up" : "Next/Back; OK ends")
                                        : "Select to read", lv(ink.text));
            }
            for (size_t i = 0; i < recovery_choices_.size(); ++i) {
                auto bounds = area(geometry.choice(i));
                const bool selected = i == recovery_selection_;
                rectangle(layer, bounds, lv(ink.recovery_fill), LV_OPA_COVER, 3,
                          lv(selected ? ink.selected_border : ink.recovery_border), selected ? 2 : 1);
                label(layer, bounds, recovery_choices_[i].first, lv(ink.text));
            }
        }
    };
    render();
    if (frame_->viewport.shape == Viewport::Shape::round) {
        // Render each node once, then mask the two exterior runs of the dirty rows. Consecutive rows with the same
        // runs are one rectangle per side. This avoids multiplying every canvas/image draw by display height.
        // The mask is the physical bezel (unlit glass), not themed content.
        const double radius = board_.profile().width / 2.0;
        const auto mask = [&](int first, int last, int left, int right) {
            if (original.x1 < left)
                rectangle(layer, {original.x1, first, std::min<int32_t>(original.x2, left - 1), last}, lv_color_black(),
                          LV_OPA_COVER);
            if (original.x2 > right)
                rectangle(layer, {std::max<int32_t>(original.x1, right + 1), first, original.x2, last}, lv_color_black(),
                          LV_OPA_COVER);
        };
        const int diameter = board_.profile().width;
        if (round_insets_.empty()) {
            round_insets_.reserve((diameter + 1) / 2);
            for (int y = 0; y < (diameter + 1) / 2; ++y) {
                const double dy = y + 0.5 - radius;
                round_insets_.push_back(uint16_t(std::ceil(radius - std::sqrt(radius * radius - dy * dy))));
            }
        }
        int first = original.y1, run_left = 0, run_right = 0;
        for (int y = original.y1; y <= original.y2; ++y) {
            const int row = std::min(y, diameter - 1 - y);
            const int left = row < 0 ? int(std::ceil(radius)) : round_insets_[row];
            const int right = diameter - 1 - left;
            if (y > first && (left != run_left || right != run_right)) {
                mask(first, y - 1, run_left, run_right);
                first = y;
            }
            run_left = left;
            run_right = right;
        }
        if (first <= original.y2)
            mask(first, original.y2, run_left, run_right);
    }
    layer->_clip_area = original;
}
void Renderer::paint_recovery_list(lv_layer_t *layer) {
    const auto &list = *recovery_list_;
    const auto &profile = board_.profile();
    const auto geometry = recovery_list_geometry(profile.width, profile.height, profile.round_panel);
    const auto ink = chrome();
    const auto count = list.labels.size();
    label(layer, area(geometry.title), "Choose interface", lv(ink.text));
    const auto back = area(geometry.back);
    rectangle(layer, back, lv(ink.recovery_fill), LV_OPA_COVER, 3,
              lv(list.selected == count ? ink.selected_border : ink.recovery_border), list.selected == count ? 2 : 1);
    if (dirty_bands::overlaps(box_of(back), box_of(layer->_clip_area)))
        label(layer, back, "Back", lv(ink.text), LV_OPA_COVER, sd_fonts::face(14), 0, true, LV_TEXT_ALIGN_CENTER);
    const auto original_clip = layer->_clip_area;
    const auto viewport = area(geometry.list);
    lv_area_t clipped;
    if (!lv_area_intersect(&clipped, &original_clip, &viewport))
        return;
    layer->_clip_area = clipped;
    const auto first = static_cast<std::size_t>(list.scroll / geometry.row_step);
    for (std::size_t index = first; index < count; ++index) {
        const auto row = geometry.row(index, list.scroll);
        if (row.y >= geometry.list.y + geometry.list.height) break;
        if (row.y > clipped.y2 + 1) break;
        if (row.y + row.height <= clipped.y1) continue;
        const bool selected = index == list.selected;
        const auto bounds = area(row);
        rectangle(layer, bounds, lv(ink.recovery_fill), LV_OPA_COVER, 3,
                  lv(selected ? ink.selected_border : ink.recovery_border), selected ? 2 : 1);
        label(layer, area({row.x + 7, row.y, row.width - 16, row.height}), list.labels[index],
              lv(ink.text), LV_OPA_COVER, sd_fonts::face(14), 0, true);
    }
    const auto limit = geometry.scroll_limit(count);
    if (limit > 0) {
        const auto height = geometry.list.height;
        const auto thumb = std::clamp(height * height / (limit + height), std::min(height, 10.0), height);
        rectangle(layer, area({geometry.list.x + geometry.list.width - 4,
                               geometry.list.y + (height - thumb) * list.scroll / limit, 3, thumb}),
                  lv(ink.text), LV_OPA_COVER, 1, lv(ink.text), 0);
    }
    layer->_clip_area = original_clip;
}
// Theme drop shadows (CSS box-shadow meaning) under a node box, last first so the first lies on top. The engine keeps them
// only on painted boxes and gives them their own clip, since the node clip stops at the box; they are drawn even when
// the repaint strip misses the box itself. LVGL blurs `shadow_width` across the outline (half outside) where CSS blurs
// `blur` outside it, so the width is twice the blur.
// Theme `backdrop` (gradient, discs, grid), painted under every repaint strip. The gradient is drawn as bands along
// its main axis (diagonals are approximated) and a soft disc as stacked rings: no blur on this hardware.
void Renderer::paint_backdrop(lv_layer_t *layer) {
    if (!frame_->theme_tokens || !frame_->theme_tokens->backdrop)
        return;
    const auto &backdrop = *frame_->theme_tokens->backdrop;
    const auto pal = theme_palette();
    const int32_t width = pixels(frame_->viewport.width, 1, 4096), height = pixels(frame_->viewport.height, 1, 4096);
    const lv_area_t screen{0, 0, width - 1, height - 1};
    if (const auto base = pal.token("background"))
        rectangle(layer, screen, lv(*base), LV_OPA_COVER);
    if (gradient_theme_.lock() != frame_->theme_tokens) {
        gradient_stops_.clear();
        gradient_stops_.reserve(backdrop.stops.size());
        for (const auto &stop : backdrop.stops)
            if (const auto color = pal.resolve_text(stop))
                gradient_stops_.push_back(*color);
        const double radians = backdrop.angle * 3.14159265358979323846 / 180.0;
        const double dx = std::sin(radians), dy = -std::cos(radians);
        gradient_vertical_ = std::abs(dy) >= std::abs(dx);
        gradient_reversed_ = gradient_vertical_ ? dy < 0 : dx < 0;
        gradient_theme_ = frame_->theme_tokens;
    }
    const auto &stops = gradient_stops_;
    if (stops.size() > 1) {
        const bool vertical = gradient_vertical_, reversed = gradient_reversed_;
        const int32_t length = vertical ? height : width;
        constexpr int32_t band = 6;
        const auto first = std::max<int32_t>(0, vertical ? layer->_clip_area.y1 : layer->_clip_area.x1);
        const auto last = vertical ? layer->_clip_area.y2 : layer->_clip_area.x2;
        for (int32_t at = first / band * band; at < length && at <= last; at += band) {
            const lv_area_t bar = vertical ? lv_area_t{0, at, width - 1, std::min(at + band, height) - 1}
                                           : lv_area_t{at, 0, std::min(at + band, width) - 1, height - 1};
            if (!dirty_bands::overlaps(box_of(bar), box_of(layer->_clip_area)))
                continue;
            double t = std::clamp((at + band / 2.0) / length, 0.0, 1.0);
            if (reversed)
                t = 1 - t;
            const double position = t * double(stops.size() - 1);
            const size_t index = std::min(size_t(position), stops.size() - 2);
            const auto fraction = uint8_t(std::lround(std::clamp(position - double(index), 0.0, 1.0) * 255));
            rectangle(layer, bar, lv_color_mix(lv(stops[index + 1]), lv(stops[index]), fraction), LV_OPA_COVER);
        }
    }
    for (const auto &disc : backdrop.shapes) {
        const auto color = pal.resolve(std::optional<std::string>(disc.color));
        if (!color)
            continue;
        const double radius = disc.radius * std::max(width, height);
        const int32_t cx = int32_t(std::lround(disc.x * width)), cy = int32_t(std::lround(disc.y * height));
        const int rings = disc.softness > 0 ? 5 : 1;
        const lv_opa_t full = opa(color, LV_OPA_COVER);
        for (int ring = 0; ring < rings; ++ring) {
            const auto r = int32_t(std::lround(radius * (1 - disc.softness * ring / double(rings))));
            if (r <= 0)
                continue;
            rectangle(layer, {cx - r, cy - r, cx + r - 1, cy + r - 1}, lv(*color),
                      lv_opa_t(unsigned(full) / unsigned(rings)), LV_RADIUS_CIRCLE);
        }
    }
    if (backdrop.grid) {
        const auto &grid = *backdrop.grid;
        if (const auto color = pal.resolve(std::optional<std::string>(grid.color))) {
            const int32_t step = pixels(grid.size, 8, 512), line = std::max<int32_t>(1, pixels(grid.width, 0, 4));
            const auto line_opacity = opa(color, LV_OPA_COVER);
            for (int32_t x = std::max<int32_t>(0, layer->_clip_area.x1) / step * step; x < width && x <= layer->_clip_area.x2; x += step)
                rectangle(layer, {x, 0, x + line - 1, height - 1}, lv(*color), line_opacity);
            for (int32_t y = std::max<int32_t>(0, layer->_clip_area.y1) / step * step; y < height && y <= layer->_clip_area.y2; y += step)
                rectangle(layer, {0, y, width - 1, y + line - 1}, lv(*color), line_opacity);
        }
    }
}

void Renderer::paint_shadows(lv_layer_t *layer, const RenderNode &n, const NodePlan &plan, const lv_area_t &strip) {
    if (n.decoration || !n.shadow_clip || n.style.shadows.empty())
        return;
    const lv_area_t shadow_clip = area(*n.shadow_clip);
    lv_area_t shadow_area;
    if (!lv_area_intersect(&shadow_area, &strip, &shadow_clip))
        return;
    const auto bounds = area(n.bounds);
    const int radius = pixels(n.style.radius.value_or(0), 0, 4096);
    layer->_clip_area = shadow_area;
    for (auto shadow = n.style.shadows.rbegin(); shadow != n.style.shadows.rend(); ++shadow) {
        const auto color = palette::parse(shadow->color);
        if (!color)
            continue;
        lv_draw_rect_dsc_t d;
        lv_draw_rect_dsc_init(&d);
        d.bg_opa = LV_OPA_TRANSP;
        d.border_width = 0;
        d.radius = radius;
        d.shadow_color = lv(*color);
        d.shadow_opa = opa(color, plan.colors.opacity);
        d.shadow_width = pixels(2 * shadow->blur, 0, 128);
        d.shadow_spread = pixels(shadow->spread, -32, 32);
        d.shadow_offset_x = pixels(shadow->x, -32, 32);
        d.shadow_offset_y = pixels(shadow->y, -32, 32);
        lv_draw_rect(layer, &d, &bounds);
    }
    layer->_clip_area = strip;
}

void Renderer::paint_node(lv_layer_t *layer, const RenderNode &n, const NodePlan &plan) {
    // Most nodes of a repaint strip lie outside it: leave before any descriptor is set up.
    const auto saved = layer->_clip_area;
    if (!dirty_bands::overlaps(plan.extent, box_of(saved)))
        return;
    paint_shadows(layer, n, plan, saved);
    auto clip = area(n.clip);
    lv_area_t clipped;
    if (!lv_area_intersect(&clipped, &saved, &clip))
        return;
    layer->_clip_area = clipped;
    const auto bounds = area(n.bounds);
    const auto pal = theme_palette(); // the colours below are planned; this serves the few token lookups left
    const auto &colors = plan.colors;
    const Rgba fg_color = colors.foreground, edge_color = colors.edge;
    const auto &background = colors.background;
    const auto &border_color = colors.border;
    const auto fg = lv(fg_color);
    const lv_opa_t opacity = colors.opacity;
    const auto foreground_opacity = opa(fg_color, opacity), background_opacity = opa(background, opacity),
               edge_opacity = opa(border_color, opacity);
    const auto &text = plan.text;
    // Numeric trace only: correlate header text/geometry with captured pixels
    // without retaining user strings. Recording is gated by the debug session.
    if (n.kind == PrimitiveKind::text && bounds.y1 < 80) {
        const auto packed_area = [](const lv_area_t& a) {
            return uint64_t(uint16_t(a.x1)) | (uint64_t(uint16_t(a.y1)) << 16) |
                   (uint64_t(uint16_t(a.x2)) << 32) | (uint64_t(uint16_t(a.y2)) << 48);
        };
        uint64_t digest = 14695981039346656037ULL;
        for (const unsigned char byte : text) {
            digest ^= byte;
            digest *= 1099511628211ULL;
        }
        debug_record("title_digest", text.size(), digest);
        debug_record("title_geometry", packed_area(bounds), packed_area(clipped));
        debug_record("title_caption", packed_area(plan.caption.box),
                     uint64_t(plan.face->line_height) | (uint64_t(plan.caption.mode) << 32));
    }
    const auto face = plan.face;
    const auto spacing = plan.spacing;
    const int radius = pixels(n.style.radius.value_or(0), 0, 4096);
    const int border_width = pixels(n.style.border_width.value_or(0), 0, 64);
    // A surface that is not authored (or fully transparent) paints nothing: no kind invents a box. A border
    // exists only where border_width asks for one.
    const bool has_fill = background && background_opacity > LV_OPA_TRANSP;
    // Decorations can explicitly author a surface too (for example a toast pill).
    if (has_fill || border_width > 0)
        rectangle(layer, bounds, lv(background.value_or(Rgba{})), has_fill ? background_opacity : lv_opa_t(LV_OPA_TRANSP), radius,
                  lv(edge_color), border_width, edge_opacity);
    // Theme bevel rings (retro-style raised/sunken edges), outermost first, inside the border. The engine already
    // dropped them on boxes that paint nothing and resolved their colours to hex.
    if (!n.decoration && !n.style.edges.empty()) {
        int32_t depth = border_width;
        for (const auto &ring : n.style.edges) {
            const int32_t width = std::max<int32_t>(1, pixels(ring.width, 0, 16));
            const lv_area_t inner{bounds.x1 + depth, bounds.y1 + depth, bounds.x2 - depth, bounds.y2 - depth};
            if (inner.x2 - inner.x1 < 2 * width || inner.y2 - inner.y1 < 2 * width)
                break;
            const struct { const std::string *color; lv_border_side_t sides; } halves[] = {
                {&ring.bottom_right, lv_border_side_t(LV_BORDER_SIDE_BOTTOM | LV_BORDER_SIDE_RIGHT)},
                {&ring.top_left, lv_border_side_t(LV_BORDER_SIDE_TOP | LV_BORDER_SIDE_LEFT)}};
            for (const auto &half : halves) {
                const auto color = palette::parse(*half.color);
                if (!color)
                    continue;
                lv_draw_rect_dsc_t d;
                lv_draw_rect_dsc_init(&d);
                d.bg_opa = LV_OPA_TRANSP;
                d.radius = std::max(0, radius - int(depth));
                d.border_color = lv(*color);
                d.border_width = width;
                d.border_side = half.sides;
                d.border_opa = opa(color, opacity);
                lv_draw_rect(layer, &d, &inner);
            }
            depth += width;
        }
    }
    // HUD corner marks: an L at the top-left and the bottom-right, inside the border.
    if (!n.decoration && n.style.brackets) {
        const auto &marks = *n.style.brackets;
        if (const auto color = palette::parse(marks.color)) {
            const int32_t inset = border_width + pixels(marks.inset, 0, 32), size = pixels(marks.size, 0, 64),
                          thick = std::max<int32_t>(1, pixels(marks.width, 0, 8));
            const lv_area_t in{bounds.x1 + inset, bounds.y1 + inset, bounds.x2 - inset, bounds.y2 - inset};
            const auto mark_opacity = opa(color, opacity);
            for (const lv_area_t &bar : {lv_area_t{in.x1, in.y1, in.x1 + size - 1, in.y1 + thick - 1},
                                         lv_area_t{in.x1, in.y1, in.x1 + thick - 1, in.y1 + size - 1},
                                         lv_area_t{in.x2 - size + 1, in.y2 - thick + 1, in.x2, in.y2},
                                         lv_area_t{in.x2 - thick + 1, in.y2 - size + 1, in.x2, in.y2}})
                rectangle(layer, bar, lv(*color), mark_opacity);
        }
    }
    if (plan.key_hint) {
        const auto index = *plan.key_hint;
        paint_node(layer, frame_->nodes[index], plan_[index]);
    }
    const Rgba part_color = colors.part, accent_color = colors.accent;
    switch (n.kind) {
    case PrimitiveKind::container:
        break;
    case PrimitiveKind::text:
    case PrimitiveKind::value:
    case PrimitiveKind::button: {
        if (const auto asset = plan.asset.lock()) {
            lv_draw_image_dsc_t image;
            lv_draw_image_dsc_init(&image);
            image.src = &asset->image;
            image.opa = foreground_opacity;
            image.recolor = fg;
            image.recolor_opa = LV_OPA_COVER;
            image.antialias = true;
            image.scale_x = std::max<int32_t>(1, plan.icon_side * 256 / asset->image.header.w);
            image.scale_y = std::max<int32_t>(1, plan.icon_side * 256 / asset->image.header.h);
            // LVGL transforms the SOURCE-sized area. Passing the final destination size here scales twice and clips
            // most icon pixels.
            lv_draw_image(layer, &image, &plan.icon);
        }
        if (n.text_rotation && (n.kind == PrimitiveKind::text || n.kind == PrimitiveKind::button)) {
            rotated_caption(layer, n.kind == PrimitiveKind::button ? plan.rotated_label : bounds, text, fg, foreground_opacity, face, n.text_rotation);
        } else {
            paint_text(layer, plan.caption, text, fg, foreground_opacity, face, spacing);
        }
        break;
    }
    case PrimitiveKind::number_input:
    case PrimitiveKind::text_input: {
        // A placeholder reads as the theme's muted ink; without that token it is the foreground at reduced strength.
        const bool placeholder = text.empty();
        const auto muted = placeholder ? pal.token("muted") : std::nullopt;
        const lv_opa_t ink_opacity = !placeholder ? foreground_opacity
                                     : muted      ? opa(muted, opacity)
                                                  : lv_opa_t(unsigned(foreground_opacity) * 6 / 10);
        std::string masked;
        if (!placeholder && n.kind == PrimitiveKind::text_input && n.secret) {
            masked.assign(std::count_if(text.begin(), text.end(), [](unsigned char byte) {
                return (byte & 0xc0u) != 0x80u;
            }), '*');
        }
        auto caption = n.label_box ? area(*n.label_box) : bounds;
        const auto right_inset = int32_t(std::floor(n.content_inset_right));
        if (!n.label_box) {
            const int32_t inset = std::clamp<int32_t>((caption.x2 - caption.x1) / 4, 0, 8);
            caption.x1 += inset;
            caption.x2 = std::max(caption.x1, caption.x2 - std::max(inset, right_inset));
        }
        const std::string &value = placeholder ? (n.placeholder ? *n.placeholder : text) : n.secret ? masked : text;
        const auto ink = lv(placeholder ? muted.value_or(fg_color) : fg_color);
        if (n.interaction.error_reason) {
            const auto *error_face = sd_fonts::face(12);
            constexpr int32_t gap = 6;
            const int32_t available = (caption.x2 - caption.x1 + 1) * 2 / 3 - gap;
            if (available > 0) {
                const auto width = [&](const std::string &message) {
                    return int32_t(std::ceil(measure_block(message, TextSpec{}, error_face, 0, 0).width));
                };
                const std::string short_error = frame_->theme_tokens ? frame_->theme_tokens->states.error_label : "Error";
                const std::string &reason = *n.interaction.error_reason;
                const std::string message = width(reason) <= available ? reason :
                                            width(short_error) <= available ? short_error : "!";
                const int32_t message_width = width(message);
                if (message_width <= available) {
                    auto error_bounds = caption;
                    error_bounds.x1 = error_bounds.x2 - message_width + 1;
                    caption.x2 = error_bounds.x1 - gap - 1;
                    label(layer, error_bounds, message, lv(pal.token_or("error", fg_color)), opacity, error_face,
                          0, true);
                }
            }
        }
        if (right_inset > 0 || n.interaction.error_reason) {
            auto spec = spec_of(n, Align::start);
            spec.shared = true;
            spec.options.wrap = shared::Wrap::none;
            spec.options.max_lines = 1;
            spec.options.ellipsis = true;
            const auto value_plan = plan_text(text_layouts_, caption, value, spec, face, spacing, true);
            paint_text(layer, value_plan, value, ink, ink_opacity, face, spacing);
        } else {
            label(layer, caption, value, ink, ink_opacity, face, spacing, true, n.text_align == "center" ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_AUTO);
        }
        break;
    }
    case PrimitiveKind::list: {
        const double row_height = list_row_height(n, face->line_height + 6);
        const bool file_action = n.id == "file_select" || n.id == "file_play";
        const auto first = size_t(std::max(0.0, std::floor((layer->_clip_area.y1 - n.bounds.y) / row_height)));
        for (size_t i = first; i < n.list_items.size(); ++i) {
            const auto &item = n.list_items[i];
            auto row = area({n.bounds.x, n.bounds.y + i * row_height, n.bounds.width, row_height});
            if (row.y1 > bounds.y2 || row.y1 > layer->_clip_area.y2)
                break;
            if (n.selected_key && *n.selected_key == item.key)
                rectangle(layer, row, lv(pal.token_or("surface_variant", part_color)), opacity, 2, lv(accent_color), 1);
            const bool file_row = n.id == "controller_files" || n.id == "local_programs_entries" ||
                                  n.id == "mounted_programs_entries";
            const bool mark = file_row && n.bounds.width >= 210 && item.text != "‹  Up";
            const bool folder = n.id == "controller_files" && item.text.rfind("›  ", 0) == 0 &&
                                item.text.back() == '/';
            if (file_action || mark) {
                // Draw the marks directly so SD fonts need no symbol glyphs.
                const auto cx = mark ? row.x1 + 18 : (row.x1 + row.x2) / 2, cy = (row.y1 + row.y2) / 2;
                auto stroke = [&](int x, int y, int end_x, int end_y) {
                    lv_draw_line_dsc_t line;
                    lv_draw_line_dsc_init(&line);
                    line.color = mark ? lv(accent_color) : fg;
                    line.opa = foreground_opacity;
                    line.width = mark ? 2 : 3;
                    line.round_start = line.round_end = true;
                    line.p1 = {lv_value_precise_t(cx+x), lv_value_precise_t(cy+y)};
                    line.p2 = {lv_value_precise_t(cx+end_x), lv_value_precise_t(cy+end_y)};
                    lv_draw_line(layer, &line);
                };
                if (mark && folder) {
                    stroke(-8,-5,-2,-5); stroke(-2,-5,0,-3); stroke(0,-3,8,-3);
                    stroke(8,-3,8,6); stroke(8,6,-8,6); stroke(-8,6,-8,-5);
                } else if (mark) {
                    stroke(-6,-8,2,-8); stroke(2,-8,6,-4); stroke(6,-4,6,8);
                    stroke(6,8,-6,8); stroke(-6,8,-6,-8); stroke(-3,0,3,0); stroke(-3,3,2,3);
                } else if (item.text == "—") stroke(-6,0,6,0);
                else if (item.text == "▶") {
                    stroke(-6,-9,-6,9);
                    stroke(-6,-9,9,0);
                    stroke(-6,9,9,0);
                } else if (item.text == "●") {
                    for(int y=-5;y<=5;++y) stroke(-5,y,5,y);
                } else {
                    stroke(-9,0,-3,6);
                    stroke(-3,6,9,-7);
                }
                if (file_action) continue;
            }
            if (file_row) {
                const auto& label_text = mark && folder ? item.text.substr(sizeof("›  ") - 1) : item.text;
                row.x1 += mark ? 36 : 6;
                row.x2 -= 4;
                TextSpec spec;
                spec.shared = true;
                spec.options.wrap = shared::Wrap::none;
                spec.options.max_lines = 1;
                spec.options.ellipsis = true;
                const auto file_plan = plan_text(text_layouts_, row, label_text, spec, face, spacing, true);
                paint_text(layer, file_plan, label_text, fg, foreground_opacity, face, spacing);
                continue;
            }
            label(layer, row, (n.selected_key && *n.selected_key == item.key ? "> " : "  ") + item.text, fg,
                  foreground_opacity, face, spacing);
        }
        break;
    }

    case PrimitiveKind::image:
    case PrimitiveKind::icon: {
        if (const auto asset = plan.asset.lock()) {
            lv_draw_image_dsc_t image;
            lv_draw_image_dsc_init(&image);
            image.src = &asset->image;
            image.opa = opacity;
            if (n.kind == PrimitiveKind::icon) {
                image.recolor = fg;
                image.recolor_opa = LV_OPA_COVER;
                image.opa = foreground_opacity;
            }
            image.scale_x = std::max<int32_t>(1, int32_t(n.bounds.width * 256 / asset->image.header.w));
            image.scale_y = std::max<int32_t>(1, int32_t(n.bounds.height * 256 / asset->image.header.h));
            image.antialias = true;
            const lv_area_t source_bounds{bounds.x1, bounds.y1, bounds.x1 + asset->image.header.w - 1,
                                          bounds.y1 + asset->image.header.h - 1};
            lv_draw_image(layer, &image, &source_bounds);
        } else {
            rectangle(layer, bounds, lv(part_color), opacity, 0, lv(edge_color), 1, edge_opacity);
            label(layer, bounds, "Image unavailable", fg, opacity);
        }
        break;
    }
    case PrimitiveKind::progress: {
        // Browser parity (scene_renderer.ts): accent fill (foreground without an accent), and the node background
        // as the track unless it is transparent, then the themed raised surface.
        if (!has_fill)
            rectangle(layer, bounds, lv(part_color), opacity, radius);
        auto fill = bounds;
        fill.x2 = fill.x1 + int32_t(n.bounds.width * (n.interaction.unknown ? 0.25 : fraction(n))) - 1;
        if (fill.x2 >= fill.x1)
            rectangle(layer, fill, lv(accent_color), opa(accent_color, opacity), radius);
        if (n.interaction.unknown)
            label(layer, bounds, "Unknown", fg, opacity);
        break;
    }
    case PrimitiveKind::toggle: {
        const bool checked = checked_of(n);
        auto box = bounds;
        box.x2 = std::min(box.x2, box.x1 + 20);
        box.y2 = std::min(box.y2, box.y1 + 20);
        const Rgba box_fill = checked ? accent_color : part_color;
        rectangle(layer, box, lv(box_fill), opacity, 2, lv(edge_color), 2, edge_opacity);
        if (checked)
            label(layer, box, "+", lv(pal.token_or("on_accent", background.value_or(palette::Emergency::on_accent))),
                  opacity);
        paint_text(layer, plan.caption, toggle_caption(text, checked), fg, opacity, face, spacing);
        break;
    }
    case PrimitiveKind::svg:
    case PrimitiveKind::canvas: {
        for (size_t index = 0; index < n.draw.size(); ++index) {
            const auto &primitive = n.draw[index];
            const auto &draw_plan = plan.draws[index];
            if (!dirty_bands::overlaps(draw_plan.extent, box_of(layer->_clip_area)))
                continue;
            lv_area_t draw_bounds =
                area({n.bounds.x + primitive.x, n.bounds.y + primitive.y, primitive.width, primitive.height});
            // A primitive without a (resolvable) colour inherits the node's foreground, never a literal.
            const auto &own = draw_plan.color;
            const Rgba ink = own.value_or(fg_color);
            const auto c = lv(ink);
            const auto draw_opacity = opa(ink, opacity);
            switch (primitive.kind) {
            case DrawPrimitive::Kind::ring:
            case DrawPrimitive::Kind::ellipse:
            case DrawPrimitive::Kind::triangle:
            case DrawPrimitive::Kind::gradient_rect:
                paint_extended_draw(layer, n, primitive, c, draw_opacity);
                break;
            case DrawPrimitive::Kind::rect:
            case DrawPrimitive::Kind::rounded_rect:
                if (primitive.width > 0 && primitive.height > 0)
                    rectangle(layer, draw_bounds, c, draw_opacity,
                              primitive.kind == DrawPrimitive::Kind::rounded_rect ? pixels(primitive.radius, 0, 4096) : 0);
                break;
            case DrawPrimitive::Kind::circle:
                if (primitive.radius > 0) {
                    draw_bounds =
                        area({n.bounds.x + primitive.x - primitive.radius, n.bounds.y + primitive.y - primitive.radius,
                              primitive.radius * 2, primitive.radius * 2});
                    rectangle(layer, draw_bounds, c, draw_opacity, LV_RADIUS_CIRCLE);
                }
                break;
            case DrawPrimitive::Kind::arc: {
                // A flat arc is a filled pie (section 3.1): an LVGL arc whose stroke width is its whole radius.
                const auto span = geometry::arc_span(primitive.start_angle, primitive.end_angle);
                if (!span || primitive.radius <= 0)
                    break;
                lv_draw_arc_dsc_t arc;
                lv_draw_arc_dsc_init(&arc);
                arc.color = c;
                arc.opa = draw_opacity;
                arc.radius = uint16_t(std::clamp<int>(pixels(primitive.radius, 1, 32767), 1, 32767));
                arc.width = arc.radius;
                arc.center = {int32_t(std::lround(n.bounds.x + primitive.x)), int32_t(std::lround(n.bounds.y + primitive.y))};
                arc.start_angle = span->from;
                arc.end_angle = span->to;
                lv_draw_arc(layer, &arc);
                break;
            }
            case DrawPrimitive::Kind::line:
            case DrawPrimitive::Kind::polyline: {
                const auto &points = primitive.points;
                const int32_t width = pixels(primitive.width, 1, 4096);
                // Interior joints (and every joint of a closed outline) are rounded so a thick stroke has no notch;
                // the open ends stay butt like the canvas reference.
                const bool closed = primitive.closed && primitive.kind == DrawPrimitive::Kind::polyline && points.size() > 2;
                const size_t segments = points.size() < 2 ? 0 : points.size() - 1 + (closed ? 1 : 0);
                for (size_t i = 0; i < segments; ++i) {
                    const auto &from = points[i], &to = points[(i + 1) % points.size()];
                    lv_draw_line_dsc_t line;
                    lv_draw_line_dsc_init(&line);
                    line.color = c;
                    line.opa = draw_opacity;
                    line.width = width;
                    if (width > 2) {
                        line.round_start = closed || i > 0;
                        line.round_end = closed || i + 1 < segments;
                    }
                    line.p1 = {lv_value_precise_t(n.bounds.x + from.x), lv_value_precise_t(n.bounds.y + from.y)};
                    line.p2 = {lv_value_precise_t(n.bounds.x + to.x), lv_value_precise_t(n.bounds.y + to.y)};
                    lv_draw_line(layer, &line);
                }
                break;
            }
            case DrawPrimitive::Kind::text:
                paint_canvas_text(layer, primitive, draw_plan, c, draw_opacity);
                break;
            case DrawPrimitive::Kind::image: {
                auto asset = primitive.width > 0 && primitive.height > 0 ? assets_.find(interface_id_, primitive.asset) : nullptr;
                if (asset) {
                    lv_draw_image_dsc_t image;
                    lv_draw_image_dsc_init(&image);
                    image.src = &asset->image;
                    image.opa = draw_opacity;
                    image.scale_x = std::max<int32_t>(1, int32_t(primitive.width * 256 / asset->image.header.w));
                    image.scale_y = std::max<int32_t>(1, int32_t(primitive.height * 256 / asset->image.header.h));
                    image.antialias = true;
                    const lv_area_t source_bounds{draw_bounds.x1, draw_bounds.y1,
                                                  draw_bounds.x1 + asset->image.header.w - 1,
                                                  draw_bounds.y1 + asset->image.header.h - 1};
                    lv_draw_image(layer, &image, &source_bounds);
                } else
                    label(layer, draw_bounds, "Image unavailable", c, opacity);
                break;
            }
            }
        }
        break;
    }
    }
    if (n.interaction.focused) {
        // `focus.color` is a token or hex; the theme's `focus` token (accent) is the fallback, then the foreground.
        const auto focus = (frame_->focus_color ? pal.resolve_text(*frame_->focus_color) :
                           frame_->theme_tokens ? pal.resolve_text(frame_->theme_tokens->focus.color) : std::nullopt);
        const Rgba ring = focus ? *focus : pal.token_or("focus", fg_color);
        rectangle(layer, bounds, lv(ring), LV_OPA_TRANSP, std::max(2, radius), lv(ring),
                  frame_->theme_tokens ? pixels(frame_->theme_tokens->focus.width, 1, 16) : 2, opa(ring, LV_OPA_COVER));
    }
    if (n.interaction.busy && n.kind != PrimitiveKind::button)
        label(layer, bounds, (frame_->theme_tokens ? frame_->theme_tokens->states.busy_label : "Busy") + " " + text, fg,
              opacity);
    if (n.interaction.error_reason && n.kind != PrimitiveKind::number_input && n.kind != PrimitiveKind::text_input)
        label(layer, bounds, *n.interaction.error_reason, lv(pal.token_or("error", fg_color)), opacity);
    layer->_clip_area = saved;
}
// Valid while the theme tokens and the font files are the ones it was made with: faces, spacing and text widths
// depend on both.
bool Renderer::plan_current() const {
    return plan_.size() == frame_->nodes.size() && plan_epoch_ == theme_epoch_ && plan_fonts_ == sd_fonts::loaded();
}
void Renderer::plan_frame(const RenderFrame *previous) {
    const bool fonts = sd_fonts::loaded();
    if (fonts != plan_fonts_)
        text_layouts_.clear();
    plan_fonts_ = fonts;
    plan_epoch_ = theme_epoch_;
    const std::string empty_theme;
    const auto &theme_id = frame_->theme_tokens ? frame_->theme_tokens->id : empty_theme;
    const auto count = frame_->nodes.size();
    if (plan_.capacity() > 128 && count < plan_.capacity() / 4) {
        std::vector<NodePlan>().swap(plan_);
        previous = nullptr;
    }
    plan_.resize(count);
    std::unordered_map<std::string_view, size_t> hint_indices;
    constexpr std::string_view hint_prefix = "~hint.";
    for (size_t i = 0; i < count; ++i) {
        const auto &node = frame_->nodes[i];
        if (node.decoration) {
            const std::string_view id = node.id;
            if (id.substr(0, hint_prefix.size()) == hint_prefix)
                hint_indices.emplace(id.substr(hint_prefix.size()), i);
        }
        // An unchanged index outside the engine damage has identical paint inputs.
        // Rebuild merged hint bounds and decorations, even when only their owner moved.
        if (previous && i < previous->nodes.size() && previous->nodes[i].id == node.id &&
            !node.decoration && !plan_[i].key_hint && !plan_[i].paint_with_owner &&
            node.bounds.width > 0 && node.bounds.height > 0) {
            const auto box = box_of(area(node.bounds));
            if (std::none_of(frame_->dirty_regions.begin(), frame_->dirty_regions.end(), [&](const Rect &r) {
                    return dirty_bands::overlaps(box, box_of(area(r)));
                })) continue;
        }
        plan_[i] = plan_node(node, theme_id);
    }
    for (size_t i = 0; i < frame_->nodes.size() && !hint_indices.empty(); ++i) {
        const auto &node = frame_->nodes[i];
        if (node.decoration)
            continue;
        const auto hint = hint_indices.find(node.id);
        if (hint == hint_indices.end())
            continue;
        plan_[i].key_hint = hint->second;
        plan_[i].extent = dirty_bands::merged(plan_[i].extent, plan_[hint->second].extent);
        plan_[hint->second].paint_with_owner = true;
        hint_indices.erase(hint);
    }
}
namespace {
// Measurement and paint planning share one role lookup and one face selection.
const lv_font_t *token_face(const TextToken *token, double size) {
    return sd_fonts::face(size > 0 ? size : token ? token->size : 14, token && token->mono);
}
int32_t token_spacing(const TextToken *token, const lv_font_t *face) {
    if (!token || !std::isfinite(token->line_height) || token->line_height == 1) return 0;
    return int32_t(std::round(face->line_height * (std::clamp(token->line_height, 0.5, 4.0) - 1)));
}
int32_t token_tracking(const TextToken *token, double size) {
    if (!token || token->letter_spacing == 0) return 0;
    return int32_t(std::lround(std::clamp(token->letter_spacing * (size > 0 ? size : token->size), -8.0, 32.0)));
}
}
NodePlan Renderer::plan_node(const RenderNode &n, const std::string &theme_id) {
    NodePlan plan;
    static const std::string body("body");
    const auto &role = n.style.text_role ? *n.style.text_role : body;
    const auto *token = text_token(role, theme_id);
    auto face = token_face(token, n.font_size);
    auto spacing = token_spacing(token, face);
    plan.face = face;
    plan.spacing = spacing;
    if (n.kind == PrimitiveKind::button && n.interaction.busy)
        plan.text = frame_->theme_tokens ? frame_->theme_tokens->states.busy_label : "Busy";
    else
        plan.text = value_text(n);
    plan.colors = resolve_colors(n, theme_palette());
    const int32_t letter_space = token_tracking(token, n.font_size);
    if (token && token->uppercase && (n.kind == PrimitiveKind::text || n.kind == PrimitiveKind::value ||
                                      n.kind == PrimitiveKind::button || n.kind == PrimitiveKind::toggle))
        plan.text = upper(std::move(plan.text));
    const auto bounds = area(n.bounds);
    const Box clip = box_of(area(n.clip));
    // Everything the node can paint, so a repaint strip that misses it skips the node.
    Box extent = box_of(bounds);
    switch (n.kind) {
    case PrimitiveKind::container:
        break;
    case PrimitiveKind::text:
    case PrimitiveKind::value:
    case PrimitiveKind::button: {
        // Reserved key-hint gutter (controls-and-indicators-v0.1 section 2.1): icon and label live left of it; the surface stays full size.
        auto content = bounds;
        content.x2 = std::max(content.x1, content.x2 - int32_t(std::floor(n.content_inset_right)));
        auto text_bounds = content;
        const bool button = n.kind == PrimitiveKind::button;
        auto spec = spec_of(n, button ? Align::center : Align::start);
        spec.tracking = letter_space;
        if (n.kind == PrimitiveKind::text && role.find("title") != std::string::npos && !spec.shared) {
            const auto fitted = fit_title_face(plan.text, face, spacing, text_bounds.x2 - text_bounds.x1 + 1,
                                               text_bounds.y2 - text_bounds.y1 + 1, letter_space);
            face = fitted.face;
            spacing = fitted.spacing;
            plan.face = face;
            plan.spacing = spacing;
        }
        if (button && n.text_rotation) {
            const auto width = lv_area_get_width(&content);
            const auto height = lv_area_get_height(&content);
            const auto asset = n.asset ? assets_.find(*n.asset) : nullptr;
            const int32_t side = asset ? std::min<int32_t>(11, std::min(width, height)) : 0;
            const int32_t gap = side && height > side + 4 ? 4 : 0;
            const auto measured = measure_block(plan.text, spec, face, spacing, height);
            const int32_t caption_height = std::max<int32_t>(1, std::min<int32_t>(
                int32_t(std::ceil(measured.width)), height - side - gap));
            const int32_t top = content.y1 + (height - caption_height - gap - side) / 2;
            const bool icon_after = n.text_rotation < 0;
            const int32_t label_y = top + (icon_after ? 0 : side + gap);
            plan.rotated_label = {content.x1, label_y, content.x2, label_y + caption_height - 1};
            if (asset && side) {
                const int32_t x = content.x1 + (width - side) / 2;
                const int32_t y = top + (icon_after ? caption_height + gap : 0);
                plan.asset = asset;
                plan.icon = {x, y, x + asset->image.header.w - 1, y + asset->image.header.h - 1};
                plan.icon_side = side;
            }
            extent = clip;
            break;
        }
        // The engine places a control's caption and icon (padding, alignment, stacking); painters only follow it.
        if (n.label_box)
            text_bounds = area(*n.label_box);
        if (button && n.icon_box && n.asset) {
            if (auto asset = assets_.find(*n.asset)) {
                const auto icon = area(*n.icon_box);
                plan.asset = asset;
                plan.icon = {icon.x1, icon.y1, icon.x1 + asset->image.header.w - 1, icon.y1 + asset->image.header.h - 1};
                plan.icon_side = std::max<int32_t>(1, icon.x2 - icon.x1 + 1);
            }
        }
        const bool centered = button || n.kind == PrimitiveKind::value ||
                              (n.kind == PrimitiveKind::text && n.text_align == "center" && n.text_max_lines == 1);
        plan.caption = plan_text(text_layouts_, text_bounds, plan.text, spec, face, spacing, centered);
        plan.ink = text_ink(plan.caption, face, spacing);
        // The scaled icon is transformed around a pivot LVGL chooses; do not narrow what it may reach.
        extent = plan.asset.expired() ? dirty_bands::merged(extent, plan.ink) : clip;
        break;
    }
    case PrimitiveKind::image:
    case PrimitiveKind::icon:
        if (n.asset)
            plan.asset = assets_.find(*n.asset);
        // Scaled around LVGL's pivot from a source-sized area; the fallback label wraps below the bounds.
        extent = clip;
        break;
    case PrimitiveKind::toggle: {
        auto caption = n.label_box ? area(*n.label_box) : bounds;
        caption.x1 += 26;
        caption.x2 = std::max(caption.x1, caption.x2 - (n.label_box ? 0 : int32_t(std::floor(n.content_inset_right))));
        auto spec = spec_of(n, Align::start);
        spec.tracking = letter_space;
        plan.caption = plan_text(text_layouts_, caption, toggle_caption(plan.text, checked_of(n)), spec, face, spacing,
                                 false);
        plan.ink = text_ink(plan.caption, face, spacing);
        extent = dirty_bands::merged(extent, plan.ink);
        break;
    }
    case PrimitiveKind::number_input:
    case PrimitiveKind::text_input:
    case PrimitiveKind::list:
    case PrimitiveKind::progress:
        // Their labels wrap below the bounds: the clip is the limit.
        extent = clip;
        break;
    case PrimitiveKind::svg:
    case PrimitiveKind::canvas:
        // Free geometry: the clip is the limit for the node, each primitive has its own reach.
        extent = clip;
        plan.draws.reserve(n.draw.size());
        for (const auto &primitive : n.draw)
            plan.draws.push_back(plan_draw(n, primitive, theme_id));
        break;
    }
    // Overlaid status labels can reach past the bounds like any LVGL label.
    if ((n.interaction.busy && n.kind != PrimitiveKind::button) || n.interaction.error_reason)
        extent = clip;
    plan.extent = dirty_bands::intersection(extent, clip);
    plan.ink = dirty_bands::intersection(plan.ink, clip);
    // Theme drop shadows paint outside the node box, inside the area the engine allows them.
    if (n.shadow_clip && !n.decoration)
        plan.extent = dirty_bands::merged(plan.extent, box_of(area(*n.shadow_clip)));
    return plan;
}
const TextToken *Renderer::text_token(const std::string &role, const std::string &theme) const {
    auto tokens = font_themes_.find(theme);
    if (tokens == font_themes_.end())
        return nullptr;
    auto style = tokens->second.find(role);
    if (style == tokens->second.end())
        style = tokens->second.find("body");
    return style == tokens->second.end() ? nullptr : &style->second;
}
const lv_font_t *Renderer::font(const std::string &role, const std::string &theme, double size_px) const {
    return token_face(text_token(role, theme), size_px);
}
int32_t Renderer::line_spacing(const std::string &role, const std::string &theme, double size_px) const {
    const auto *token = text_token(role, theme);
    return token_spacing(token, token_face(token, size_px));
}
// Section 10.2 / 10.13. `wrap` or `max_lines` present: the shared breaker (text_layout.hpp), the same code
// paint_node runs, so the measured line count is the painted one. Otherwise LVGL's own measurement, as before.
Result<TextMetrics> Renderer::measure_text(const TextMeasureRequest &request) {
    if (request.text.size() > 16384 || !std::isfinite(request.max_width) || request.max_width < 0)
        return Result<TextMetrics>::failure(sc_error("resource_limit", "Text measurement bound"));
    const auto *token = text_token(request.text_role, request.theme_id);
    const auto face = token_face(token, request.font_size);
    TextSpec spec;
    spec.shared = request.wrap || request.max_lines;
    spec.options.wrap = wrap_of(request.wrap);
    spec.options.max_lines = lines_of(request.max_lines);
    spec.tracking = token_tracking(token, request.font_size);
    std::string converted;
    if (token && token->uppercase) converted = upper(request.text);
    const auto &text = token && token->uppercase ? converted : request.text;
    const auto metrics = measure_block(text, spec, face, token_spacing(token, face),
                                       request.max_width);
    return Result<TextMetrics>::success({metrics.width, metrics.height, double(face->line_height - face->base_line),
                                         spec.shared ? std::optional<double>(metrics.lines) : std::nullopt,
                                         spec.shared ? std::optional<double>(metrics.pitch) : std::nullopt});
}
Result<AssetMetrics> Renderer::measure_asset(const AssetReference &reference) {
    auto entry = assets_.find(reference);
    if (!entry)
        return Result<AssetMetrics>::success({32, 32});
    return Result<AssetMetrics>::success({double(entry->image.header.w), double(entry->image.header.h)});
}
} // namespace smoothie_control::platform
