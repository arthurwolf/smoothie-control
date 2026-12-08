// Text entry screen model: replays contracts/fixtures/entry-screen-v0.1.jsonl (shared with the TypeScript twin)
// and checks geometry on round and rectangular viewports. Pure model, no LVGL.
#include "sc_platform/entry_model.hpp"
#include "components.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
namespace {
using namespace smoothie_control;
using namespace smoothie_control::platform::entry;
int checks = 0, failures = 0;
#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        ++checks;                                                                                                      \
        if (!(condition)) {                                                                                            \
            ++failures;                                                                                                \
            std::fprintf(stderr, "FAIL %s:%d %s: ", __FILE__, __LINE__, #condition);                                   \
            std::fprintf(stderr, __VA_ARGS__);                                                                         \
            std::fprintf(stderr, "\n");                                                                                \
        }                                                                                                              \
    } while (0)

const JsonValue::Object &object_of(const JsonValue &value) { return std::get<JsonValue::Object>(value.data); }
const JsonValue::Array &array_of(const JsonValue &value) { return std::get<JsonValue::Array>(value.data); }
const JsonValue *find(const JsonValue::Object &o, const char *key) {
    const auto it = o.find(key);
    return it == o.end() ? nullptr : &it->second;
}
std::string string_or(const JsonValue::Object &o, const char *key, const std::string &fallback = {}) {
    const auto *v = find(o, key);
    return v && std::holds_alternative<std::string>(v->data) ? std::get<std::string>(v->data) : fallback;
}
double number_or(const JsonValue::Object &o, const char *key, double fallback) {
    const auto *v = find(o, key);
    return v && std::holds_alternative<double>(v->data) ? std::get<double>(v->data) : fallback;
}
bool bool_or(const JsonValue::Object &o, const char *key, bool fallback) {
    const auto *v = find(o, key);
    return v && std::holds_alternative<bool>(v->data) ? std::get<bool>(v->data) : fallback;
}
std::string bytes_from_hex(const std::string &hex) {
    std::string out;
    for (size_t i = 0; i + 1 < hex.size(); i += 2) out.push_back(char(std::stoi(hex.substr(i, 2), nullptr, 16)));
    return out;
}
Op op_from(const std::string &name, bool &ok) {
    static const std::map<std::string, Op> table{{"next", Op::next}, {"previous", Op::previous}, {"select", Op::select}, {"up", Op::up},
                                                 {"down", Op::down}, {"left", Op::left}, {"right", Op::right}, {"back", Op::back},
                                                 {"backspace", Op::backspace}, {"done", Op::done}, {"text", Op::text},
                                                 {"replace", Op::replace}, {"pick", Op::pick}, {"tick", Op::tick}};
    const auto it = table.find(name);
    ok = it != table.end();
    return ok ? it->second : Op::tick;
}
const char *outcome_name(Outcome outcome) { return outcome == Outcome::editing ? "editing" : outcome == Outcome::committed ? "committed" : "cancelled"; }
Mode mode_from(const std::string &name) { return name == "scan" ? Mode::scan : Mode::grid; }

Config config_from(const JsonValue::Object &c) {
    Config config;
    config.mode = mode_from(string_or(c, "mode", "grid"));
    config.charset = charset_from(string_or(c, "charset", "text"), false);
    config.secret = bool_or(c, "secret", false);
    config.max_length = size_t(number_or(c, "max_length", 256));
    config.initial = string_or(c, "initial");
    config.title = string_or(c, "title");
    return config;
}

void run_case(const JsonValue::Object &entry) {
    const std::string name = string_or(entry, "name");
    Model model(config_from(object_of(*find(entry, "config"))));
    int64_t now = 0;
    size_t index = 0;
    for (const auto &step_value : array_of(*find(entry, "steps"))) {
        const auto &step = object_of(step_value);
        ++index;
        bool known = false;
        const Op op = op_from(string_or(step, "op"), known);
        CHECK(known, "%s step %zu unknown op", name.c_str(), index);
        now = int64_t(number_or(step, "t", double(now)));
        std::string text = string_or(step, "text");
        if (find(step, "hex")) text = bytes_from_hex(string_or(step, "hex"));
        const int times = int(number_or(step, "times", 1));
        for (int n = 0; n < times; ++n) model.apply({op, text, size_t(number_or(step, "index", 0)), now});
        const auto where = name + " step " + std::to_string(index) + " (" + string_or(step, "op") + ")";
        if (find(step, "draft")) CHECK(model.draft() == string_or(step, "draft"), "%s draft '%s'", where.c_str(), model.draft().c_str());
        if (find(step, "focus")) CHECK(model.focus_label() == string_or(step, "focus"), "%s focus '%s'", where.c_str(), model.focus_label().c_str());
        if (find(step, "keys")) CHECK(model.key_count() == size_t(number_or(step, "keys", 0)), "%s keys %zu", where.c_str(), model.key_count());
        if (find(step, "level")) CHECK(model.level() == int(number_or(step, "level", 0)), "%s level %d", where.c_str(), model.level());
        if (find(step, "display")) CHECK(model.visible_draft(now) == string_or(step, "display"), "%s display '%s'", where.c_str(), model.visible_draft(now).c_str());
        if (find(step, "outcome")) CHECK(std::string(outcome_name(model.outcome())) == string_or(step, "outcome"), "%s outcome %s", where.c_str(), outcome_name(model.outcome()));
        if (find(step, "scalars")) CHECK(scalar_count(model.draft()) == size_t(number_or(step, "scalars", 0)), "%s scalars %zu", where.c_str(), scalar_count(model.draft()));
        if (find(step, "bytes")) CHECK(model.draft().size() == size_t(number_or(step, "bytes", 0)), "%s bytes %zu", where.c_str(), model.draft().size());
    }
    const auto &expect = object_of(*find(entry, "expect"));
    if (find(expect, "draft")) CHECK(model.draft() == string_or(expect, "draft"), "%s final draft", name.c_str());
    CHECK(std::string(outcome_name(model.outcome())) == string_or(expect, "outcome"), "%s final outcome", name.c_str());
}

// Actions (next/previous/select presses) a scan user needs to type one character, starting from the first group.
int scan_actions(Model model, const std::string &character, bool both_directions) {
    int total = 0;
    const auto go = [&](const auto &arrived) {
        int forward = 0, backward = 0;
        Model probe = model;
        while (!arrived(probe) && forward < 200) { probe.apply({Op::next, {}, 0, 0}); ++forward; }
        probe = model;
        while (!arrived(probe) && backward < 200) { probe.apply({Op::previous, {}, 0, 0}); ++backward; }
        const bool use_back = both_directions && backward < forward;
        const int count = use_back ? backward : forward;
        for (int n = 0; n < count; ++n) model.apply({use_back ? Op::previous : Op::next, {}, 0, 0});
        total += count;
    };
    go([&](const Model &m) { return m.level() == 1 && m.focus_chars().find(character) != std::string::npos; });
    model.apply({Op::select, {}, 0, 0});
    ++total;
    if (model.level() == 2) {
        go([&](const Model &m) { return m.focus_label() == character; });
        model.apply({Op::select, {}, 0, 0});
        ++total;
    }
    CHECK(model.level() == 1 && model.draft() == character, "typed '%s' got '%s'", character.c_str(), model.draft().c_str());
    return total;
}
void run_cost(const JsonValue::Object &entry, const std::string &flat_order) {
    const std::string text = string_or(entry, "text");
    int scan_next = 0, scan_bidi = 0, flat_next = 0, flat_bidi = 0;
    const int n = int(flat_order.size());
    for (const char ch : text) {
        Config config;
        config.mode = Mode::scan;
        scan_next += scan_actions(Model(config), std::string(1, ch), false);
        scan_bidi += scan_actions(Model(config), std::string(1, ch), true);
        const int i = int(flat_order.find(ch));
        flat_next += i + 1;
        flat_bidi += std::min(i, n - i) + 1;
    }
    CHECK(scan_next == int(number_or(entry, "scan_next", -1)), "%s scan_next %d", text.c_str(), scan_next);
    CHECK(scan_bidi == int(number_or(entry, "scan_bidi", -1)), "%s scan_bidi %d", text.c_str(), scan_bidi);
    CHECK(flat_next == int(number_or(entry, "flat_next", -1)), "%s flat_next %d", text.c_str(), flat_next);
    CHECK(flat_bidi == int(number_or(entry, "flat_bidi", -1)), "%s flat_bidi %d", text.c_str(), flat_bidi);
    CHECK(scan_next < flat_next, "%s scan must beat a flat scan", text.c_str());
    std::printf("{\"cost\":\"%s\",\"scan_next\":%d,\"scan_bidi\":%d,\"flat_next\":%d,\"flat_bidi\":%d}\n", text.c_str(), scan_next, scan_bidi, flat_next, flat_bidi);
}

void check_view(const View &view, int W, int H, bool round, const Model &model, const char *what) {
    const double cx = W / 2.0, cy = H / 2.0, radius = std::min(W, H) / 2.0;
    const auto inside = [&](const Box &b, const char *part) {
        if (b.w <= 0 || b.h <= 0) return;
        CHECK(b.x >= 0 && b.y >= 0 && b.x + b.w <= W && b.y + b.h <= H, "%s %s outside viewport %d,%d,%d,%d", what, part, b.x, b.y, b.w, b.h);
        if (!round) return;
        for (const int px : {b.x, b.x + b.w})
            for (const int py : {b.y, b.y + b.h}) {
                const double d = std::hypot(px - cx, py - cy);
                CHECK(d <= radius - 2, "%s %s corner (%d,%d) at %.1f beyond circle %.1f", what, part, px, py, d, radius - 2);
            }
    };
    inside(view.title_box, "title");
    inside(view.draft_box, "draft");
    inside(view.counter_box, "counter");
    inside(view.hint_box, "hint");
    int selected = 0;
    for (size_t i = 0; i < view.cells.size(); ++i) {
        const auto &cell = view.cells[i];
        inside(cell.box, "cell");
        CHECK(!cell.label.empty(), "%s empty label", what);
        CHECK(cell.box.w >= 14 && cell.box.h >= 18, "%s cell '%s' too small %dx%d", what, cell.label.c_str(), cell.box.w, cell.box.h);
        if (i && view.cells[i - 1].box.y == cell.box.y) CHECK(view.cells[i - 1].box.x + view.cells[i - 1].box.w <= cell.box.x, "%s cells overlap", what);
        if (cell.selected) {
            ++selected;
            CHECK(cell.label == model.focus_label(), "%s selected '%s' vs focus '%s'", what, cell.label.c_str(), model.focus_label().c_str());
        }
    }
    CHECK(selected == 1, "%s selected cells %d", what, selected);
    CHECK(!view.draft.empty() && view.draft.back() == '|', "%s draft cursor", what);
}
void run_geometry() {
    struct Size { int w, h; bool round; };
    for (const Size size : {Size{360, 360, true}, Size{0, 0, false}, Size{480, 320, false}, Size{320, 240, false}, Size{240, 240, true}}) {
        const int W = size.w ? size.w : 360, H = size.h ? size.h : 360;
        const bool round = size.w ? size.round : true;
        for (const Mode mode : {Mode::grid, Mode::scan})
            for (const Charset charset : {Charset::text, Charset::password, Charset::hostname, Charset::number}) {
                Config config;
                config.mode = mode;
                config.charset = charset;
                config.secret = charset == Charset::password;
                config.max_length = 20;
                config.initial = "0123456789abcdefgh";
                config.title = "Network name and a very long title that must be truncated";
                Model model(config);
                const Op moves[] = {Op::tick, Op::down, Op::right, Op::select, Op::down, Op::down, Op::next, Op::select, Op::up, Op::left, Op::select, Op::previous};
                for (size_t s = 0; s <= 24; ++s) {
                    const Op move = moves[s % 12];
                    const std::string what = std::string(mode == Mode::grid ? "grid" : "scan") + " charset " + std::to_string(int(charset)) + " " + std::to_string(W) + "x" + std::to_string(H) + " step " + std::to_string(s);
                    check_view(model.layout(size.w, size.h, round, 0, "ab"), W, H, round, model, what.c_str());
                    if (model.outcome() != Outcome::editing) break;
                    model.apply({move, {}, 0, 0});
                }
            }
    }
    // Default viewport (0x0) is the 360x360 round panel.
    Model model({});
    const auto view = model.layout(0, 0, false, 0);
    CHECK(view.title == "Edit value", "default title '%s'", view.title.c_str());
    // Counter appears only near the limit.
    Config near_limit;
    near_limit.max_length = 20;
    near_limit.initial = "abcde";
    CHECK(Model(near_limit).layout(360, 360, true, 0).counter == "5/20", "counter near limit");
    near_limit.max_length = 256;
    CHECK(Model(near_limit).layout(360, 360, true, 0).counter.empty(), "no counter far from limit");
}
void run_small_round_numeric_title() {
    Config config;
    config.charset = Charset::number;
    config.title = "X position mm";
    config.max_length = 5;
    const auto view = Model(config).layout(160, 160, true, 0);
    CHECK(view.title == config.title, "small round numeric entry retains its field and units");
    CHECK(view.title_box.h >= 14, "small round numeric entry has a readable title band");
    CHECK(view.title_box.w >= 100, "small round numeric title has room for the field and units");
    CHECK(view.title_box.y + view.title_box.h <= view.draft_box.y, "numeric title does not overlap its draft");
    CHECK(view.counter == "0/5" && view.counter_box.h >= 14, "numeric entry keeps its length counter readable");
    CHECK(view.draft_box.x + view.draft_box.w <= view.counter_box.x, "numeric counter does not overlap its draft");
    for (const auto &cell : view.cells)
        CHECK(cell.box.h >= 18, "numeric keypad preserves usable key height");
    for (const auto &cell : view.cells)
        if (cell.kind == Kind::cancel) CHECK(cell.box.w >= 24, "numeric Cancel label has room");
    const auto boundary = Model(config).layout(230, 230, true, 0);
    CHECK(boundary.counter_box.h >= 14, "round boundary numeric counter has a readable line");
    for (const auto &cell : boundary.cells)
        CHECK(cell.box.y >= boundary.counter_box.y + boundary.counter_box.h, "round boundary keys clear the counter");
}
void run_modal_prompt_geometry() {
    Config config;
    config.title = "Review the proposed changes.";
    Model normal(config);
    config.wrap_title_on_portrait = true;
    Model modal(config);
    const auto narrow = modal.layout(172, 640, false, 0);
    const auto regular = normal.layout(172, 640, false, 0);
    CHECK(narrow.title == config.title && narrow.title_box.h > regular.title_box.h, "portrait modal prompt wraps");
    CHECK(narrow.title_box.y + narrow.title_box.h < narrow.draft_box.y, "portrait title and draft stay separate");
    for (const auto &cell : narrow.cells)
        CHECK(cell.box.y >= narrow.draft_box.y + narrow.draft_box.h, "portrait key below the draft");
    const auto landscape = modal.layout(640, 172, false, 0);
    CHECK(landscape.title_box.h == normal.layout(640, 172, false, 0).title_box.h, "retain short landscape key space");
}
void run_compact_command_rows() {
    Config config;
    config.charset = Charset::ssid;
    config.initial = "Panel";
    Model model(config);
    const auto grid = model.layout(172, 640, false, 0);
    const auto first_command = grid.cells.size() - 6;
    CHECK(grid.cells[first_command].label == "Esc" && grid.cells[first_command + 3].label == "Space",
          "compact grid preserves flat key order");
    CHECK(grid.cells[first_command].box.y < grid.cells[first_command + 3].box.y, "compact grid wraps commands");
    const auto wrapped_edge = model.layout(255, 208, false, 0);
    CHECK(wrapped_edge.cells[first_command].box.y < wrapped_edge.cells.back().box.y, "last narrow width wraps with enough height");
    const auto wide_edge = model.layout(256, 208, false, 0);
    CHECK(wide_edge.cells[first_command].box.y == wide_edge.cells.back().box.y, "first wider viewport fits one row");
    model.layout(172, 640, false, 0);
    for (size_t i = first_command; i < grid.cells.size(); ++i)
        CHECK(grid.cells[i].box.w >= 32, "compact command %s has enough width", grid.cells[i].label.c_str());

    model.apply({Op::previous, {}, 0, 0});
    CHECK(model.focus_label() == "Done", "linear focus reaches Done");
    model.apply({Op::right, {}, 0, 0});
    CHECK(model.focus_label() == "Space", "Right wraps within the second command row");
    model.apply({Op::up, {}, 0, 0});
    CHECK(model.focus_label() == "Esc", "Up follows the visible command rows");
    const auto landscape = model.layout(640, 172, false, 0);
    CHECK(model.focus_label() == "Esc" && model.draft() == "Panel", "resize preserves the complete edit state");
    CHECK(landscape.cells[first_command].box.y == landscape.cells.back().box.y, "landscape uses one command row");

    auto symbols = model.layout(172, 640, false, 0);
    model.apply({Op::pick, {}, first_command + 2, 0});
    CHECK(model.focus_label() == "abc", "page switch retains the focused toggle");
    symbols = model.layout(172, 640, false, 0);
    CHECK(symbols.cells[symbols.cells.size() - 5].box.y < symbols.cells.back().box.y, "symbol commands wrap too");
    model.apply({Op::pick, {}, symbols.cells.size() - 2, 0});
    CHECK(model.draft() == "Pane" && model.outcome() == Outcome::editing, "touch index still addresses Del");
    model.apply({Op::pick, {}, symbols.cells.size() - 1, 0});
    CHECK(model.outcome() == Outcome::committed, "touch index still addresses Done");

    config.charset = Charset::multiline;
    Model multiline(config);
    const auto lines = multiline.layout(172, 640, false, 0);
    const auto& keys = lines.cells;
    CHECK(keys[keys.size() - 9].box.y < keys[keys.size() - 6].box.y &&
          keys[keys.size() - 6].box.y < keys.back().box.y, "multiline wraps nine commands over three rows");
}
void run_units() {
    CHECK(derive_mode(ControlScheme::cross, false, false) == Mode::grid, "cross grid");
    CHECK(derive_mode(ControlScheme::none, false, false) == Mode::grid, "none grid");
    CHECK(derive_mode(ControlScheme::encoder, false, false) == Mode::scan, "encoder scan");
    CHECK(derive_mode(ControlScheme::two_button, false, true) == Mode::scan, "two-button scan without touch");
    CHECK(derive_mode(ControlScheme::encoder, true, true) == Mode::grid, "touch opening is grid");
    CHECK(derive_mode(ControlScheme::encoder, true, false) == Mode::scan, "button opening is scan");
    CHECK(charset_from("password", false) == Charset::password && charset_from("junk", false) == Charset::text && charset_from("", true) == Charset::number, "charset_from");
    CHECK(valid_text("", 0, Charset::text) && !valid_text("a", 0, Charset::text), "zero limit");
    CHECK(!valid_text(std::string("a\x01"), 8, Charset::text) && !valid_text(std::string("a\x7f"), 8, Charset::text), "control characters refused");
    CHECK(valid_text("\xC3\xA9", 1, Charset::ssid) && !valid_text("\xC3\xA9", 1, Charset::hostname), "hostname is ASCII only");
    CHECK(!valid_text(std::string("\xC3"), 8, Charset::text) && !valid_text("\xF0\x9F\x98", 8, Charset::text), "truncated sequences refused");
    std::string text = "a\xF0\x9F\x98\x80";
    erase_last_scalar(text);
    CHECK(text == "a", "erase removes a whole 4-byte scalar");
    // Mode switch keeps the draft and restarts navigation.
    Config config;
    config.initial = "keep";
    Model model(config);
    model.apply({Op::down, {}, 0, 0});
    model.set_mode(Mode::scan);
    CHECK(model.draft() == "keep" && model.mode() == Mode::scan && model.level() == 1 && model.focus_label() == "abc", "set_mode keeps draft");
    model.set_mode(Mode::grid);
    CHECK(model.focus_label() == "1", "grid cursor restarts");
    // Key counts per mode.
    Model grid({}), scan([] { Config c; c.mode = Mode::scan; return c; }());
    CHECK(grid.key_count() == 45 && scan.key_count() == 26, "key counts grid %zu scan %zu", grid.key_count(), scan.key_count());
}
void run_multiline() {
    for (auto mode : {Mode::grid, Mode::scan}) {
        Config config;
        config.mode = mode;
        config.charset = Charset::multiline;
        config.max_length = 32768;
        config.initial = "First line";
        Model model(config);
        if (mode == Mode::scan) {
            for (size_t step = 0; step < model.key_count() && model.focus_label() != "New line"; ++step)
                model.apply({Op::next, {}, 0, 0});
            CHECK(model.focus_label() == "New line", "physical focus reaches the line break key");
            model.apply({Op::select, {}, 0, 0});
        } else {
            const auto view = model.layout(360, 360, true, 0);
            const auto key = std::find_if(view.cells.begin(), view.cells.end(), [](const Cell& cell) { return cell.label == "Enter"; });
            CHECK(key != view.cells.end(), "touch grid exposes the line break key");
            if (key != view.cells.end()) model.apply({Op::pick, {}, size_t(key - view.cells.begin()), 0});
        }
        model.apply({Op::text, "Second line", 0, 0});
        CHECK(model.draft() == "First line\nSecond line", "multiline prompt retains a line break");
        for (const auto& view : {model.layout(360, 360, true, 0), model.layout(640, 172, false, 0)}) {
            CHECK(view.draft == "First line\nSecond line|", "two complete short draft lines remain visible");
            CHECK(view.draft_box.h >= 42 && view.draft_box.y + view.draft_box.h <= view.cells.front().box.y,
                  "the multiline draft area leaves room for the keyboard");
        }
        model.apply({Op::replace, std::string(32768, 'x'), 0, 0});
        model.apply({Op::text, "\n", 0, 0});
        CHECK(model.draft().size() == 32768, "multiline prompt has a 32 KiB byte limit");
        const auto move = [&](Kind kind, const char* label) {
            if (mode == Mode::scan) {
                for (size_t step = 0; step < model.key_count() && model.focus_label() != label; ++step)
                    model.apply({Op::next, {}, 0, 0});
                CHECK(model.focus_label() == label, "scan exposes the cursor command");
                model.apply({Op::select, {}, 0, 0});
            } else {
                const auto view = model.layout(360, 360, true, 0);
                const auto key = std::find_if(view.cells.begin(), view.cells.end(), [kind](const Cell& cell) { return cell.kind == kind; });
                CHECK(key != view.cells.end(), "grid exposes the cursor command");
                if (key != view.cells.end()) model.apply({Op::pick, {}, size_t(key - view.cells.begin()), 0});
            }
        };
        model.apply({Op::replace, "First\nöZ", 0, 0});
        move(Kind::cursor_left, "Cursor left");
        move(Kind::cursor_left, "Cursor left");
        CHECK(model.layout(360, 360, true, 0).draft == "First\n|öZ", "cursor remains visible at a UTF-8 boundary");
        model.apply({Op::text, "A", 0, 0});
        move(Kind::cursor_right, "Cursor right");
        model.apply({Op::backspace, {}, 0, 0});
        CHECK(model.draft() == "First\nAZ", "insertion and backspace preserve the rest of a multiline prompt");
    }
    CHECK(!valid_text("First\nSecond", 256, Charset::text), "single-line fields keep their original validation");
}
} // namespace

