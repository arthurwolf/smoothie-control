// The caller owns a value snapshot. No Wasm handles, retained passwords or disposal protocol.
#include "handlers.hpp"
#include <smoothie_control/entry_model.ipp>

namespace smoothie_control::platform::entry {
using namespace wire;
struct BrowserState {
    static JsonValue box(Box b) {
        return Object{{"x", b.x}, {"y", b.y}, {"w", b.w}, {"h", b.h}};
    }
    static JsonValue view(const View& v) {
        constexpr const char* names[] = {"character","space","backspace","done","cancel","shift","page","group","back","cursor_left","cursor_right"};
        Array cells;
        for (const auto& k : v.cells)
            cells.emplace_back(Object{{"label",k.label},{"kind",names[int(k.kind)]},{"box",box(k.box)},{"selected",k.selected},{"active",k.active}});
        return Object{{"cells",std::move(cells)},{"mode",v.mode == Mode::grid ? "grid":"scan"},{"level",v.level},
            {"draft",v.draft},{"title",v.title},{"counter",v.counter},{"hint",v.hint},{"title_box",box(v.title_box)},
            {"draft_box",box(v.draft_box)},{"counter_box",box(v.counter_box)},{"hint_box",box(v.hint_box)}};
    }
    static JsonValue run(const JsonValue& args) {
        auto number = [&](const char* name, double maximum = 65535.) {
            return std::clamp(number_member(args,name).value_or(0.), 0., maximum);
        };
        Config cfg;
        cfg.title = string_member(args,"title");
        cfg.secret = bool_member(args,"secret");
        cfg.max_length = size_t(number("max_length"));
        cfg.initial = string_member(args,"draft");
        cfg.mode = string_member(args,"mode") == "scan" ? Mode::scan : Mode::grid;
        const auto charset = string_member(args,"charset");
        cfg.charset = charset == "multiline" ? Charset::multiline : charset_from(charset,false);
        Model m(std::move(cfg));
        m.page_ = unsigned(number("page",m.cfg_.charset == Charset::hostname ? 1 : 2));
        m.shift_ = Shift(int(number("shift",2)));
        m.shape_ = Model::Shape(int(number("shape",5)));
        m.row_ = size_t(number("row")); m.col_ = size_t(number("col"));
        m.clamp_cursor();
        m.group_ = size_t(number("group"));
        if (m.mode_ == Mode::scan) {
            const auto entries = m.scan_entries();
            if (m.group_ >= entries.size()) m.group_ = 0;
            const auto& group = entries[m.group_];
            if (number("level") == 2 && group.kind == Kind::group) {
                m.level_ = 2;
                m.item_ = size_t(number("item",double(group.chars.size())));
            }
        }
        m.reveal_until_ = int64_t(number("until",9e15));
        if (member(args,"cursor")) {
            m.draft_cursor_ = size_t(number("cursor",double(m.draft_.size())));
            while (m.draft_cursor_ && m.draft_cursor_ < m.draft_.size() && (m.draft_[m.draft_cursor_] & 0xc0) == 0x80) --m.draft_cursor_;
        }
        const int64_t now = int64_t(number("now_ms",9e15));
        const auto op = string_member(args,"op");
        if (op == "viewport") m.set_viewport(int(number("width")),int(number("height")),bool_member(args,"round"));
        if (op == "layout") return success_json(view(m.layout(int(number("width")),int(number("height")),bool_member(args,"round"),now,string_member(args,"preedit"))));
        if (op == "visible") return success_json(m.visible_draft(now));
        if (op == "focus") return success_json(m.focus_label());
        if (op == "chars") return success_json(m.focus_chars());
        if (op == "count") return success_json(int(m.key_count()));
        if (op == "switch") m.set_mode(m.mode_);
        constexpr const char* operations[] = {"next","previous","select","up","down","left","right","back","backspace","done","text","replace","pick","tick"};
        for (size_t i = 0; i < std::size(operations); ++i)
            if (op == operations[i]) m.apply({Op(i),string_member(args,"text"),size_t(number("index")),now});
        return success_json(Object{{"draft",m.draft_},{"cursor",int(m.draft_cursor_)},{"level",m.level_},{"group",int(m.group_)},
            {"item",int(m.item_)},{"row",int(m.row_)},{"col",int(m.col_)},{"shape",int(m.shape_)},{"shift",int(m.shift_)},
            {"page",int(m.page_)},{"until",double(m.reveal_until_)},{"mode",m.mode_ == Mode::grid ? "grid":"scan"},
            {"outcome",m.outcome_ == Outcome::editing ? "editing" : m.outcome_ == Outcome::committed ? "committed" : "cancelled"}});
    }
};
}
namespace smoothie_control::wire {
void register_entry_handlers(HandlerTable& table) { table.add("entry",platform::entry::BrowserState::run); }
}
