#include "entry_model.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
namespace smoothie_control::platform::entry {
namespace {
constexpr size_t byte_limit(Charset charset) { return charset == Charset::multiline ? 32768 : 4096; }
const char *const bullet = "\xE2\x80\xA2";
// Decodes one scalar at i; false for malformed UTF-8, surrogates and overlong forms.
bool decode(const std::string &text, size_t &i, uint32_t &value) {
    const auto first = static_cast<unsigned char>(text[i++]);
    value = first;
    unsigned trailing = 0;
    uint32_t minimum = 0;
    if (first >= 0xc2 && first <= 0xdf) { value = first & 31; trailing = 1; minimum = 0x80; }
    else if (first >= 0xe0 && first <= 0xef) { value = first & 15; trailing = 2; minimum = 0x800; }
    else if (first >= 0xf0 && first <= 0xf4) { value = first & 7; trailing = 3; minimum = 0x10000; }
    else if (first >= 0x80) return false;
    if (trailing > text.size() - i) return false;
    for (unsigned n = 0; n < trailing; ++n) {
        const auto byte = static_cast<unsigned char>(text[i++]);
        if ((byte & 0xc0) != 0x80) return false;
        value = (value << 6) | (byte & 63);
    }
    return !(value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff));
}
bool accepts(Charset charset, uint32_t v) {
    if (charset == Charset::multiline && (v == '\n' || v == '\t')) return true;
    if (charset == Charset::number) return (v >= '0' && v <= '9') || v == '.' || v == '-' || v == '+' || v == 'e' || v == 'E';
    if (charset == Charset::hostname) return (v >= '0' && v <= '9') || (v >= 'a' && v <= 'z') || (v >= 'A' && v <= 'Z') || v == '-';
    return v >= 0x20 && v != 0x7f;
}
// Last `count` scalars of a valid UTF-8 string.
std::string tail(const std::string &text, size_t count) {
    size_t scalars = scalar_count(text);
    if (scalars <= count) return text;
    size_t skip = scalars - count, i = 0;
    while (skip && i < text.size()) { ++i; while (i < text.size() && (static_cast<unsigned char>(text[i]) & 0xc0) == 0x80) ++i; --skip; }
    return text.substr(i);
}
std::string head(const std::string &text, size_t count) {
    size_t i = 0;
    while (count && i < text.size()) { ++i; while (i < text.size() && (static_cast<unsigned char>(text[i]) & 0xc0) == 0x80) ++i; --count; }
    return text.substr(0, i);
}
}
Mode derive_mode(smoothie_control::ControlScheme scheme, bool touch_present, bool opened_by_pointer) {
    const bool buttons = scheme == smoothie_control::ControlScheme::encoder || scheme == smoothie_control::ControlScheme::two_button;
    if (!buttons) return Mode::grid;
    if (!touch_present) return Mode::scan;
    return opened_by_pointer ? Mode::grid : Mode::scan;
}
Charset charset_from(const std::string &name, bool numeric_input) {
    if (numeric_input || name == "number") return Charset::number;
    if (name == "ssid") return Charset::ssid;
    if (name == "password") return Charset::password;
    if (name == "hostname") return Charset::hostname;
    return Charset::text;
}
bool valid_text(const std::string &text, size_t max_scalars, Charset charset) {
    if (text.size() > byte_limit(charset)) return false;
    size_t count = 0;
    for (size_t i = 0; i < text.size();) {
        uint32_t value = 0;
        if (!decode(text, i, value) || !accepts(charset, value) || ++count > max_scalars) return false;
    }
    return true;
}
size_t scalar_count(const std::string &text) {
    size_t count = 0;
    for (const char ch : text) if ((static_cast<unsigned char>(ch) & 0xc0) != 0x80) ++count;
    return count;
}
void erase_last_scalar(std::string &text) {
    if (text.empty()) return;
    size_t offset = text.size() - 1;
    while (offset && (static_cast<unsigned char>(text[offset]) & 0xc0) == 0x80) --offset;
    text.resize(offset);
}