int main(int argc, char **argv) {
    const std::string path = argc > 1 ? argv[1] : "contracts/fixtures/entry-screen-v0.1.jsonl";
    std::ifstream file(path);
    CHECK(file.good(), "fixture %s readable", path.c_str());
    std::string line, flat_order;
    size_t cases = 0, costs = 0;
    std::vector<JsonValue> cost_rows;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        const auto parsed = smoothie_control::detail::parse_json_text(line);
        CHECK(parsed.ok, "fixture line parse: %s", line.substr(0, 40).c_str());
        if (!parsed.ok) continue;
        const auto &entry = object_of(parsed.value);
        const std::string kind = string_or(entry, "kind");
        if (kind == "flat_order") flat_order = string_or(entry, "order");
        else if (kind == "case") { run_case(entry); ++cases; }
        else if (kind == "cost") cost_rows.push_back(parsed.value);
        else CHECK(false, "unknown fixture kind %s", kind.c_str());
    }
    for (const auto &row : cost_rows) { run_cost(object_of(row), flat_order); ++costs; }
    CHECK(cases >= 25 && costs >= 4 && flat_order.size() == 95, "fixture coverage cases=%zu costs=%zu order=%zu", cases, costs, flat_order.size());
    run_geometry();
    run_small_round_numeric_title();
    run_compact_command_rows();
    run_modal_prompt_geometry();
    run_units();
    run_multiline();
    std::printf("{\"suite\":\"entry\",\"cases\":%zu,\"cost_rows\":%zu,\"checks\":%d,\"failures\":%d}\n", cases, costs, checks, failures);
    return failures ? 1 : 0;
}
