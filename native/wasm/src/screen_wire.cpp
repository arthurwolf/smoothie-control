// Wire form of decoded screens: the TS `ScreenDefinition` is the authored JSON tree with library components
// expanded, actions and change triggers normalized, svg markup turned into draw items and the YAML source
// locations attached. The native structs are a flattened engine model that cannot express that tree, so the
// wire form is built from the authored document after the native decoder has validated it. Validation and
// errors always come from the native decoder; this file only shapes already-valid content.
#include "screen_wire.hpp"
#include "../../core/src/internal.hpp"
#include "../../core/src/components.hpp"
#include "../../core/src/draw.hpp"

namespace smoothie_control::wire {
namespace {
constexpr const char* kPrimitiveKinds[] = {"container", "text", "image", "icon", "button", "value", "progress", "toggle",
                                           "number_input", "text_input", "list", "canvas", "svg"};

bool is_primitive(const std::string& kind) {
    for (const char* primitive : kPrimitiveKinds) {
        if (kind == primitive) return true;
    }
    return false;
}

const Object* as_object(const JsonValue* value) { return value ? std::get_if<Object>(&value->data) : nullptr; }
const Array* as_array(const JsonValue* value) { return value ? std::get_if<Array>(&value->data) : nullptr; }

/** `{expr: "..."}` with exactly that one member: an event-time expression. */
const std::string* expression_text(const JsonValue* value) {
    const auto* object = as_object(value);
    if (!object || object->size() != 1) return nullptr;
    const auto found = object->find("expr");
    return found == object->end() ? nullptr : std::get_if<std::string>(&found->second.data);
}

/** Authored members without the native expansion metadata key. */
Object authored_members(const Object& value) {
    Object out = value;
    out.erase(detail::kMetaKey);
    return out;
}

JsonValue intent_wire(const JsonValue& intent, Object& expressions) {
    // Numeric intent fields that may carry `{expr}`; the placeholder keeps the intent valid until evaluation.
    static const std::map<std::string, Object> kExpressionFields = {
        {"jog", {{"delta", 0.0}, {"feed_rate", 1.0}}}, {"set_output", {{"value", 0.0}, {"output_id", "x"}, {"unit", "x"}}},
        {"console_command", {{"text", "x"}}}, {"job_select", {{"path", "x"}}}, {"job_move", {{"path","x"},{"target","y"}}}, {"job_delete", {{"path","x"}}}, {"home", {{"axes", Array{"X"}}}},
        {"query", {{"query_kind", "x"}}}, {"set_override", {{"percent", 100.0}}}, {"set_babystep", {{"delta", 0.01}}},
        {"set_z_offset", {{"value", 0.0}}}, {"set_tool", {{"tool", 0.0}}}, {"set_work_offset", {{"index", 1.0}}},
    };
    const auto* object = as_object(&intent);
    if (!object) return intent;
    Object plain = *object;
    const auto table = kExpressionFields.find(string_member(intent, "kind"));
    if (table == kExpressionFields.end()) return plain;
    for (const auto& [field, placeholder] : table->second) {
        const auto* text = expression_text(member(intent, field));
        if (!text) continue;
        expressions[field] = *text;
        plain[field] = placeholder;
    }
    return plain;
}

JsonValue action_wire(const JsonValue& authored, std::size_t depth);

JsonValue actions_wire(const JsonValue* authored, std::size_t depth = 0) {
    Array out;
    if (const auto* items = as_array(authored)) {
        for (const auto& item : *items) out.push_back(action_wire(item, depth));
    }
    return out;
}

JsonValue action_wire(const JsonValue& authored, std::size_t depth) {
    const std::string kind = string_member(authored, "kind");
    Object out{{"kind", kind}};
    const auto copy = [&](const char* key) {
        if (const auto* value = member(authored, key)) out[key] = *value;
    };
    if (kind == "navigate") {
        const auto target = normalize_content_path(string_member(authored, "target"));
        out["target"] = target.ok ? target.value : string_member(authored, "target");
        out["mode"] = string_member(authored, "mode", "push");
        copy("arguments");
    } else if (kind == "set_state" || kind == "set_setting") {
        if (kind == "set_state") copy("scope");
        copy("key");
        const auto* value = member(authored, "value");
        const auto* explicit_expression = member(authored, "value_expr");
        const auto* expression = explicit_expression ? std::get_if<std::string>(&explicit_expression->data) : expression_text(value);
        if (expression) {
            out["value"] = nullptr;
            out["value_expr"] = *expression;
        } else {
            out["value"] = value ? *value : JsonValue();
        }
    } else if (kind == "gesture") {
        copy("action");
    } else if (kind == "run_plugin") {
        out["plugin_id"] = string_member(authored, "plugin_id");
        out["entry"] = string_member(authored, "entry");
        copy("payload");
    } else if (kind == "machine_request") {
        Object expressions;
        const auto* intent = member(authored, "intent");
        out["intent"] = intent ? intent_wire(*intent, expressions) : JsonValue();
        if (!expressions.empty()) out["expressions"] = std::move(expressions);
    } else if (kind == "play_sound") {
        if (const auto* asset = member(authored, "asset"); asset && !string_member(authored, "asset").empty()) out["asset"] = *asset;
        if (const auto* tone = member(authored, "tone")) {
            Object normalized;
            normalized["frequency_hz"] = number_member(*tone, "frequency_hz").value_or(0);
            normalized["duration_ms"] = number_member(*tone, "duration_ms").value_or(0);
            out["tone"] = std::move(normalized);
        }
    } else if (kind == "show_dialog") {
        const auto* dialog = as_object(member(authored, "dialog"));
        Object normalized = dialog ? *dialog : Object{};
        if (!normalized.count("cancelable")) normalized["cancelable"] = false;
        out["dialog"] = std::move(normalized);
    } else if (kind == "close_dialog") {
        out["dialog_id"] = string_member(authored, "dialog_id");
        copy("result");
    } else if (kind == "start_timer" || kind == "cancel_timer") {
        copy("key");
        if (kind == "start_timer") {
            copy("delay_ms");
            if (bool_member(authored, "repeat")) out["repeat"] = true;
            const auto then = actions_wire(member(authored, "then"), depth + 1);
            if (!std::get<Array>(then.data).empty()) out["then"] = then;
        }
    }
    if (const auto* condition = member(authored, "if")) out["if"] = *condition;
    return out;
}

JsonValue triggers_wire(const JsonValue* authored) {
    Array out;
    if (const auto* items = as_array(authored)) {
        for (const auto& item : *items) {
            Object trigger{{"id", string_member(item, "id")}, {"watch", string_member(item, "watch")}, {"then", actions_wire(member(item, "then"))}};
            if (bool_member(item, "initial")) trigger["initial"] = true;
            out.emplace_back(std::move(trigger));
        }
    }
    return out;
}

JsonValue part_length_json(const PartLength& length) { return length.is_token ? JsonValue(length.token) : JsonValue(length.value); }

JsonValue part_style_json(const PartStyle& style) {
    Object out;
    put_optional(out, "background", style.background);
    put_optional(out, "foreground", style.foreground);
    put_optional(out, "border_color", style.border_color);
    put_optional(out, "text_role", style.text_role);
    if (style.border_width) out["border_width"] = part_length_json(*style.border_width);
    if (style.radius) out["radius"] = part_length_json(*style.radius);
    if (style.opacity) out["opacity"] = *style.opacity;
    if (style.edges) {
        Array rings;
        for (const auto& ring : *style.edges) rings.push_back(Object{{"top_left", ring.top_left}, {"bottom_right", ring.bottom_right}, {"width", ring.width}});
        out["edges"] = std::move(rings);
    }
    if (style.backdrop_blur) out["backdrop_blur"] = *style.backdrop_blur;
    if (style.brackets) out["brackets"] = Object{{"size", style.brackets->size}, {"width", style.brackets->width}, {"inset", style.brackets->inset}, {"color", style.brackets->color}};
    if (style.text_shadows) {
        Array shadows;
        for (const auto& shadow : *style.text_shadows)
            shadows.push_back(Object{{"x", shadow.x}, {"y", shadow.y}, {"blur", shadow.blur}, {"spread", shadow.spread}, {"color", shadow.color}});
        out["text_shadows"] = std::move(shadows);
    }
    if (style.shadows) {
        Array shadows;
        for (const auto& shadow : *style.shadows)
            shadows.push_back(Object{{"x", shadow.x}, {"y", shadow.y}, {"blur", shadow.blur}, {"spread", shadow.spread}, {"color", shadow.color}});
        out["shadows"] = std::move(shadows);
    }
    return out;
}

JsonValue origin_json(const ComponentOrigin& origin) {
    Object out{{"kind", origin.kind}, {"part", origin.part}};
    put_optional(out, "variant", origin.variant);
    if (origin.parts) {
        Object parts;
        for (const auto& [name, style] : *origin.parts) parts[name] = part_style_json(style);
        out["parts"] = std::move(parts);
    }
    return out;
}

struct Walk {
    const Limits& limits;
    detail::ExpansionState* expansion;
};

std::string pointer_of(const Walk& walk, const JsonValue& child, const std::string& computed) {
    if (!walk.expansion) return computed;
    const auto meta = detail::node_meta(*walk.expansion, child);
    return meta.pointer ? *meta.pointer : computed;
}

JsonValue node_wire(const JsonValue& value, const Walk& walk, const std::string& pointer) {
    const std::string kind = string_member(value, "kind");
    if (walk.expansion && !is_primitive(kind) && detail::is_library_kind(*walk.expansion, kind)) {
        const auto level = detail::node_meta(*walk.expansion, value).level;
        auto expanded = detail::expand_component(value, pointer, level, *walk.expansion);
        if (!expanded.ok) return JsonValue();
        return node_wire(expanded.value, walk, pointer_of(walk, expanded.value, pointer));
    }
    const auto* authored = as_object(&value);
    Object out = authored ? authored_members(*authored) : Object{};
    if (kind == "svg") {
        if (const auto* markup = member(value, "markup"); markup && std::holds_alternative<std::string>(markup->data)) {
            const auto parsed = detail::parse_svg(std::get<std::string>(markup->data), walk.limits);
            out.erase("markup");
            out["draw"] = parsed.value.items;
            out["view_box"] = Array{parsed.value.view_box[0], parsed.value.view_box[1], parsed.value.view_box[2], parsed.value.view_box[3]};
            out["fit"] = parsed.value.fit;
        }
    }
    Object events;
    if (const auto* authored_events = as_object(member(value, "events"))) {
        for (const auto& [event, actions] : *authored_events) events[event] = actions_wire(&actions);
    }
    out["events"] = std::move(events);
    const auto triggers = triggers_wire(member(value, "on_change"));
    if (!std::get<Array>(triggers.data).empty()) out["on_change"] = triggers;
    if (const auto* children = as_array(member(value, "children")); children && !children->empty()) {
        Array decoded;
        for (const auto& child : *children) {
            const auto location = pointer_of(walk, child, pointer + "/children/" + std::to_string(decoded.size()));
            if (member(child, "repeat")) {
                // Validation already accepted the template. Expand before interpreting its component kind.
                const auto copies = detail::repeat_copies(child);
                for (const auto& copy : copies.value) decoded.push_back(node_wire(copy, walk, location));
            } else {
                decoded.push_back(node_wire(child, walk, location));
            }
        }
        out["children"] = std::move(decoded);
    }
    if (walk.expansion) {
        const auto meta = detail::node_meta(*walk.expansion, value);
        if (meta.origin) out["component"] = origin_json(*meta.origin);
    }
    return out;
}

JsonValue location_json(const SourceLocation& location) {
    Object out{{"path", location.path}, {"byte_offset", double(location.byte_offset)}, {"source_line", double(location.source_line)},
               {"source_column", double(location.source_column)}};
    if (location.end_byte_offset) out["end_byte_offset"] = double(*location.end_byte_offset);
    if (location.end_line) out["end_line"] = double(*location.end_line);
    if (location.end_column) out["end_column"] = double(*location.end_column);
    return out;
}
}

JsonValue screen_wire(const JsonValue& authored, const Limits& limits, const ComponentRegistry* registry) {
    detail::ExpansionPtr expansion;
    if (registry && registry->count() > 0) expansion = detail::create_expansion_state(*registry, limits);
    const Walk walk{limits, expansion.get()};
    const auto* screen = as_object(&authored);
    Object out = screen ? *screen : Object{};
    const auto* root = member(authored, "root");
    out["root"] = node_wire(root ? *root : JsonValue(), walk, "/root");
    Array variants;
    if (const auto* authored_variants = as_array(member(authored, "variants"))) {
        for (const auto& item : *authored_variants) {
            const auto* variant = as_object(&item);
            Object normalized = variant ? *variant : Object{};
            const auto* variant_root = member(item, "root");
            normalized["root"] = node_wire(variant_root ? *variant_root : JsonValue(), walk, "/variants/" + std::to_string(variants.size()) + "/root");
            variants.emplace_back(std::move(normalized));
        }
    }
    out["variants"] = std::move(variants);
    const auto triggers = triggers_wire(member(authored, "on_change"));
    if (!std::get<Array>(triggers.data).empty()) out["on_change"] = triggers;
    // Component instances contribute `<id>.<name>` defaults; authored values win.
    for (const char* scope : {"state_defaults", "session_defaults"}) {
        Object merged;
        if (expansion) {
            merged = scope == std::string("state_defaults") ? detail::expansion_state_defaults(*expansion) : detail::expansion_session_defaults(*expansion);
        }
        if (const auto* authored_defaults = as_object(member(authored, scope))) {
            for (const auto& [key, value] : *authored_defaults) merged[key] = value;
        }
        if (!merged.empty()) out[scope] = std::move(merged);
    }
    out["on_enter"] = actions_wire(member(authored, "on_enter"));
    out["on_leave"] = actions_wire(member(authored, "on_leave"));
    return out;
}

JsonValue source_locations_json(const std::map<std::string, SourceLocation>& locations) {
    Object out;
    for (const auto& [pointer, location] : locations) out[pointer] = location_json(location);
    return out;
}
}