Model::Model(Config config) : cfg_(std::move(config)), mode_(cfg_.mode) {
    cfg_.max_length = std::min(cfg_.max_length, byte_limit(cfg_.charset));
    if (valid_text(cfg_.initial, cfg_.max_length, cfg_.charset)) draft_ = cfg_.initial;
    draft_cursor_ = draft_.size();
}
void Model::set_mode(Mode mode) {
    mode_ = mode;
    level_ = 1;
    group_ = item_ = 0;
    row_ = col_ = 0;
}

void Model::set_viewport(int width, int height, bool round) {
    if (cfg_.charset == Charset::number) return;
    if (width <= 0 || height <= 0) { width = height = 360; round = true; }
    const auto next = round ? Shape::circle :
        width < 256 && height >= width * 2 ? Shape::tall :
        width >= 480 && height <= 210 ? Shape::bar :
        width >= 720 && height >= 400 ? Shape::wide :
        width < 320 && height > 180 ? Shape::narrow : Shape::standard;
    if (shape_ == next) return;
    const auto old = grid_rows();
    const auto key = old[row_][col_];
    shape_ = next;
    row_ = col_ = 0;
    const auto rows = grid_rows();
    for (size_t r = 0; r < rows.size(); ++r)
        for (size_t c = 0; c < rows[r].size(); ++c)
            if (rows[r][c].kind == key.kind && rows[r][c].label == key.label) {
                row_ = r; col_ = c; return;
            }
}

std::vector<std::vector<Model::Key>> Model::grid_rows() const {
    using Row = std::vector<Key>;
    std::vector<Row> rows;
    const bool host = cfg_.charset == Charset::hostname;
    const bool multiline = cfg_.charset == Charset::multiline;
    const bool tall = shape_ == Shape::tall, circle = shape_ == Shape::circle;
    const bool narrow = shape_ == Shape::narrow;
    const auto characters = [&](const std::string &text) {
        Row row;
        for (char ch : text) {
            if (shift_ != Shift::off && ch >= 'a' && ch <= 'z') ch -= 32;
            std::string value(1, ch);
            row.push_back({value, value, Kind::character});
        }
        rows.push_back(std::move(row));
    };
    const Key cancel{"Esc", "", Kind::cancel}, del{"Del", "", Kind::backspace, 16}, done{"Done", "", Kind::done, 20};
    if (cfg_.charset == Charset::number) {
        characters("12345"); characters("67890"); characters(".-+eE");
        rows.push_back({cancel, del, done});
        return rows;
    }
    const Key shift{shift_ == Shift::lock ? "AA" : shift_ == Shift::once ? "Aa" : "aA", "", Kind::shift};
    const Key space{host ? "-" : "Space", host ? "-" : " ", host ? Kind::character : Kind::space, host ? 10 : 14};
    Row modes{{"ABC", "0", Kind::page}, {"123", "1", Kind::page}};
    if (!host) modes.push_back({"#+=", "2", Kind::page});
    Row edit{{"<", "", Kind::cursor_left}, {">", "", Kind::cursor_right}, del};
    if (tall || narrow) {
        if (tall && !page_) {
            edit[0].weight = edit[1].weight = 12;
            edit.push_back(space);
        }
        rows.push_back(edit);
    } else {
        modes.insert(modes.end(), edit.begin(), edit.end());
    }
    rows.push_back(std::move(modes));
    const auto chunks = [&](const std::string& text, size_t columns) {
        for (size_t i = 0; i < text.size(); i += columns) characters(text.substr(i, columns));
    };
    if (page_ == 0) {
        if (tall) {
            chunks("abcdefghijklmnopqrstuvwxyz", 3);
            rows.back().push_back(shift);
        } else if (circle || narrow) {
            characters("abcdef"); rows.back().push_back(shift);
            characters("ghijklmn"); characters("opqrstu");
            characters("vwxyz"); rows.back().push_back(space);
        } else {
            if (shape_ == Shape::wide) characters("1234567890");
            characters("qwertyuiop"); characters("asdfghjkl"); characters("zxcvbnm");
            rows.back().insert(rows.back().begin(), shift);
            rows.back().push_back(space);
        }
    } else if (page_ == 1) {
        if (tall) chunks(host ? "1234567890-" : "123456789/0._-+(),=:~", 3);
        else {
            characters("12345"); characters("67890");
            if (host) characters("-");
            else chunks("/._-+(),=:", circle || narrow ? 5 : 10);
        }
    } else {
        chunks("!@#$%^&*()[]{}<>?~;:|,\\\"'`+-=/._", tall ? 3 : circle || narrow ? 7 : 11);
    }
    Row actions{cancel};
    if (multiline) actions.push_back({"Enter", "\n", Kind::space, 16});
    actions.push_back(done);
    rows.push_back(std::move(actions));
    return rows;
}
std::vector<Model::Entry> Model::scan_entries() const {
    std::vector<Entry> entries;
    const auto group = [&](const std::string &label, const std::string &chars) {
        Entry entry{label, "", {}, Kind::group};
        for (char ch : chars) entry.chars.push_back(std::string(1, ch));
        entries.push_back(std::move(entry));
    };
    const auto leaf = [&](const std::string &label, const std::string &text, Kind kind) { entries.push_back({label, text, {}, kind}); };
    const auto tail_leaves = [&] { leaf("Del", "", Kind::backspace); leaf("Done", "", Kind::done); leaf("Cancel", "", Kind::cancel); };
    const char *const lower[] = {"abc", "def", "ghi", "jkl", "mno", "pqrs", "tuv", "wxyz"};
    if (cfg_.charset == Charset::number) {
        group("123", "123"); group("456", "456"); group("789", "789"); group("0.-", "0.-"); group("+eE", "+eE");
        tail_leaves();
        return entries;
    }
    for (const char *chars : lower) group(chars, chars);
    if (cfg_.charset == Charset::hostname) {
        group("0-4", "01234"); group("5-9", "56789");
        leaf("-", "-", Kind::character);
        tail_leaves();
        return entries;
    }
    for (const char *chars : lower) {
        std::string upper = chars;
        for (auto &ch : upper) ch = char(ch - 32);
        group(upper, upper);
    }
    group("0-4", "01234"); group("5-9", "56789");
    group(".,-_", ".,-_@/:;"); group("!?'\"", "!?'\"#$%&"); group("()[]", "()[]{}<>"); group("*+=^", "*+=^~|\\`");
    leaf("Space", " ", Kind::space);
    if (cfg_.charset == Charset::multiline) {
        leaf("New line", "\n", Kind::space);
        leaf("Cursor left", "", Kind::cursor_left);
        leaf("Cursor right", "", Kind::cursor_right);
    }
    tail_leaves();
    return entries;
}

