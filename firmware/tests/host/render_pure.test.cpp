// Pure rendering logic of the ESP32 host: the text breaker shared by measurement and painting, the theme palette
// with its section 6 fallback chains, and the canvas geometry helpers. No LVGL is involved; glyph advances come
// from a deterministic double, so every expectation below is exact.
#include "sc_platform/dirty_bands.hpp"
#include "sc_platform/draw_extent.hpp"
#include "sc_platform/frame_admission.hpp"
#include "sc_platform/geometry.hpp"
#include "sc_platform/palette.hpp"
#include "sc_platform/screen_edit_dialog_geometry.hpp"
#include "sc_platform/text_layout.hpp"
#include "sc_platform/text_run_cache.hpp"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>
using namespace smoothie_control;
using namespace smoothie_control::platform;
namespace tl = smoothie_control::platform::text_layout;
static unsigned checks = 0;
#define CHECK(condition)                                                                                                 \
    do {                                                                                                                 \
        ++checks;                                                                                                        \
        if (!(condition)) {                                                                                              \
            std::cerr << "FAIL " << __func__ << ":" << __LINE__ << " " #condition "\n";                                  \
            std::_Exit(1);                                                                                               \
        }                                                                                                                \
    } while (false)

namespace {
// Ten units per scalar; "AV" is kerned by four. Scalars above U+2FFF are twice as wide (CJK), except U+FFFD.
double advance(std::uint32_t scalar, std::uint32_t next) {
    double width = scalar >= 0x3000 && scalar != 0xfffd ? 20 : 10;
    if (scalar == 'A' && next == 'V')
        width -= 4;
    return width;
}
struct Laid {
    std::vector<std::string> lines;
    std::vector<double> widths;
    tl::Result result;
};
Laid lay(const std::string &text, tl::Wrap wrap, double max_width, std::size_t max_lines = 0, bool ellipsis = false) {
    tl::Options options;
    options.wrap = wrap;
    options.max_width = max_width;
    options.max_lines = max_lines;
    options.ellipsis = ellipsis;
    Laid out;
    out.result = tl::layout(text, options, advance, [&](const tl::Line &line) {
        std::string painted;
        tl::append_line_text(painted, text, line);
        out.lines.push_back(painted);
        out.widths.push_back(line.width);
    });
    return out;
}
using Lines = std::vector<std::string>;

void word_wrap_breaks_at_spaces_and_consumes_the_break() {
    auto a = lay("one two three four", tl::Wrap::word, 80);
    CHECK((a.lines == Lines{"one two", "three", "four"}));
    CHECK(a.result.total == 3 && a.result.kept == 3 && a.result.width == 70);
    CHECK((a.widths == std::vector<double>{70, 50, 40}));
    // The spaces at a soft break vanish; the trailing run does not widen the line it ended.
    auto b = lay("aaaa  bbbb", tl::Wrap::word, 40);
    CHECK((b.lines == Lines{"aaaa", "bbbb"}) && b.widths[0] == 40);
    // A space run that still fits stays inside the line.
    CHECK((lay("ab  cd", tl::Wrap::word, 60).lines == Lines{"ab  cd"}));
    // Spaces at the start of a paragraph are an indent and stay while they fit.
    CHECK((lay("  ab", tl::Wrap::word, 100).lines == Lines{"  ab"}));
    // ... but an indent that cannot fit before an over-long word is dropped (reference text_layout.ts).
    CHECK((lay("   abcdef", tl::Wrap::word, 40).lines == Lines{"abcd", "ef"}));
    // Exactly full lines do not break early.
    CHECK((lay("abcd efgh", tl::Wrap::word, 40).lines == Lines{"abcd", "efgh"}));
    CHECK((lay("abcd", tl::Wrap::word, 40).lines == Lines{"abcd"}));
}
void over_long_words_break_by_scalar() {
    CHECK((lay("abcdefghij", tl::Wrap::word, 40).lines == Lines{"abcd", "efgh", "ij"}));
    CHECK((lay("hi abcdefghij", tl::Wrap::word, 40).lines == Lines{"hi", "abcd", "efgh", "ij"}));
    // A scalar wider than the whole box still takes a line of its own (no infinite loop, no empty line).
    CHECK((lay("ab", tl::Wrap::word, 5).lines == Lines{"a", "b"}));
    CHECK((lay("ab", tl::Wrap::character, 5).lines == Lines{"a", "b"}));
}
void char_wrap_breaks_anywhere() {
    CHECK((lay("hello world", tl::Wrap::character, 50).lines == Lines{"hello", " worl", "d"}));
    CHECK((lay("", tl::Wrap::character, 50).lines == Lines{""}));
}
void none_is_one_line_and_flattens_breaks() {
    auto a = lay("a\nb c\r\nd", tl::Wrap::none, 20);
    CHECK((a.lines == Lines{"a b c d"}) && a.result.total == 1 && a.result.width == 70);
    // Without ellipsis the line is simply wider than the box (clipped by the node clip at paint time).
    CHECK(a.widths[0] == 70);
    // With ellipsis it is cut: "a" + "..." = 40 <= 45 < "a " + "..." = 50.
    auto b = lay("a b c", tl::Wrap::none, 45, 0, true);
    CHECK((b.lines == Lines{"a..."}) && b.widths[0] == 40);
    // A line that fits is untouched.
    CHECK((lay("a b c", tl::Wrap::none, 60, 0, true).lines == Lines{"a b c"}));
}
void hard_breaks_in_every_wrapping_mode() {
    CHECK((lay("a\n\nb", tl::Wrap::word, 100).lines == Lines{"a", "", "b"}));
    CHECK((lay("a\r\nb\rc", tl::Wrap::word, 100).lines == Lines{"a", "b", "c"}));
    CHECK((lay("a\n", tl::Wrap::word, 100).lines == Lines{"a", ""}));
    CHECK((lay("ab\ncd", tl::Wrap::character, 100).lines == Lines{"ab", "cd"}));
    CHECK((lay("", tl::Wrap::word, 100).lines == Lines{""}));
    CHECK(lay("", tl::Wrap::word, 100).result.total == 1);
}
void max_lines_clamps_and_ellipsizes_only_when_text_was_dropped() {
    auto clipped = lay("one two three four", tl::Wrap::word, 80, 2);
    CHECK((clipped.lines == Lines{"one two", "three"}) && clipped.result.total == 3 && clipped.result.kept == 2);
    auto dots = lay("one two three four", tl::Wrap::word, 80, 2, true);
    CHECK((dots.lines == Lines{"one two", "three..."}) && dots.widths[1] == 80 && dots.result.width == 80);
    // Dots that do not fit eat into the last visible word.
    auto tight = lay("one two three four", tl::Wrap::word, 70, 2, true);
    CHECK((tight.lines == Lines{"one two", "thre..."}) && tight.widths[1] == 70);
    // Nothing dropped: no dots, even though the flag is set.
    CHECK((lay("one two", tl::Wrap::word, 80, 2, true).lines == Lines{"one two"}));
    CHECK((lay("one\ntwo", tl::Wrap::word, 80, 1, true).lines == Lines{"one..."}));
    // The dots never follow a space.
    CHECK((lay("ab cd ef", tl::Wrap::word, 50, 1, true).lines == Lines{"ab..."}));
    // max_lines larger than the text is a no-op.
    CHECK(lay("a b", tl::Wrap::word, 100, 9).result.kept == 1);
}
void unbounded_width_and_empty_inputs() {
    auto a = lay("a long sentence that never wraps", tl::Wrap::word, 0);
    CHECK(a.lines.size() == 1 && a.result.width == 320);
    CHECK(lay("", tl::Wrap::none, 0).result.width == 0);
    CHECK((lay("   ", tl::Wrap::word, 100).lines == Lines{""}));
}
void kerning_and_utf8_are_counted_per_scalar() {
    CHECK(lay("AV", tl::Wrap::none, 0).result.width == 16);
    CHECK(lay("VA", tl::Wrap::none, 0).result.width == 20);
    CHECK((lay("\xc3\xa9\xc3\xa9", tl::Wrap::character, 10).lines == Lines{"\xc3\xa9", "\xc3\xa9"}));
    CHECK(lay("\xe6\x97\xa5\xe6\x9c\xac", tl::Wrap::none, 0).result.width == 40);
    // Malformed bytes advance one byte at a time and never stall the breaker.
    auto bad = lay(std::string("a\xff\xfe" "b\xc3", 5), tl::Wrap::character, 20);
    CHECK(bad.lines.size() == 3 && bad.result.total == 3);
    CHECK((lay(std::string("a\0b", 3), tl::Wrap::none, 0).result.width == 30));
}
void bounded_work_on_the_largest_accepted_text() {
    std::string big(16384, 'x');
    auto chars = lay(big, tl::Wrap::character, 100);
    CHECK(chars.result.total == 1639 && chars.result.width == 100);
    std::string words;
    while (words.size() < 16384)
        words += "ab cde ";
    auto wrapped = lay(words, tl::Wrap::word, 100, 3, true);
    CHECK(wrapped.result.kept == 3 && wrapped.result.total > 3 && wrapped.lines.size() == 3);
    CHECK(lay(big, tl::Wrap::word, 100, 2).result.total == 1639);
}
void measurement_and_painting_share_one_count() {
    // The painter and the measurement port call the same layout with the same options: the line count that sizes the
    // box is the number of lines that get drawn. Run the identical call twice with the sink the painter uses.
    const std::string text = "the quick brown fox\njumps over the lazy dog";
    for (double width : {30.0, 55.0, 90.0, 200.0, 0.0})
        for (std::size_t limit : {0, 1, 2, 5}) {
            tl::Options options;
            options.max_width = width;
            options.max_lines = limit;
            const auto counted = tl::layout(text, options, advance, [](const tl::Line &) {});
            std::size_t drawn = 0;
            const auto painted = tl::layout(text, options, advance, [&](const tl::Line &) { ++drawn; });
            CHECK(counted.total == painted.total && counted.kept == drawn && counted.width == painted.width);
            CHECK(limit == 0 || counted.kept <= limit);
        }
}

using palette::Palette;
using palette::Rgba;
ThemeTokens theme_with(std::map<std::string, std::string> colors) {
    ThemeTokens tokens;
    tokens.id = "test";
    tokens.colors = std::move(colors);
    return tokens;
}
void colour_syntax() {
    CHECK(*palette::parse("#102030") == (Rgba{0x10, 0x20, 0x30, 255}));
    CHECK(*palette::parse("#10203040") == (Rgba{0x10, 0x20, 0x30, 0x40}));
    CHECK(*palette::parse("#AbC") == (Rgba{0xaa, 0xbb, 0xcc, 255}));
    CHECK(*palette::parse("#abcd") == (Rgba{0xaa, 0xbb, 0xcc, 0xdd}));
    for (const char *bad : {"", "#", "102030", "#12345", "#1234567", "#12345678a", "#ggg", "red", "#12 456"})
        CHECK(!palette::parse(bad));
    CHECK((*palette::parse("#102030")).packed() == 0x102030);
    CHECK(palette::combined_alpha(Rgba{1, 2, 3, 128}, 255) == 128);
    CHECK(palette::combined_alpha(Rgba{1, 2, 3, 255}, 200) == 200);
    CHECK(palette::combined_alpha(std::nullopt, 77) == 77);
}
void token_lookup_follows_section_6_fallbacks() {
    const auto tokens = theme_with({{"foreground", "#111111"}, {"background", "#222222"}, {"surface", "#333333"},
                                    {"accent", "#444444"}, {"error", "#555555"}});
    const Palette theme(&tokens);
    CHECK(*theme.token("foreground") == (Rgba{0x11, 0x11, 0x11, 255}));
    CHECK(*theme.token("raised") == *theme.token("surface"));           // raised -> surface
    CHECK(*theme.token("surface_variant") == *theme.token("surface"));  // surface_variant -> raised -> surface
    CHECK(*theme.token("border") == *theme.token("foreground"));        // border -> foreground
    CHECK(*theme.token("outline") == *theme.token("foreground"));       // outline -> border -> foreground
    CHECK(*theme.token("on_accent") == *theme.token("background"));
    CHECK(*theme.token("overlay") == *theme.token("surface"));
    CHECK(*theme.token("scrim") == *theme.token("background"));
    CHECK(*theme.token("focus") == *theme.token("accent"));
    CHECK(*theme.token("success") == *theme.token("accent"));
    CHECK(*theme.token("axis_x") == *theme.token("error"));
    CHECK(*theme.token("axis_y") == *theme.token("accent"));
    CHECK(*theme.token("heat_hot") == *theme.token("error"));
    CHECK(*theme.token("transparent") == (Rgba{0, 0, 0, 0}));
    CHECK(!theme.token("muted"));       // muted -> disabled, which this theme lacks
    CHECK(!theme.token("not_a_token"));
    // An explicit entry beats its own fallback chain.
    const auto explicit_tokens = theme_with({{"border", "#abcdef"}, {"foreground", "#111111"}});
    CHECK(*Palette(&explicit_tokens).token("outline") == (Rgba{0xab, 0xcd, 0xef, 255}));
    // Alias entries resolve through other tokens; cycles terminate.
    const auto alias = theme_with({{"accent", "#010203"}, {"focus", "accent"}, {"loop_a", "loop_b"}, {"loop_b", "loop_a"}});
    CHECK(*Palette(&alias).token("focus") == (Rgba{1, 2, 3, 255}));
    CHECK(!Palette(&alias).token("loop_a"));
    // No theme: nothing resolves except transparent, and the caller's fallback is returned.
    const Palette none;
    CHECK(!none.themed() && !none.token("foreground") && none.token("transparent"));
    CHECK(none.token_or("accent", palette::Emergency::accent) == palette::Emergency::accent);
}
void authored_values_resolve_as_hex_or_token() {
    const auto tokens = theme_with({{"accent", "#445566"}});
    const Palette theme(&tokens);
    CHECK(*theme.resolve(std::string("#778899")) == (Rgba{0x77, 0x88, 0x99, 255}));
    CHECK(*theme.resolve(std::string("accent")) == (Rgba{0x44, 0x55, 0x66, 255}));
    CHECK(!theme.resolve(std::string("")) && !theme.resolve(std::nullopt) && !theme.resolve(std::string("nope")));
    CHECK(*theme.resolve_text("#00000000") == (Rgba{0, 0, 0, 0}));
}
void chrome_reads_the_theme_and_only_falls_back_for_missing_tokens() {
    // Every token a distinct colour: chrome must pick exactly these.
    const auto tokens = theme_with({{"foreground", "#010101"}, {"overlay", "#020202"}, {"outline", "#030303"},
                                    {"accent", "#040404"}, {"on_accent", "#050505"}, {"surface_variant", "#060606"}});
    const auto ink = palette::chrome(Palette(&tokens));
    CHECK(ink.text.packed() == 0x010101 && ink.panel.packed() == 0x020202 && ink.panel_border.packed() == 0x030303);
    CHECK(ink.selected_fill.packed() == 0x040404 && ink.selected_text.packed() == 0x050505);
    CHECK(ink.key.packed() == 0x060606 && ink.recovery_fill.packed() == 0x060606 && ink.selected_border.packed() == 0x010101);
    // A theme without an accent keeps the legible emergency selection pair instead of mixing sources.
    const auto plain = theme_with({{"foreground", "#abcdef"}, {"surface", "#102030"}});
    const auto fallback = palette::chrome(Palette(&plain));
    CHECK(fallback.selected_fill == palette::Emergency::selected && fallback.selected_text.packed() == 0xabcdef);
    CHECK(fallback.panel.packed() == 0x102030); // overlay -> surface
    // Before any theme exists the whole chrome is the documented emergency palette.
    const auto bare = palette::chrome(Palette());
    CHECK(bare.text == palette::Emergency::foreground && bare.panel == palette::Emergency::overlay);
    CHECK(bare.recovery_fill == palette::Emergency::raised && bare.key == palette::Emergency::key);
}
void arc_spans_follow_the_canvas_reference() {
    using geometry::arc_span;
    auto quarter = arc_span(0, 90);
    CHECK(quarter && !quarter->full && quarter->from == 0 && quarter->to == 90);
    CHECK(arc_span(0, 360)->full && arc_span(10, 400)->full && arc_span(0, -360)->full && arc_span(0, 720)->full);
    CHECK(!arc_span(45, 45) && !arc_span(0, std::nan("")) && !arc_span(INFINITY, 1));
    // Angles are normalized into [0, 360) with the sweep preserved.
    auto wrapped = arc_span(-90, 0);
    CHECK(wrapped->from == 270 && wrapped->to == 360);
    auto across = arc_span(350, 370);
    CHECK(across->from == 350 && across->to == 370);
    // A negative sweep runs counter-clockwise: from 0 to -90 is the quadrant [270, 360], not three quarters of a turn.
    auto reversed = arc_span(0, -90);
    CHECK(reversed->from == 270 && reversed->to == 360 && !reversed->full);
    auto reversed_far = arc_span(90, 30);
    CHECK(reversed_far->from == 30 && reversed_far->to == 90);
}
void canvas_text_anchor_and_baseline() {
    using geometry::text_left;
    using geometry::text_top;
    CHECK(text_left(100, "", 40) == 100 && text_left(100, "start", 40) == 100);
    CHECK(text_left(100, "middle", 40) == 80 && text_left(100, "end", 40) == 60);
    // Default baseline: y is the alphabetic baseline, so the line box starts one ascent above it.
    CHECK(text_top(50, "", 20, 15) == 35 && text_top(50, "alphabetic", 20, 15) == 35 && text_top(50, nullptr, 20, 15) == 35);
    CHECK(text_top(50, "top", 20, 15) == 50 && text_top(50, "hanging", 20, 15) == 50);
    CHECK(text_top(50, "middle", 20, 15) == 40 && text_top(50, "bottom", 20, 15) == 30);
}

// Canvas geometry is untrusted numbers: the painter casts it to int32, so a frame with NaN, infinity, huge values or
// oversized lists is refused where it is produced, with the status a bad node rectangle gets.
void frame_admission_refuses_unbounded_geometry() {
    namespace fa = frame_admission;
    constexpr double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
    RenderNode node;
    node.id = "n1";
    node.kind = PrimitiveKind::canvas;
    node.bounds = {0, 0, 50, 50};
    node.clip = node.bounds;
    auto frame_of = [](const RenderNode &n) {
        RenderFrame frame;
        frame.nodes.push_back(n);
        return frame;
    };
    CHECK(!fa::refusal(frame_of(node)));
    auto bad = node;
    bad.bounds.x = nan;
    auto refused = fa::refusal(frame_of(bad));
    CHECK(refused && refused->code == "render_geometry_invalid" && refused->message == "n1");
    bad = node;
    bad.clip.height = 40000;
    CHECK(fa::refusal(frame_of(bad))->code == "render_geometry_invalid");
    DrawPrimitive good;
    good.kind = DrawPrimitive::Kind::circle;
    good.x = 10;
    good.y = 10;
    good.radius = 5;
    for (double value : {nan, inf, -1e8, 1e8}) {
        for (int field = 0; field < 3; ++field) {
            auto primitive = good;
            (field == 0 ? primitive.radius : field == 1 ? primitive.start_angle : primitive.x) = value;
            auto framed = node;
            framed.draw.push_back(primitive);
            CHECK(fa::refusal(frame_of(framed))->code == "render_geometry_invalid");
        }
    }
    auto poly = good;
    poly.kind = DrawPrimitive::Kind::polyline;
    poly.points.assign(4096, {1, 1});
    auto framed = node;
    framed.draw.push_back(poly);
    CHECK(!fa::refusal(frame_of(framed)));
    framed.draw[0].points.push_back({1, 1});
    CHECK(fa::refusal(frame_of(framed))->code == "resource_limit");
    framed.draw[0].points.assign(3, {1, nan});
    CHECK(fa::refusal(frame_of(framed))->code == "render_geometry_invalid");
    framed = node;
    framed.draw.assign(4096, good);
    CHECK(!fa::refusal(frame_of(framed)));
    framed.draw.push_back(good);
    CHECK(fa::refusal(frame_of(framed))->message == "Canvas draw ceiling");
    RenderFrame many;
    many.nodes.resize(1024);
    CHECK(!fa::refusal(many) && !fa::node_count(many));
    many.nodes.resize(1025);
    CHECK(fa::refusal(many)->message == "Render node ceiling" && fa::node_count(many)->code == "resource_limit");
    many.nodes.clear();
    for (const auto *id : {"~alarm.backdrop", "~alarm.panel", "~alarm.title", "~alarm.reason", "~alarm.unlock", "~alarm.home"}) {
        RenderNode overlay; overlay.id = id; many.nodes.push_back(std::move(overlay));
    }
    CHECK(!fa::refusal(many));
    many.nodes.back().bounds.x = nan;
    CHECK(fa::refusal(many)->code == "render_geometry_invalid");
    many.nodes.back().bounds.x = 0;
    many.nodes.insert(many.nodes.begin(), 1019, RenderNode{});
    CHECK(fa::node_count(many));
    many.nodes.erase(many.nodes.begin(), many.nodes.begin() + 1019);
    RuntimeSnapshot snapshot;
    CHECK(fa::current_screen_owner(many, snapshot));
    snapshot.screen_instance_id = 7;
    CHECK(!fa::current_screen_owner(many, snapshot));
    many.screen_instance_id = 7;
    CHECK(fa::current_screen_owner(many, snapshot));
    many.nodes[0].id = "wrong";
    CHECK(!fa::node_count(many));
    many.screen_instance_id.reset(); snapshot.screen_instance_id.reset();
    CHECK(!fa::current_screen_owner(many, snapshot));
    RenderFrame home;
    for (const auto *id : {"~home.backdrop", "~home.panel", "~home.title", "~home.axis.X", "~home.cancel"}) {
        RenderNode node; node.id=id; home.nodes.push_back(node);
    }
    CHECK(fa::alarm_overlay(home)); CHECK(fa::current_screen_owner(home, snapshot));
    home.nodes.insert(home.nodes.begin()+3, RenderNode(home.nodes[3]));
    CHECK(!fa::alarm_overlay(home));
    home.nodes[3].id="~home.axis.C";
    CHECK(fa::alarm_overlay(home));
    home.nodes[3].id="~home.axis.";
    CHECK(!fa::alarm_overlay(home));
    home.nodes[3].id="~home.axis.XX";
    CHECK(!fa::alarm_overlay(home));
    home.nodes[3].id="~home.axis.Q"; CHECK(!fa::alarm_overlay(home)); CHECK(!fa::current_screen_owner(home, snapshot));

}
// A partial repaint covers the engine's dirty region padded by two pixels, widened to the text that overhangs it.
void dirty_bands_follow_regions_and_text_ink() {
    namespace db = dirty_bands;
    using Boxes = std::vector<db::Box>;
    auto same = [](const db::Box &a, const db::Box &b) { return a.x1 == b.x1 && a.y1 == b.y1 && a.x2 == b.x2 && a.y2 == b.y2; };
    const std::vector<Rect> region{{100, 100, 28, 14}};
    db::Band single(region.front(), 360, 360, false);
    single.include({20, 100, 200, 110}); // old text
    single.include({1, 100, 30, 110});   // new text outside original padding
    CHECK(same(single.area(), {20, 98, 200, 115}));
    single.include({99, 104, 400, 114});
    CHECK(same(single.area(), {20, 98, 359, 115}));
    CHECK(db::Band({400, 400, 10, 10}, 360, 360, false).area().empty());
    const auto narrow = db::bands(region, 360, 360, {}, false);
    CHECK(narrow.size() == 1 && same(narrow[0], {98, 98, 129, 115}));
    const auto wide = db::bands(region, 360, 360, {}, true);
    CHECK(wide.size() == 1 && same(wide[0], {0, 98, 359, 115}));
    // A run touching the band widens it to the run's full extent, never beyond the band's rows.
    const auto reached = db::bands(region, 360, 360, Boxes{{20, 100, 200, 110}}, false);
    CHECK(same(reached[0], {20, 98, 200, 115}));
    const auto tall = db::bands(region, 360, 360, Boxes{{20, 90, 200, 300}}, false);
    CHECK(same(tall[0], {20, 98, 200, 115}));
    CHECK(same(db::bands(region, 360, 360, Boxes{{20, 200, 300, 210}}, false)[0], {98, 98, 129, 115})); // other rows
    CHECK(same(db::bands(region, 360, 360, Boxes{{-30, 100, 500, 110}}, false)[0], {0, 98, 359, 115}));  // clamped
    CHECK(same(db::bands(region, 360, 360, Boxes{db::Box{}}, false)[0], {98, 98, 129, 115}));            // empty ink
    // Edge-hugging regions clamp to the surface; zero-size regions keep their padding; invalid ones are skipped.
    const auto edges = db::bands({{-5, -5, 10, 10}, {350, 350, 40, 40}, {50, 50, 0, 0}, {10, 10, -1, 5},
                                  {10, 10, std::numeric_limits<double>::quiet_NaN(), 5}},
                                 360, 360, {}, false);
    CHECK(edges.size() == 3 && same(edges[0], {0, 0, 6, 6}) && same(edges[1], {348, 348, 359, 359}) &&
          same(edges[2], {48, 48, 51, 51}));
    // A region covering the surface is one whole-surface area, whatever else was asked.
    const auto whole = db::bands({{5, 5, 10, 10}, {0, 0, 360, 360}, {20, 20, 10, 10}}, 360, 360, {}, false);
    CHECK(whole.size() == 1 && same(whole[0], {0, 0, 359, 359}));
    CHECK(db::bands({}, 360, 360, {}, false).empty());
    CHECK(db::overlaps({0, 0, 9, 9}, {9, 9, 20, 20}) && !db::overlaps({0, 0, 9, 9}, {10, 0, 20, 9}) &&
          !db::overlaps(db::Box{}, {0, 0, 9, 9}));
    CHECK(same(db::grown({5, 5, 6, 6}, 2), {3, 3, 8, 8}) && db::grown(db::Box{}, 2).empty());
    CHECK(same(db::merged(db::Box{}, {1, 2, 3, 4}), {1, 2, 3, 4}) && same(db::merged({0, 0, 1, 1}, {5, 5, 6, 6}), {0, 0, 6, 6}));
}
// What a canvas primitive can reach: a strip that misses the box skips the primitive, so the box must contain every
// pixel the painter sets and the empty cases must be exactly the ones the painter skips.
void canvas_primitives_have_conservative_extents() {
    namespace de = draw_extent;
    using Kind = DrawPrimitive::Kind;
    auto prim = [](Kind kind) {
        DrawPrimitive p;
        p.kind = kind;
        return p;
    };
    auto covers = [](const dirty_bands::Box &b, int x1, int y1, int x2, int y2) {
        return b.x1 <= x1 && b.y1 <= y1 && b.x2 >= x2 && b.y2 >= y2;
    };
    auto rect = prim(Kind::rect);
    rect.x = 10;
    rect.y = 20;
    rect.width = 30;
    rect.height = 8;
    CHECK(covers(de::of(100, 200, rect), 110, 220, 140, 228) && !de::of(100, 200, rect).empty());
    CHECK(!dirty_bands::overlaps(de::of(100, 200, rect), {0, 0, 300, 100})); // a strip above does not reach it
    rect.width = 0;
    CHECK(de::of(0, 0, rect).empty());
    auto circle = prim(Kind::circle);
    circle.x = 50;
    circle.y = 50;
    circle.radius = 10;
    CHECK(covers(de::of(0, 0, circle), 40, 40, 60, 60));
    circle.radius = 0;
    CHECK(de::of(0, 0, circle).empty());
    auto ellipse = prim(Kind::ellipse);
    ellipse.x = 50;
    ellipse.y = 50;
    ellipse.rx = 20;
    ellipse.ry = 5;
    CHECK(covers(de::of(0, 0, ellipse), 30, 45, 70, 55));
    ellipse.ry = 0;
    CHECK(de::of(0, 0, ellipse).empty());
    for (const auto kind : {Kind::arc, Kind::ring}) {
        auto round = prim(kind);
        round.x = 100;
        round.y = 100;
        round.radius = 40;
        CHECK(covers(de::of(0, 0, round), 60, 60, 140, 140));
        round.radius = -1;
        CHECK(de::of(0, 0, round).empty());
    }
    auto line = prim(Kind::line);
    line.points = {{10, 10}, {60, 10}};
    line.width = 6;
    CHECK(covers(de::of(0, 0, line), 10, 7, 60, 13)); // half the stroke either side
    line.points.pop_back();
    CHECK(de::of(0, 0, line).empty());
    auto triangle = prim(Kind::triangle);
    triangle.points = {{0, 0}, {20, 0}, {10, 30}};
    CHECK(covers(de::of(5, 5, triangle), 5, 5, 25, 35));
    triangle.points.pop_back();
    CHECK(de::of(0, 0, triangle).empty());
    // Anything bounded by LVGL rather than by us, and anything non-finite, can reach everywhere.
    CHECK(covers(de::of(0, 0, prim(Kind::image)), -5000, -5000, 5000, 5000));
    rect.width = std::numeric_limits<double>::infinity();
    CHECK(covers(de::of(0, 0, rect), -5000, -5000, 5000, 5000));
    // A text line covers its measured width and the bleed of its glyphs.
    CHECK(covers(de::text_line(20, 40, 100, 16), 20, 40, 122, 56));
}
// The memo of laid-out text: a hit is the very answer, the least recently used entry goes first, and anything that
// would cost more to keep than to recompute bypasses it.
void text_layout_cache_is_bounded_and_least_recently_used() {
    int face_a = 0, face_b = 0, made = 0;
    auto make = [&](int32_t width) {
        return [&made, width] {
            ++made;
            TextLayout layout;
            layout.width = width;
            return layout;
        };
    };
    TextLayoutCache cache(2);
    TextLayoutKey a{"alpha", &face_a, 0, 100, 0, 0, 0, false};
    const auto first = cache.get(a, make(1));
    CHECK(made == 1 && first->width == 1);
    const auto again = cache.get(a, make(9));
    CHECK(made == 1 && again == first && cache.hits() == 1);
    // Every field of the key separates entries.
    auto other_face = a, other_width = a, other_visible = a, other_text = a;
    other_face.face = &face_b;
    other_width.box_width = 50;
    other_visible.visible = 3;
    other_text.text = "beta";
    CHECK(cache.get(other_face, make(2))->width == 2 && made == 2);
    CHECK(cache.size() == 2);
    // The hit makes `a` the most recent, so a third key evicts the face-b entry, not `a`.
    cache.get(a, make(0));
    cache.get(other_width, make(3));
    CHECK(made == 3 && cache.size() == 2);
    cache.get(a, make(0));
    CHECK(made == 3);
    cache.get(other_face, make(2));
    CHECK(made == 4);
    cache.get(other_visible, make(5));
    cache.get(other_text, make(6));
    CHECK(cache.size() == 2);
    // Long texts and a zero capacity are never kept.
    auto long_text = a;
    long_text.text.assign(TextLayoutCache::max_text_bytes + 1, 'x');
    cache.get(long_text, make(7));
    cache.get(long_text, make(7));
    CHECK(made == 8 && cache.size() == 2);
    auto kept = a;
    kept.text.assign(TextLayoutCache::max_text_bytes, 'x');
    cache.get(kept, make(8));
    cache.get(kept, make(8));
    CHECK(made == 9);
    TextLayoutCache disabled(0);
    disabled.get(a, make(1));
    disabled.get(a, make(1));
    CHECK(made == 11 && disabled.size() == 0 && disabled.hits() == 0);
    cache.clear();
    CHECK(cache.size() == 0);
}
} // namespace
void screen_edit_dialog_fits_and_hit_tests_the_drawn_rows() {
    for (const auto shape : {Viewport::Shape::round, Viewport::Shape::rect}) {
        Viewport viewport;
        viewport.shape = shape;
        viewport.width = shape == Viewport::Shape::round ? 360 : 640;
        viewport.height = shape == Viewport::Shape::round ? 360 : 172;
        for (const bool review : {false, true}) {
            const auto geometry = platform_dialog_geometry(viewport, review ? 5 : 3, review, false);
            const auto& panel = geometry.panel;
            CHECK(panel.x >= 0 && panel.x + panel.width <= viewport.width);
            CHECK(panel.y >= 0 && panel.y + panel.height <= viewport.height);
            CHECK(geometry.description.y + geometry.description.height < geometry.choices.y);
            for (size_t row = 0; row < (review ? 4U : 3U); ++row) {
                const auto bounds = geometry.choice(row);
                CHECK(geometry.hit_choice(bounds.x + bounds.width / 2, bounds.y + bounds.height / 2) == row);
            }
            CHECK(!geometry.hit_choice(geometry.choices.x - 1, geometry.choices.y + 1));
            CHECK(!geometry.hit_choice(geometry.choices.x + 1, geometry.choices.y + geometry.choices.height));
        }
    }
}

