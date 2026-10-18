#pragma once
// Text breaking shared by the LVGL measurement port (Renderer::measure_text) and the painter
// (Renderer::paint_text_block): components-v0.1 sections 10.2 and 10.13. It has no LVGL, allocation or
// platform dependency; glyph advances arrive through a callback, so the host suite runs the exact
// production algorithm with a deterministic font. The behaviour mirrors
// packages/browser-platform/src/render/text_layout.ts (the TypeScript reference):
//
//   word       greedy break at spaces; the spaces at a soft break are consumed; a word wider than the
//              line breaks by Unicode scalar; spaces at the start of a paragraph are kept
//   char       break between any two scalars
//   none       one line; a line break sequence is a single space (10.2: LF is a hard break for every
//              wrap value except none)
//
// CR, LF and CR LF are hard breaks in word and char mode (a trailing break yields a final empty line).
// A zero or negative width means unbounded. Widths are sums of the callback's advances: advance(cp, next)
// is the pen advance of cp when `next` follows (0 = nothing follows), so kerning pairs are honored while
// every scalar is still O(1). Only space (U+0020) separates words; other whitespace is ordinary ink.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

namespace smoothie_control::platform::text_layout {

enum class Wrap { none, word, character };

struct Options {
    Wrap wrap = Wrap::word;
    double max_width = 0;      // <= 0: unbounded
    std::size_t max_lines = 0; // 0: no clamp
    bool ellipsis = false;     // replace the tail of the last kept line / an overlong line with "..."
};

struct Line {
    std::size_t begin = 0, end = 0; // byte range of the line in the text (the ellipsis is not part of it)
    double width = 0;               // pen width of the painted line, including the dots when `ellipsized`
    bool ellipsized = false;        // the painter appends "..." after `end`
};

struct Result {
    std::size_t total = 0; // every line the text needs at this width, before max_lines
    std::size_t kept = 0;  // min(total, max_lines): the lines handed to the sink
    double width = 0;      // widest kept line
};

// One UTF-8 scalar at `i` (advancing it). Malformed bytes decode as U+FFFD, one byte each, so every call
// makes progress. NUL decodes as U+FFFD too: zero marks "no scalar" in Pen.
inline std::uint32_t scalar_at(const std::string &s, std::size_t &i) {
    const auto b0 = static_cast<unsigned char>(s[i]);
    auto cont = [&](std::size_t k) {
        return i + k < s.size() && (static_cast<unsigned char>(s[i + k]) & 0xc0) == 0x80;
    };
    std::uint32_t cp = 0xfffd;
    std::size_t length = 1;
    if (b0 < 0x80) {
        cp = b0 ? b0 : 0xfffd;
    } else if (b0 >= 0xc2 && b0 <= 0xdf && cont(1)) {
        cp = ((b0 & 0x1fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3fu);
        length = 2;
    } else if (b0 >= 0xe0 && b0 <= 0xef && cont(1) && cont(2)) {
        cp = ((b0 & 0x0fu) << 12) | ((static_cast<unsigned char>(s[i + 1]) & 0x3fu) << 6) |
             (static_cast<unsigned char>(s[i + 2]) & 0x3fu);
        length = 3;
        if (cp < 0x800 || (cp >= 0xd800 && cp <= 0xdfff))
            cp = 0xfffd;
    } else if (b0 >= 0xf0 && b0 <= 0xf4 && cont(1) && cont(2) && cont(3)) {
        cp = ((b0 & 0x07u) << 18) | ((static_cast<unsigned char>(s[i + 1]) & 0x3fu) << 12) |
             ((static_cast<unsigned char>(s[i + 2]) & 0x3fu) << 6) | (static_cast<unsigned char>(s[i + 3]) & 0x3fu);
        length = 4;
        if (cp < 0x10000 || cp > 0x10ffff)
            cp = 0xfffd;
    }
    i += length;
    return cp;
}

// Bytes of the CR / LF / CR LF break sequence at `i`, or 0.
inline std::size_t break_length(const std::string &s, std::size_t i) {
    if (i >= s.size())
        return 0;
    if (s[i] == '\n')
        return 1;
    if (s[i] == '\r')
        return i + 1 < s.size() && s[i + 1] == '\n' ? 2 : 1;
    return 0;
}

// Scalar at `i` as painted in a single line: a break sequence is one space.
inline std::uint32_t flat_scalar_at(const std::string &s, std::size_t &i) {
    if (const auto length = break_length(s, i)) {
        i += length;
        return ' ';
    }
    return scalar_at(s, i);
}

// Pen state after a prefix: `w` already contains advance(last, 0).
struct Pen {
    double w = 0;
    std::uint32_t last = 0;
    bool empty() const { return last == 0; }
};

template <class Advance> inline Pen append(const Pen &pen, std::uint32_t cp, Advance &advance) {
    Pen out;
    out.w = pen.empty() ? advance(cp, 0) : pen.w - advance(pen.last, 0) + advance(pen.last, cp) + advance(cp, 0);
    out.last = cp;
    return out;
}

// Shortens `line` until it plus "..." fits `limit`; the result never ends in a space before the dots.
template <class Advance> inline Line ellipsize(const std::string &s, Line line, double limit, Advance &advance) {
    const double dots = advance('.', '.') + advance('.', '.') + advance('.', 0);
    Pen pen;
    std::size_t best = line.begin;
    double best_width = 0;
    for (std::size_t i = line.begin; i < line.end;) {
        const auto cp = flat_scalar_at(s, i);
        pen = append(pen, cp, advance);
        if (pen.w + dots > limit)
            break;
        if (cp != ' ') {
            best = i;
            best_width = pen.w;
        }
    }
    line.end = best;
    line.width = best_width + dots;
    line.ellipsized = true;
    return line;
}

// Appends the painted text of `line` (break sequences flattened to spaces, then the dots) to `out`.
inline void append_line_text(std::string &out, const std::string &s, const Line &line) {
    for (std::size_t i = line.begin; i < line.end;) {
        const std::size_t before = i;
        if (break_length(s, i)) {
            flat_scalar_at(s, i);
            out.push_back(' ');
        } else {
            scalar_at(s, i);
            out.append(s, before, i - before);
        }
    }
    if (line.ellipsized)
        out.append("...");
}

// Breaks `s`, calling sink(const Line&) for the first max_lines lines (all of them when 0), in order.
template <class Advance, class Sink>
inline Result layout(const std::string &s, const Options &options, Advance advance, Sink sink) {
    const double limit = options.max_width > 0 ? options.max_width : std::numeric_limits<double>::infinity();
    const std::size_t keep = options.max_lines ? options.max_lines : std::numeric_limits<std::size_t>::max();
    Result result;
    Line held;
    bool has_held = false;
    // The newest kept line waits one step: only the last kept line may still turn into "...".
    auto push = [&](Line line) {
        ++result.total;
        if (result.total > keep)
            return;
        if (options.ellipsis && line.width > limit)
            line = ellipsize(s, line, limit, advance); // wider than the box: unbreakable scalar or wrap none
        if (has_held)
            sink(held);
        held = line;
        has_held = true;
        result.width = std::max(result.width, line.width);
        ++result.kept;
    };
    auto finish = [&] {
        if (!has_held)
            return;
        if (options.ellipsis && result.total > result.kept && !held.ellipsized) {
            held = ellipsize(s, held, limit, advance); // lines were dropped: the visible tail becomes "..."
            result.width = std::max(result.width, held.width);
        }
        sink(held);
    };

    if (options.wrap == Wrap::none) {
        Pen pen;
        for (std::size_t i = 0; i < s.size();)
            pen = append(pen, flat_scalar_at(s, i), advance);
        push({0, s.size(), pen.w, false});
        finish();
        return result;
    }

    std::size_t paragraph = 0;
    for (;;) {
        std::size_t paragraph_end = paragraph, after_break = 0;
        while (paragraph_end < s.size() && !break_length(s, paragraph_end))
            ++paragraph_end;
        const bool last_paragraph = paragraph_end >= s.size();
        if (!last_paragraph)
            after_break = paragraph_end + break_length(s, paragraph_end);

        std::size_t line_begin = paragraph, content_end = paragraph, i = paragraph;
        Pen pen;                 // includes pending spaces after content_end
        Pen content;             // pen at content_end
        bool soft_start = false; // the line began at a soft break: its leading spaces are consumed
        auto emit = [&](std::size_t end) { push({line_begin, end, content.w, false}); };
        auto reset = [&](std::size_t at) {
            line_begin = content_end = at;
            pen = Pen{};
            content = Pen{};
            soft_start = true;
        };
        if (options.wrap == Wrap::character) {
            while (i < paragraph_end) {
                const std::size_t before = i;
                const auto cp = scalar_at(s, i);
                const Pen next = append(pen, cp, advance);
                if (next.w > limit && !pen.empty()) {
                    emit(before);
                    reset(before);
                    pen = append(Pen{}, cp, advance);
                } else {
                    pen = next;
                }
                content = pen;
                content_end = i;
            }
        } else {
            while (i < paragraph_end) {
                if (s[i] == ' ') {
                    std::size_t j = i;
                    Pen run = pen;
                    while (j < paragraph_end && s[j] == ' ') {
                        run = append(run, ' ', advance);
                        ++j;
                    }
                    if (soft_start && pen.empty()) {
                        line_begin = content_end = j; // spaces after a soft break are consumed
                    } else if (pen.empty() || run.w <= limit) {
                        pen = run; // pending: becomes ink only when a word follows
                    } else {
                        emit(content_end); // the overflowing spaces are the soft break
                        reset(j);
                    }
                    i = j;
                    continue;
                }
                std::size_t j = i;
                while (j < paragraph_end && s[j] != ' ')
                    scalar_at(s, j);
                auto place = [&](Pen base) {
                    for (std::size_t k = i; k < j;)
                        base = append(base, scalar_at(s, k), advance);
                    return base;
                };
                Pen trial = place(pen);
                if (trial.w > limit) {
                    if (content_end > line_begin)
                        emit(content_end); // the word starts the next line
                    reset(i);              // an indent that cannot fit before an over-long word is dropped
                    soft_start = false;
                    trial = place(Pen{});
                }
                if (trial.w <= limit) {
                    pen = content = trial;
                    content_end = j;
                    soft_start = false;
                } else {
                    // Wider than a whole line: fill lines scalar by scalar, at least one scalar per line.
                    for (std::size_t k = i; k < j;) {
                        const std::size_t before = k;
                        const auto cp = scalar_at(s, k);
                        const Pen next = append(pen, cp, advance);
                        if (next.w > limit && !pen.empty()) {
                            emit(content_end);
                            reset(before);
                            soft_start = false;
                            pen = append(Pen{}, cp, advance);
                        } else {
                            pen = next;
                        }
                        content = pen;
                        content_end = k;
                    }
                }
                i = j;
            }
        }
        emit(content_end);
        if (last_paragraph)
            break;
        paragraph = after_break;
    }
    finish();
    return result;
}

} // namespace smoothie_control::platform::text_layout
