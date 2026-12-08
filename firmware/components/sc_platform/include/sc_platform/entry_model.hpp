#pragma once
// Text entry screen state machine (host chrome, DESIGN.md section 1 "Entry screen modes").
// Pure C++17: no LVGL, no Renderer. The TypeScript twin is
// packages/browser-platform/src/input/entry_model.ts; both are driven by the shared fixture
// contracts/fixtures/entry-screen-v0.1.jsonl and must stay identical in behaviour.
#include "smoothie_control/contracts.hpp"
#include <cstdint>
#include <string>
#include <vector>
namespace smoothie_control::platform::entry {
enum class Mode { grid, scan };
enum class Charset { text, ssid, password, hostname, number, multiline };
enum class Op { next, previous, select, up, down, left, right, back, backspace, done, text, replace, pick, tick };
enum class Outcome { editing, committed, cancelled };
enum class Shift { off, once, lock };
enum class Kind { character, space, backspace, done, cancel, shift, page, group, back, cursor_left, cursor_right };

struct Config {
    Mode mode = Mode::grid;
    Charset charset = Charset::text;
    bool secret = false;
    size_t max_length = 256; // Unicode scalars, also subject to the charset's byte limit.
    std::string title, initial;
    bool wrap_title_on_portrait = false;
};
struct Step {
    Op op = Op::tick;
    std::string text;
    size_t index = 0;
    int64_t now_ms = 0;
};
struct Box {
    int x = 0, y = 0, w = 0, h = 0;
};
struct Cell {
    std::string label;
    Box box;
    bool selected = false;
    Kind kind = Kind::character;
};
// Everything a host paints. Geometry comes only from the model.
struct View {
    std::string title, draft, counter, hint;
    Box title_box, draft_box, counter_box, hint_box;
    std::vector<Cell> cells;
    int level = 1;
    Mode mode = Mode::grid;
};

constexpr int64_t reveal_ms = 1000;
// Scan only when the controls cannot move in 2D and the user is not touching: encoder/two-button without
// touch; with touch present the opening gesture decides (touch = grid, buttons/wheel = scan).
Mode derive_mode(smoothie_control::ControlScheme scheme, bool touch_present, bool opened_by_pointer);
Charset charset_from(const std::string &name, bool numeric_input);
bool valid_text(const std::string &text, size_t max_scalars, Charset charset);
size_t scalar_count(const std::string &text);
void erase_last_scalar(std::string &text);

class Model {
    struct Key {
        std::string label, text;
        Kind kind = Kind::character;
        int weight = 10;
    };
    struct Entry {
        std::string label, text;
        std::vector<std::string> chars;
        Kind kind = Kind::group;
    };
    Config cfg_;
    std::string draft_;
    size_t draft_cursor_ = 0;
    Mode mode_;
    Outcome outcome_ = Outcome::editing;
    int64_t reveal_until_ = 0;
    unsigned page_ = 0;
    Shift shift_ = Shift::off;
    bool compact_command_rows_ = false;
    size_t row_ = 0, col_ = 0;
    int level_ = 1;
    size_t group_ = 0, item_ = 0;
    std::vector<std::vector<Key>> grid_rows() const;
    std::vector<Entry> scan_entries() const;
    void append(const std::string &text, int64_t now_ms);
    void backspace();
    void move_draft_cursor(Kind direction);
    void activate_key(const Key &key, int64_t now_ms);
    void activate_leaf(Kind kind, const std::string &text, int64_t now_ms);
    size_t nearest(const std::vector<Key> &from, size_t from_col, const std::vector<Key> &to) const;
    void clamp_cursor();

  public:
    explicit Model(Config config);
    void apply(const Step &step);
    void set_mode(Mode mode);
    void set_viewport(int width, int height, bool round);
    const std::string &draft() const { return draft_; }
    Outcome outcome() const { return outcome_; }
    Mode mode() const { return mode_; }
    int level() const { return level_; }
    const Config &config() const { return cfg_; }
    // Masked text (secret fields show one bullet per scalar, the last typed one revealed for reveal_ms).
    std::string visible_draft(int64_t now_ms) const;
    bool reveal_active(int64_t now_ms) const { return cfg_.secret && now_ms < reveal_until_; }
    // Entries on screen at the current level: grid keys of the page, or scan entries of the current level.
    size_t key_count() const;
    // Label of the focused key/group/character, and the characters a focused scan group opens.
    std::string focus_label() const;
    std::string focus_chars() const;
    View layout(int width, int height, bool round, int64_t now_ms, const std::string &preedit = {});
};
} // namespace smoothie_control::platform::entry
