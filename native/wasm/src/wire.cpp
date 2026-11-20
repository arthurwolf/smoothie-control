#include "wire.hpp"
#include "../../core/src/internal.hpp"
#include <array>
#include <cmath>
#include <cstdio>

namespace smoothie_control::wire {
namespace {
void write_string(std::string& out, const std::string& text) {
    out += '"';
    for (unsigned char c : text) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        default:
            if (c < 0x20) {
                char escape[8];
                std::snprintf(escape, sizeof escape, "\\u%04x", unsigned(c));
                out += escape;
            } else {
                out += char(c);
            }
        }
    }
    out += '"';
}

void write_value(std::string& out, const JsonValue& value) {
    std::visit([&](const auto& item) {
        using T = std::decay_t<decltype(item)>;
        if constexpr (std::is_same_v<T, std::nullptr_t>) out += "null";
        else if constexpr (std::is_same_v<T, bool>) out += item ? "true" : "false";
        else if constexpr (std::is_same_v<T, double>) {
            // JSON keeps negative zero ("-0" parses back to -0 in JavaScript); JS number text would print "0".
            out += !std::isfinite(item) ? "null" : item == 0 && std::signbit(item) ? "-0" : detail::js_number_text(item);
        }
        else if constexpr (std::is_same_v<T, std::string>) write_string(out, item);
        else if constexpr (std::is_same_v<T, Array>) {
            out += '[';
            bool first = true;
            for (const auto& child : item) {
                if (!first) out += ',';
                first = false;
                write_value(out, child);
            }
            out += ']';
        } else {
            out += '{';
            bool first = true;
            for (const auto& [key, child] : item) {
                if (!first) out += ',';
                first = false;
                write_string(out, key);
                out += ':';
                write_value(out, child);
            }
            out += '}';
        }
    }, value.data);
}

constexpr char kBase64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int base64_digit(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}
}

std::string write_json(const JsonValue& value) {
    std::string out;
    write_value(out, value);
    return out;
}

JsonValue error_json(const ScError& error) {
    Object out{{"code", error.code}, {"message", error.message}, {"retryable", error.retryable}};
    put_optional(out, "path", error.path);
    if (error.source_line) out["source_line"] = double(*error.source_line);
    if (error.source_column) out["source_column"] = double(*error.source_column);
    if (!error.details.empty()) out["details"] = error.details;
    return out;
}

JsonValue failure_json(const ScError& error) { return Object{{"ok", false}, {"error", error_json(error)}}; }
JsonValue success_json(JsonValue value) { return Object{{"ok", true}, {"value", std::move(value)}}; }

const JsonValue* member(const JsonValue& value, const std::string& key) {
    const auto* object = std::get_if<Object>(&value.data);
    if (!object) return nullptr;
    const auto found = object->find(key);
    return found == object->end() ? nullptr : &found->second;
}

std::string string_member(const JsonValue& value, const std::string& key, const std::string& fallback) {
    const auto* found = member(value, key);
    const auto* text = found ? std::get_if<std::string>(&found->data) : nullptr;
    return text ? *text : fallback;
}

std::optional<double> number_member(const JsonValue& value, const std::string& key) {
    const auto* found = member(value, key);
    const auto* number = found ? std::get_if<double>(&found->data) : nullptr;
    if (!number) return std::nullopt;
    return *number;
}

bool bool_member(const JsonValue& value, const std::string& key, bool fallback) {
    const auto* found = member(value, key);
    const auto* flag = found ? std::get_if<bool>(&found->data) : nullptr;
    return flag ? *flag : fallback;
}

Bytes bytes_value(const JsonValue& value) {
    const std::string text = string_member(value, "$bytes");
    Bytes out;
    out.reserve(text.size() / 4 * 3);
    unsigned buffer = 0;
    int bits = 0;
    for (char c : text) {
        const int digit = base64_digit(c);
        if (digit < 0) continue;
        buffer = (buffer << 6) | unsigned(digit);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(std::uint8_t((buffer >> bits) & 0xFF));
        }
    }
    return out;
}

JsonValue bytes_json(const Bytes& bytes) {
    std::string text;
    text.reserve((bytes.size() + 2) / 3 * 4);
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        const unsigned a = bytes[i], b = i + 1 < bytes.size() ? bytes[i + 1] : 0, c = i + 2 < bytes.size() ? bytes[i + 2] : 0;
        const unsigned triple = (a << 16) | (b << 8) | c;
        text += kBase64[(triple >> 18) & 63];
        text += kBase64[(triple >> 12) & 63];
        text += i + 1 < bytes.size() ? kBase64[(triple >> 6) & 63] : '=';
        text += i + 2 < bytes.size() ? kBase64[triple & 63] : '=';
    }
    return Object{{"$bytes", text}};
}

namespace {
// One table drives both directions so a new Limits member is added in exactly one place.
struct LimitField {
    const char* name;
    std::size_t Limits::*size;
};
constexpr LimitField kLimitFields[] = {
    {"max_document_bytes", &Limits::max_document_bytes}, {"max_depth", &Limits::max_depth}, {"max_nodes", &Limits::max_nodes},
    {"max_mapping_properties", &Limits::max_mapping_properties}, {"max_sequence_items", &Limits::max_sequence_items},
    {"max_string_bytes", &Limits::max_string_bytes}, {"max_binding_depth", &Limits::max_binding_depth},
    {"max_binding_operations", &Limits::max_binding_operations}, {"max_navigation_depth", &Limits::max_navigation_depth},
    {"max_theme_depth", &Limits::max_theme_depth}, {"max_pending_effects", &Limits::max_pending_effects},
    {"max_package_files", &Limits::max_package_files}, {"max_package_bytes", &Limits::max_package_bytes},
    {"max_asset_bytes", &Limits::max_asset_bytes}, {"max_actions_per_dispatch", &Limits::max_actions_per_dispatch},
    {"max_dialogs", &Limits::max_dialogs}, {"max_draw_primitives", &Limits::max_draw_primitives},
    {"max_dirty_regions", &Limits::max_dirty_regions}, {"max_path_segments", &Limits::max_path_segments},
    {"max_repeat_count", &Limits::max_repeat_count}, {"max_group_depth", &Limits::max_group_depth},
    {"max_expanded_nodes", &Limits::max_expanded_nodes}, {"max_expansion_depth", &Limits::max_expansion_depth},
    {"max_svg_bytes", &Limits::max_svg_bytes}, {"max_draw_operations", &Limits::max_draw_operations},
    {"max_flattened_points", &Limits::max_flattened_points}, {"max_animation_fps", &Limits::max_animation_fps},
    {"max_timers", &Limits::max_timers}, {"max_text_lines", &Limits::max_text_lines},
};
}

Limits limits_value(const JsonValue& value) {
    Limits limits;
    for (const auto& field : kLimitFields) {
        if (const auto number = number_member(value, field.name)) limits.*field.size = std::size_t(*number);
    }
    if (const auto timeout = number_member(value, "request_timeout_ms")) limits.request_timeout_ms = std::uint64_t(*timeout);
    return limits;
}

JsonValue limits_json(const Limits& limits) {
    Object out;
    for (const auto& field : kLimitFields) out[field.name] = double(limits.*field.size);
    out["request_timeout_ms"] = double(limits.request_timeout_ms);
    return out;
}
}