void runtime_dialog_input_and_choices_fit_supported_panels() {
    constexpr std::array dimensions{
        std::pair{360.0, 360.0}, std::pair{640.0, 172.0}, std::pair{172.0, 640.0},
        std::pair{600.0, 450.0}, std::pair{800.0, 480.0},
    };
    for (const auto& [width, height] : dimensions) {
        Viewport viewport;
        viewport.width = width;
        viewport.height = height;
        viewport.shape = width == height ? Viewport::Shape::round : Viewport::Shape::rect;
        for (const auto count : {1U, 4U, 12U}) {
            for (const bool has_input : {false, true}) {
                const auto geometry = platform_dialog_geometry(viewport, count, false, has_input);
                const auto& panel = geometry.panel;
                const auto& input = geometry.input;
                CHECK(panel.x >= 0 && panel.x + panel.width <= width);
                CHECK(panel.y >= 0 && panel.y + panel.height <= height);
                CHECK(geometry.description.height > 0);
                CHECK(geometry.choices.y + geometry.choices.height < panel.y + panel.height);
                CHECK(geometry.hit_input(input.x + 1, input.y + 1) == has_input);
                CHECK(!geometry.hit_input(input.x - 1, input.y + 1));
                if (has_input) {
                    CHECK(geometry.description.y + geometry.description.height < input.y);
                    CHECK(input.y + input.height < geometry.choices.y);
                }
                for (size_t row = 0; row < std::min(count, 4U); ++row) {
                    const auto bounds = geometry.choice(row);
                    CHECK(geometry.hit_choice(bounds.x + bounds.width / 2, bounds.y + bounds.height / 2) == row);
                }
            }
        }
    }
}