void Model::append(const std::string &text, int64_t now_ms) {
    if (!valid_text(draft_ + text, cfg_.max_length, cfg_.charset)) return;
    draft_.insert(draft_cursor_, text);
    draft_cursor_ += text.size();
    if (cfg_.secret) reveal_until_ = now_ms + reveal_ms;
}
void Model::move_draft_cursor(Kind direction) {
    if (direction == Kind::cursor_left && draft_cursor_ > 0) {
        do { --draft_cursor_; }
        while (draft_cursor_ && (static_cast<unsigned char>(draft_[draft_cursor_]) & 0xc0) == 0x80);
    } else if (direction == Kind::cursor_right && draft_cursor_ < draft_.size()) {
        do { ++draft_cursor_; }
        while (draft_cursor_ < draft_.size() && (static_cast<unsigned char>(draft_[draft_cursor_]) & 0xc0) == 0x80);
    }
}
void Model::backspace() {
    const auto previous = draft_cursor_;
    move_draft_cursor(Kind::cursor_left);
    draft_.erase(draft_cursor_, previous - draft_cursor_);
}
void Model::activate_leaf(Kind kind, const std::string &text, int64_t now_ms) {
    if (kind == Kind::done) outcome_ = Outcome::committed;
    else if (kind == Kind::cancel) outcome_ = Outcome::cancelled;
    else if (kind == Kind::backspace) backspace();
    else if (kind == Kind::cursor_left || kind == Kind::cursor_right) move_draft_cursor(kind);
    else {
        append(text, now_ms);
        group_ = item_ = 0;
    }
}
void Model::activate_key(const Key &key, int64_t now_ms) {
    switch (key.kind) {
    case Kind::character:
        append(key.text, now_ms);
        if (shift_ == Shift::once) shift_ = Shift::off;
        break;
    case Kind::space: append(key.text, now_ms); break;
    case Kind::shift: shift_ = shift_ == Shift::off ? Shift::once : shift_ == Shift::once ? Shift::lock : Shift::off; break;
    case Kind::page: {
        page_ = unsigned(key.text.front() - '0');
        shift_ = Shift::off;
        // The three mode targets retain their order on every face.
        break;
    }
    default: activate_leaf(key.kind, key.text, now_ms); break;
    }
}
size_t Model::nearest(const std::vector<Key> &from, size_t from_col, const std::vector<Key> &to) const {
    long from_total = 0, to_total = 0, before = 0;
    for (const auto &key : from) from_total += key.weight;
    for (const auto &key : to) to_total += key.weight;
    for (size_t i = 0; i < from_col; ++i) before += from[i].weight;
    const long center = 2 * before + from[from_col].weight; // over 2 * from_total, integers only
    size_t best = 0;
    long best_distance = -1, accumulated = 0;
    for (size_t i = 0; i < to.size(); ++i) {
        const long candidate = 2 * accumulated + to[i].weight;
        accumulated += to[i].weight;
        const long distance = std::labs(center * to_total - candidate * from_total);
        if (best_distance < 0 || distance < best_distance) { best_distance = distance; best = i; }
    }
    return best;
}
void Model::clamp_cursor() {
    const auto rows = grid_rows();
    row_ = std::min(row_, rows.size() - 1);
    col_ = std::min(col_, rows[row_].size() - 1);
}

