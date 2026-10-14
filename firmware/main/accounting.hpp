#pragma once
#include <algorithm>
#include <smoothie_control/contracts.hpp>
namespace smoothie_control::platform::accounting {
// Conservative retained-payload accounting, including container allocation
// slack and map nodes. Saturation bounds arithmetic even for hostile trees.
constexpr size_t ceiling = 16 * 1024 * 1024;
inline size_t sum(size_t a, size_t b) {
    return a >= ceiling || b >= ceiling - a ? ceiling : a + b;
}
inline size_t text(const std::string &s) {
    return sum(64, s.capacity());
}
inline size_t json(const JsonValue &v, unsigned depth = 0);
inline size_t object(const JsonValue::Object &o, unsigned depth = 0) {
    size_t n = 0;
    for (auto &x : o)
        n = sum(n, sum(96 + text(x.first), json(x.second, depth + 1)));
    return n;
}
inline size_t json(const JsonValue &v, unsigned depth) {
    if (depth > 64)
        return ceiling;
    size_t n = sizeof(v);
    if (auto s = std::get_if<std::string>(&v.data))
        return sum(n, text(*s));
    if (auto a = std::get_if<JsonValue::Array>(&v.data)) {
        n = sum(n, a->capacity() * sizeof(JsonValue));
        for (auto &x : *a)
            n = sum(n, json(x, depth + 1));
    }
    if (auto o = std::get_if<JsonValue::Object>(&v.data))
        n = sum(n, object(*o, depth));
    return n;
}
inline size_t error(const ScError &e) {
    return sum(256 + text(e.code) + text(e.message), object(e.details));
}
inline size_t result(const Result<JsonValue> &r) {
    return sum(json(r.value), error(r.error));
}
inline size_t intent(const MachineIntent &i) {
    size_t n =
        sizeof(i) + text(i.text) + text(i.path) + text(i.axis) + text(i.unit) + text(i.output_id) + text(i.query_kind);
    for (auto &x : i.axes)
        n = sum(n, text(x));
    return n;
}
inline size_t input(const InputEvent &i) {
    size_t n = sizeof(i) + text(i.key) + text(i.text) + text(i.node_id) + text(i.item_key);
    for (auto &x : i.modifiers)
        n = sum(n, text(x));
    return n;
}
inline size_t dialog(const DialogDefinition &d) {
    size_t n = sizeof(d) + text(d.id) + text(d.text);
    for (auto &c : d.choices)
        n = sum(n, 64 + text(c.id) + text(c.label));
    return n;
}
inline size_t action(const Action &a) {
    size_t n = sizeof(a) + text(a.target) + text(a.key) + text(a.plugin_id) + text(a.entry) + text(a.dialog_id) +
               json(a.value) + intent(a.intent) + dialog(a.dialog);
    if (a.payload)
        n = sum(n, json(*a.payload));
    if (a.result)
        n = sum(n, json(*a.result));
    if (a.asset)
        n = sum(n, text(*a.asset));
    return n;
}
inline size_t draw(const DrawPrimitive &d) {
    return sum(sizeof(d) + text(d.color) + text(d.text) + text(d.text_role) + text(d.asset),
               d.points.capacity() * sizeof(Point));
}
inline size_t node(const NodeDefinition &v, unsigned depth = 0) {
    if (depth > 64)
        return ceiling;
    // Fixed allowance covers style, accessibility, bindings and source strings;
    // variable authored values and descendants are accounted individually.
    size_t n = sizeof(v) + text(v.id) + object(v.extensions);
    for (auto *s : {&v.text, &v.placeholder, &v.asset, &v.selected_key, &v.visible_when, &v.enabled_when, &v.a11y.label,
                    &v.a11y.description, &v.a11y.disabled_reason, &v.style.foreground, &v.style.background,
                    &v.style.border_color, &v.style.text_role})
        if (*s)
            n = sum(n, text(**s));
    if (v.value)
        n = sum(n, json(*v.value));
    for (auto &b : v.bindings)
        n = sum(n, 96 + text(b.first) + text(b.second));
    for (auto &e : v.events) {
        n = sum(n, 96 + text(e.first));
        for (auto &a : e.second)
            n = sum(n, action(a));
    }
    for (auto &item : v.items) {
        n = sum(n, 128 + text(item.key) + text(item.text));
        if (item.value)
            n = sum(n, json(*item.value));
    }
    for (auto &d : v.draw)
        n = sum(n, draw(d));
    for (auto &c : v.children)
        n = sum(n, node(c, depth + 1));
    return n;
}
inline size_t screen(const ScreenDefinition &s) {
    size_t n = sizeof(s) + text(s.id) + node(s.root) + object(s.extensions) + object(s.state_defaults);
    for (auto &v : s.variants)
        n = sum(n, node(v.root));
    for (auto &a : s.on_enter)
        n = sum(n, action(a));
    for (auto &a : s.on_leave)
        n = sum(n, action(a));
    for (auto &l : s.source_locations)
        n = sum(n, 192 + text(l.first) + text(l.second.path));
    if (s.title)
        n = sum(n, text(*s.title));
    if (s.theme)
        n = sum(n, text(*s.theme));
    if (s.initial_focus)
        n = sum(n, text(*s.initial_focus));
    return n;
}
inline size_t theme(const ThemeTokens &t) {
    size_t n = sizeof(t) + text(t.id) + text(t.focus.color) + text(t.states.busy_label) + text(t.states.error_label);
    for (auto &x : t.colors)
        n = sum(n, 96 + text(x.first) + text(x.second));
    for (auto &x : t.text)
        n = sum(n, 128 + text(x.first));
    for (auto *m : {&t.spacing, &t.radii, &t.borders, &t.sizing})
        for (auto &x : *m)
            n = sum(n, 96 + text(x.first));
    return n;
}
inline size_t manifest(const PackageManifest &m) {
    size_t n = sizeof(m) + text(m.package_id) + text(m.package_version) + text(m.entry_screen);
    for (auto &f : m.files)
        n = sum(n, 128 + text(f.path) + text(f.sha256) + text(f.media_type));
    for (auto &p : m.plugins) {
        n = sum(n, 128 + text(p.id) + text(p.wasm_path));
        for (auto &s : p.permissions)
            n = sum(n, text(s));
        for (auto &l : p.limits)
            n = sum(n, 96 + text(l.first));
    }
    for (auto &s : m.required_capabilities)
        n = sum(n, text(s));
    return n;
}
inline size_t snapshot(const MachineSnapshot &s) {
    size_t n = sizeof(s) + text(s.machine_state) + text(s.job.state);
    if (s.job.path)
        n = sum(n, text(*s.job.path));
    for (auto *m : {&s.axes, &s.outputs, &s.temperatures, &s.machine_axes, &s.work_axes})
        for (auto &x : *m)
            n = sum(n, 160 + text(x.first) + text(x.second.unit));
    for (auto *m : {&s.homed, &s.endstops})
        for (auto &x : *m)
            n = sum(n, 96 + text(x.first) + text(x.second));
    for (auto &x : s.capabilities)
        n = sum(n, 96 + text(x.first));
    for (auto &a : s.alarms)
        n = sum(n, 128 + text(a.code) + text(a.message));
    return n;
}
inline size_t frame(const RenderFrame &f) {
    size_t n = sizeof(f) + f.dirty_regions.capacity() * sizeof(Rect);
    if (f.theme_tokens)
        n = sum(n, theme(*f.theme_tokens));
    for (auto &v : f.nodes) {
        n = sum(n, 2048 + text(v.id));
        if (v.text)
            n = sum(n, text(*v.text));
        if (v.value)
            n = sum(n, json(*v.value));
        for (auto &d : v.draw)
            n = sum(n, draw(d));
        for (auto &item : v.list_items) {
            n = sum(n, 128 + text(item.key) + text(item.text));
            if (item.value)
                n = sum(n, json(*item.value));
        }
        for (auto &k : v.list_keys)
            n = sum(n, text(k));
    }
    return n;
}
} // namespace smoothie_control::platform::accounting
