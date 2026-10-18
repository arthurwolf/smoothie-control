// Pure rendering logic of the ESP32 host: the text breaker shared by measurement and painting, the theme palette
// with its section 6 fallback chains, and the canvas geometry helpers. No LVGL is involved; glyph advances come
// from a deterministic double, so every expectation below is exact.
#include "sc_platform/geometry.hpp"
#include "sc_platform/palette.hpp"
#include "sc_platform/text_layout.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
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
} // namespace
int main() {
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
    std::cout << "render_pure: " << checks << " checks passed\n";
    return 0;
}