void Model::apply(const Step &step) {
    if (outcome_ != Outcome::editing || step.op == Op::tick) return;
    reveal_until_ = 0;
    const int64_t now = step.now_ms;
    switch (step.op) {
    case Op::text: append(step.text, now); return;
    case Op::replace:
        if (valid_text(step.text, cfg_.max_length, cfg_.charset)) {
            draft_ = step.text;
            draft_cursor_ = draft_.size();
        }
        return;
    case Op::backspace: backspace(); return;
    case Op::done: outcome_ = Outcome::committed; return;
    case Op::back: outcome_ = Outcome::cancelled; return;
    default: break;
    }
    const bool forward = step.op == Op::next || step.op == Op::right || step.op == Op::down;
    if (mode_ == Mode::scan) {
        const auto entries = scan_entries();
        const bool move = forward || step.op == Op::previous || step.op == Op::left || step.op == Op::up;
        if (level_ == 1) {
            if (move) group_ = (group_ + entries.size() + (forward ? 1 : entries.size() - 1)) % entries.size();
            if (step.op == Op::pick && step.index < entries.size()) group_ = step.index;
            if (step.op == Op::select || step.op == Op::pick) {
                const auto &entry = entries[group_];
                if (entry.kind == Kind::group) { level_ = 2; item_ = 0; }
                else activate_leaf(entry.kind, entry.text, now);
            }
            return;
        }
        const auto &chars = entries[group_].chars;
        const size_t count = chars.size() + 1; // the last item is "< back"
        if (move) item_ = (item_ + count + (forward ? 1 : count - 1)) % count;
        if (step.op == Op::pick && step.index < count) item_ = step.index;
        if (step.op == Op::select || step.op == Op::pick) {
            if (item_ == chars.size()) { level_ = 1; item_ = 0; return; }
            append(chars[item_], now);
            level_ = 1;
            group_ = item_ = 0;
        }
        return;
    }
    clamp_cursor();
    const auto rows = grid_rows();
    size_t total = 0, flat = 0;
    for (size_t r = 0; r < rows.size(); ++r) {
        if (r < row_) flat += rows[r].size();
        total += rows[r].size();
    }
    flat += col_;
    const auto place = [&](size_t index) {
        for (size_t r = 0; r < rows.size(); ++r) {
            if (index < rows[r].size()) { row_ = r; col_ = index; return; }
            index -= rows[r].size();
        }
    };
    // On the horizontal bar the first logical row occupies two vertical
    // rails, and the last row occupies the rail on the opposite edge.
    if (shape_ == Shape::bar && cfg_.charset != Charset::number &&
        (step.op == Op::left || step.op == Op::right || step.op == Op::up || step.op == Op::down)) {
        const size_t last = rows.size() - 1, modes = rows.front().size() - 3;
        const size_t rail = row_ == 0 ? (col_ < modes ? 0 : 1) : row_ == last ? 3 : 2;
        const size_t heights[] = {modes, 3, last - 1, rows.back().size()};
        size_t y = rail == 2 ? row_ - 1 : rail == 1 ? col_ - modes : col_;
        const size_t h = heights[rail];
        size_t target = rail;
        if (step.op == Op::up || step.op == Op::down) {
            y = (y + (forward ? 1 : h - 1)) % h;
            if (rail == 2) col_ = nearest(rows[row_], col_, rows[y+1]);
        } else {
            if (rail == 2 && (forward ? col_ + 1 < rows[row_].size() : col_ > 0)) {
                if (forward) ++col_; else --col_;
                return;
            }
            target = (rail + (forward ? 1 : 3)) % 4;
            y = (2*y+1) * heights[target] / (2*h);
            if (target == 2) col_ = forward ? 0 : rows[y+1].size()-1;
        }
        row_ = target == 2 ? y+1 : target == 3 ? last : 0;
        if (target != 2) col_ = target == 1 ? modes+y : y;
        return;
    }
    switch (step.op) {
    case Op::left:
    case Op::right: col_ = (col_ + rows[row_].size() + (step.op == Op::right ? 1 : rows[row_].size() - 1)) % rows[row_].size(); break;
    case Op::up:
    case Op::down: {
        const size_t next_row = (row_ + rows.size() + (step.op == Op::down ? 1 : rows.size() - 1)) % rows.size();
        col_ = nearest(rows[row_], col_, rows[next_row]);
        row_ = next_row;
        break;
    }
    case Op::next:
    case Op::previous: place((flat + total + (step.op == Op::next ? 1 : total - 1)) % total); break;
    case Op::pick:
        if (step.index < total) { place(step.index); activate_key(rows[row_][col_], now); }
        break;
    case Op::select: activate_key(rows[row_][col_], now); break;
    default: break;
    }
    if (outcome_ == Outcome::editing) clamp_cursor(); // a page switch changes row lengths
}