void long_modal_prompts_use_available_height() {
    Viewport viewport;
    viewport.width = 172;
    viewport.height = 640;
    const auto short_prompt = platform_dialog_geometry(viewport, 2, false, true, 16);
    const auto long_prompt = platform_dialog_geometry(viewport, 2, false, true, 240);
    CHECK(long_prompt.description.height == 240);
    CHECK(long_prompt.description.height > short_prompt.description.height);
    CHECK(long_prompt.description.y + long_prompt.description.height < long_prompt.input.y);
    const auto choice = long_prompt.choice(0);
    CHECK(long_prompt.hit_choice(choice.x + 1, choice.y + 1) == 0);
    const auto overflow = platform_dialog_geometry(viewport, 2, false, true, 2048);
    CHECK(overflow.panel.height <= viewport.height - 16);
    CHECK(overflow.choices.y + overflow.choices.height < overflow.panel.y + overflow.panel.height);
    const auto review = platform_dialog_geometry(viewport, 2, true, false, 2048);
    CHECK(review.description.height == review.row_height);
}

static void test_node_opacity_is_not_dimmed_twice() {
    RenderNode node;
    CHECK(palette::node_opacity(node) == 255);
    // The engine delivers a disabled node with the theme's disabled opacity already applied.
    node.interaction.enabled = false;
    node.style.opacity = 0.55;
    CHECK(palette::node_opacity(node) == std::uint8_t(255 * 0.55));
    node.style.opacity = 7;
    CHECK(palette::node_opacity(node) == 255);
}