std::string Model::visible_draft(int64_t now_ms) const {
    if (!cfg_.secret) return draft_;
    const size_t count = scalar_count(draft_);
    std::string masked;
    const bool reveal = count && draft_cursor_ == draft_.size() && now_ms < reveal_until_;
    for (size_t i = 0; i + (reveal ? 1 : 0) < count; ++i) masked += bullet;
    if (reveal) masked += tail(draft_, 1);
    return masked;
}
size_t Model::key_count() const {
    if (mode_ == Mode::scan) {
        const auto entries = scan_entries();
        return level_ == 1 ? entries.size() : entries[group_].chars.size() + 1;
    }
    size_t total = 0;
    for (const auto &row : grid_rows()) total += row.size();
    return total;
}
std::string Model::focus_label() const {
    if (mode_ == Mode::scan) {
        const auto entries = scan_entries();
        if (level_ == 1) return entries[group_].label;
        const auto &chars = entries[group_].chars;
        return item_ < chars.size() ? chars[item_] : "< back";
    }
    const auto rows = grid_rows();
    const size_t row = std::min(row_, rows.size() - 1);
    return rows[row][std::min(col_, rows[row].size() - 1)].label;
}
std::string Model::focus_chars() const {
    if (mode_ == Mode::scan) {
        const auto entries = scan_entries();
        const auto &entry = entries[group_];
        if (level_ == 1) {
            std::string joined;
            for (const auto &ch : entry.chars) joined += ch;
            return entry.kind == Kind::group ? joined : entry.text;
        }
        return item_ < entry.chars.size() ? entry.chars[item_] : "";
    }
    const auto rows = grid_rows();
    const size_t row = std::min(row_, rows.size() - 1);
    return rows[row][std::min(col_, rows[row].size() - 1)].text;
}

View Model::layout(int width, int height, bool round, int64_t now_ms, const std::string &preedit) {
    set_viewport(width, height, round);
    if (width <= 0 || height <= 0) { width = height = 360; round = true; }
    const int W = width, H = height, S = std::min(W, H);
    const double R = S / 2.0, cx = W / 2.0, cy = H / 2.0;
    const int margin = round ? std::max(5, S / 60) : 8;
    const auto scaled = [&](int v) { return v * S / 360; };
    // Horizontal extent available to a band: the full width, or the chord at its worst (outermost) edge.
    const auto extent = [&](int top, int bottom) {
        if (!round) return std::pair<int, int>{margin, W - margin};
        const double d = std::max(std::abs(top - cy), std::abs(bottom - cy));
        const double half = d >= R ? 0.0 : std::sqrt(R * R - d * d);
        return std::pair<int, int>{int(std::ceil(cx - half)) + margin, int(std::floor(cx + half)) - margin};
    };
    const auto box_of = [&](int top, int bottom) {
        const auto span = extent(top, bottom);
        return Box{span.first, top, std::max(1, span.second - span.first), bottom - top};
    };
    int title_top, title_bottom, draft_top, draft_bottom, counter_top, counter_bottom, area_top, area_bottom;
    const bool small_round_number = round && S >= 160 && S < 230 && cfg_.charset == Charset::number;
    if (round) {
        title_top = scaled(28); title_bottom = scaled(50); draft_top = scaled(56); draft_bottom = scaled(90);
        counter_top = scaled(91); counter_bottom = scaled(103); area_top = scaled(108); area_bottom = scaled(292);
        if (small_round_number) {
            // Reserve real text-line heights before allocating the numeric keypad.
            title_top = scaled(50); title_bottom = title_top + 14;
            draft_top = title_bottom + 1; draft_bottom = draft_top + 16;
            counter_top = draft_top; counter_bottom = draft_top + 14;
            area_top = draft_bottom + 2; area_bottom = scaled(315);
        } else if (S >= 230 && cfg_.charset == Charset::number) {
            counter_bottom = std::max(counter_bottom, counter_top + 14);
            area_top = std::max(area_top, counter_bottom + 2);
        }
    } else {
        title_top = 4; title_bottom = 22; draft_top = 26; draft_bottom = draft_top + (H >= 200 ? 32 : 26);
        counter_top = draft_bottom + 1; counter_bottom = counter_top + 12; area_top = counter_bottom + 3; area_bottom = H - 4;
    }
    const bool wrap_title = cfg_.wrap_title_on_portrait && !round && W <= 256 && H >= 360 &&
        scalar_count(cfg_.title) > size_t(std::max(4, (W - 2 * margin - 8) / 8));
    if (wrap_title) {
        constexpr int extra_title_height = 34;
        title_bottom += extra_title_height;
        draft_top += extra_title_height;
        draft_bottom += extra_title_height;
        counter_top += extra_title_height;
        counter_bottom += extra_title_height;
        area_top += extra_title_height;
    }
    if (cfg_.charset == Charset::multiline) {
        const int extra = std::max(0, 42 - (draft_bottom - draft_top));
        draft_bottom += extra;
        counter_top += extra;
        counter_bottom += extra;
        area_top += extra;
    }
    const bool letters = mode_ == Mode::grid && cfg_.charset != Charset::number;
    const bool inline_header = shape_ == Shape::bar || (!round && H <= 180);
    if (letters) {
        if (round) {
            title_top = scaled(20); title_bottom = title_top + (S < 250 ? 14 : 18);
            draft_top = title_bottom + 2;
            draft_bottom = draft_top + (cfg_.charset == Charset::multiline ? 42 : std::clamp(scaled(34), 16, 40));
            area_bottom = scaled(330);
        }
        if (inline_header) {
            title_top = draft_top = 4;
            title_bottom = draft_bottom = cfg_.charset == Charset::multiline ? 46 : H < 160 ? 24 : 32;
        }
        area_top = draft_bottom + 3;
        counter_top = title_top; counter_bottom = title_bottom;
    }
    View view;
    view.mode = mode_;
    view.level = level_;
    view.title_box = box_of(title_top, title_bottom);
    view.draft_box = box_of(draft_top, draft_bottom);
    view.counter_box = box_of(counter_top, counter_bottom);
    const size_t used = scalar_count(draft_);
    if (cfg_.max_length - std::min(cfg_.max_length, used) <= 16) view.counter = std::to_string(used) + "/" + std::to_string(cfg_.max_length);
    if (small_round_number && !view.counter.empty()) {
        view.counter_box.x = view.draft_box.x + view.draft_box.w - 34;
        view.counter_box.w = 34;
        view.draft_box.w -= 36;
    }
    if (letters) {
        if (inline_header) {
            view.title_box.w = W / 4;
            view.draft_box.x += W / 4 + 4;
            view.draft_box.w -= W / 4 + 4;
            view.counter_box = view.title_box;
        }
        if (view.counter.empty()) view.counter_box = {};
        else {
            const int reserved = std::min(86, view.title_box.w / 2);
            view.counter_box.x += view.title_box.w - reserved;
            view.counter_box.w = reserved;
            view.title_box.w -= reserved;
        }
    }
    view.title = wrap_title ? cfg_.title :
        head(cfg_.title.empty() ? "Edit value" : cfg_.title, std::max(4, (view.title_box.w - 8) / (small_round_number ? 6 : 8)));
    const auto columns = std::max(4, (view.draft_box.w - 16) / 10);
    if (!cfg_.secret && (cfg_.charset == Charset::multiline || draft_cursor_ != draft_.size())) {
        const auto before = draft_.substr(0, draft_cursor_) + preedit;
        const auto after = draft_.substr(draft_cursor_);
        const auto previous = before.rfind('\n');
        const auto next = after.find('\n');
        const auto prefix = before.substr(previous == std::string::npos ? 0 : previous + 1);
        const auto suffix = after.substr(0, next);
        const size_t suffix_columns = std::min(scalar_count(suffix), size_t(columns / 2));
        const auto visible_prefix = tail(prefix, columns - suffix_columns);
        view.draft = visible_prefix + "|" + head(suffix, columns - scalar_count(visible_prefix));
        if (previous != std::string::npos) {
            const auto earlier = previous ? before.rfind('\n', previous - 1) : std::string::npos;
            const auto start = earlier == std::string::npos ? 0 : earlier + 1;
            view.draft = tail(before.substr(start, previous - start), columns) + "\n" + view.draft;
        } else if (next != std::string::npos) {
            const auto later = after.find('\n', next + 1);
            view.draft += "\n" + head(after.substr(next + 1, later == std::string::npos ? later : later - next - 1), columns);
        }
    } else {
        if (cfg_.secret && draft_cursor_ < draft_.size()) {
            const size_t cursor = scalar_count(draft_.substr(0, draft_cursor_));
            const auto masked = visible_draft(now_ms);
            const auto before = tail(head(masked, cursor), columns / 2);
            view.draft = before + "|" + head(masked.substr(cursor * 3), columns - scalar_count(before));
        } else view.draft = tail(visible_draft(now_ms) + (cfg_.secret ? "" : preedit), columns) + "|";
    }
    // Divide the available chord by cumulative key weights to avoid rounding gaps.
    const auto place = [&](const std::vector<std::pair<std::string, int>> &items, const std::vector<Kind> &kinds, long selected, int top, int bottom, int gap) {
        const auto span = extent(top, bottom);
        const int count = int(items.size());
        long total = 0;
        for (const auto &item : items) total += item.second;
        const long available = (span.second - span.first) - long(gap) * (count - 1);
        long prefix = 0;
        for (int i = 0; i < count; ++i) {
            const long a = available * prefix / total;
            prefix += items[i].second;
            const long b = available * prefix / total;
            view.cells.push_back({items[i].first, {span.first + gap * i + int(a), top, std::max(1, int(b - a)), bottom - top}, i == selected, kinds[i]});
        }
    };
    if (mode_ == Mode::grid) {
        const auto rows = grid_rows();
        const int gap = std::max(2, S / 120), count = int(rows.size());
        const int usable = area_bottom - area_top - gap * (count - 1);
        const int row_height = std::min(44, usable / count);
        const bool bar = letters && shape_ == Shape::bar;
        const int bands = bar ? count - 2 : count;
        const size_t selected_row = std::min(row_, rows.size() - 1);
        for (int r = 0; r < count; ++r) {
            std::vector<std::pair<std::string, int>> items;
            std::vector<Kind> kinds;
            for (const auto &key : rows[r]) { items.push_back({key.label, small_round_number && key.kind == Kind::cancel ? 14 : key.weight}); kinds.push_back(key.kind); }
            const int band = bar ? r - 1 : r;
            const int free = area_bottom - area_top - gap * (bands - 1);
            const int top = letters ? area_top + band * gap + free * band / bands : area_top + r * (row_height + gap);
            const int bottom = letters ? area_top + band * gap + free * (band + 1) / bands : top + row_height;
            const auto start = view.cells.size();
            const auto selected = size_t(r) == selected_row ? long(std::min(col_, rows[r].size() - 1)) : -1;
            if (bar && (r == 0 || r == count - 1)) {
                const int n = int(items.size());
                const int columns = r == 0 ? 2 : 1;

                const int x = r == 0 ? margin : W - margin - 56;
                for (int i = 0; i < n; ++i) {
                    const int split = n - 3;
                    const int column = columns == 1 || i < split ? 0 : 1;
                    const int y = column ? i - split : i;
                    const int lines = columns == 1 ? n : column ? 3 : split;
                    const int a = area_top + (area_bottom - area_top + gap) * y / lines;
                    const int b = area_top + (area_bottom - area_top + gap) * (y+1) / lines - gap;
                    view.cells.push_back({items[i].first, {x + column * 48, a, columns == 1 ? 56 : 46, b-a}, i == selected, kinds[i]});
                }
            } else {
                place(items, kinds, selected, top, bottom, gap);
                if (bar) for (size_t i = start; i < view.cells.size(); ++i) {
                    auto& box = view.cells[i].box;
                    const int span = W - margin * 2;
                    box.x = margin + 98 + (box.x - margin) * (span - 158) / span;
                    box.w = box.w * (span - 158) / span;
                }
            }
            for (size_t i = start; i < view.cells.size(); ++i) {
                const auto& key = rows[r][i-start];
                view.cells[i].active = (key.kind == Kind::page && key.text.front() == char('0' + page_)) ||
                                       (key.kind == Kind::shift && shift_ != Shift::off);
            }
        }
        return view;
    }
    const auto entries = scan_entries();
    int top, bottom;
    if (round) {
        top = small_round_number ? area_top : scaled(128);
        bottom = small_round_number ? top + scaled(56) : scaled(184);
        view.hint_box = small_round_number ? box_of(bottom + 5, bottom + 19) : box_of(scaled(196), scaled(214));
    }
    else {
        const int band = std::min(48, area_bottom - area_top);
        top = area_top + (area_bottom - area_top - band) / 3;
        bottom = top + band;
        view.hint_box = box_of(bottom + 10, bottom + 28);
    }
    view.hint = level_ == 1 ? "Choose a group" : "Choose a character";
    std::vector<std::pair<std::string, int>> items;
    std::vector<Kind> kinds;
    if (level_ == 1) {
        const size_t count = entries.size();
        for (size_t k = 0; k < 5; ++k) {
            const auto &entry = entries[(group_ + count + k - 2) % count];
            items.push_back({entry.label, 10});
            kinds.push_back(entry.kind);
        }
        place(items, kinds, 2, top, bottom, 4);
        return view;
    }
    for (const auto &ch : entries[group_].chars) { items.push_back({ch, 10}); kinds.push_back(Kind::character); }
    items.push_back({"< back", 20});
    kinds.push_back(Kind::back);
    place(items, kinds, long(item_), top, bottom, 4);
    return view;
}
} // namespace smoothie_control::platform::entry