int main() {
    test_node_opacity_is_not_dimmed_twice();
    runtime_dialog_input_and_choices_fit_supported_panels();
    long_modal_prompts_use_available_height();
    screen_edit_dialog_fits_and_hit_tests_the_drawn_rows();
    word_wrap_breaks_at_spaces_and_consumes_the_break();
    over_long_words_break_by_scalar();
    char_wrap_breaks_anywhere();
    none_is_one_line_and_flattens_breaks();
    hard_breaks_in_every_wrapping_mode();
    max_lines_clamps_and_ellipsizes_only_when_text_was_dropped();
    unbounded_width_and_empty_inputs();
    kerning_and_utf8_are_counted_per_scalar();
    bounded_work_on_the_largest_accepted_text();
    measurement_and_painting_share_one_count();
    colour_syntax();
    token_lookup_follows_section_6_fallbacks();
    authored_values_resolve_as_hex_or_token();
    chrome_reads_the_theme_and_only_falls_back_for_missing_tokens();
    arc_spans_follow_the_canvas_reference();
    canvas_text_anchor_and_baseline();
    frame_admission_refuses_unbounded_geometry();
    dirty_bands_follow_regions_and_text_ink();
    canvas_primitives_have_conservative_extents();
    text_layout_cache_is_bounded_and_least_recently_used();
    std::cout << "render_pure: " << checks << " checks passed\n";
    return 0;
}
