#include <smoothie_control/screen_ai_edit.hpp>
#include "components.hpp"
#include "internal.hpp"
#include <cmath>

namespace smoothie_control {

std::string screen_source_sha256(const Bytes& source) { return detail::sha256(source); }

Result<ScreenAiEditSession::Attempt> ScreenAiEditSession::generate(std::string instruction) {
    if (instruction.size() > 32768 || !detail::valid_utf8(instruction) ||
        instruction.find_first_not_of(" \t\r\n") == std::string::npos)
        return Result<Attempt>::failure(sc_error("edit_instruction", "Enter nonempty text of at most 32 KiB"));
    return start({0, scope_, std::move(instruction), candidate_.value_or(original())});
}

namespace {
void append_json_string(std::string& out, std::string_view value) {
    static constexpr char hex[] = "0123456789abcdef";
    out += '"';
    for (unsigned char ch : value) {
        if (ch == '"' || ch == '\\') out += '\\';
        if (ch >= 32) {
            out += static_cast<char>(ch);
        } else {
            out += "\\u00";
            out += hex[ch >> 4];
            out += hex[ch & 15];
        }
    }
    out += '"';
}
}

Result<std::string> encode_screen_ai_request(std::string_view request_id, const OpenScreenAiEditor& origin,
    const ScreenAiEditSession::Attempt& attempt, std::size_t max_source_bytes, const Viewport& viewport) {
    using Encoded = Result<std::string>;
    if (request_id.empty() || request_id.size() > 128 || !detail::valid_utf8(request_id) ||
        attempt.input.empty() || attempt.input.size() > max_source_bytes || attempt.instruction.size() > 32768)
        return Encoded::failure(sc_error("generation_limit", "Screen generation request exceeds its limits"));
    const std::string_view source(reinterpret_cast<const char*>(attempt.input.data()), attempt.input.size());
    if (!detail::valid_utf8(source) || !detail::valid_utf8(attempt.instruction))
        return Encoded::failure(sc_error("generation_invalid", "Screen source and instruction must be UTF-8"));
    std::string out;
    out.reserve(source.size() + attempt.instruction.size() + 256);
    out = "{\"version\":1,\"authoring_version\":\"0.1\",\"request_id\":";
    append_json_string(out, request_id);
    out += ",\"scope\":";
    append_json_string(out, attempt.scope == ScreenAiEditSession::Scope::current_version ? "current_version" : "all_versions");
    out += ",\"parameters\":{";
    bool first = true;
    for (const auto& [name, value] : origin.parameters) {
        const auto* text = std::get_if<std::string>(&value.data);
        if (!text) return Encoded::failure(sc_error("edit_scope", "Screen parameter type is unsupported"));
        if (!first) out += ',';
        first = false;
        append_json_string(out, name);
        out += ':';
        append_json_string(out, *text);
    }
    out += '}';
    const auto valid_dimension = [](double value) {
        return value >= 1 && value <= 9007199254740991.0 && std::floor(value) == value;
    };
    if (!valid_dimension(viewport.width) || !valid_dimension(viewport.height))
        return Encoded::failure(sc_error("generation_invalid", "Screen viewport dimensions must be positive integers"));
    out += ",\"viewport\":{\"width\":" + std::to_string(static_cast<long long>(viewport.width));
    out += ",\"height\":" + std::to_string(static_cast<long long>(viewport.height));
    out += ",\"shape\":";
    append_json_string(out, viewport.shape == Viewport::Shape::round ? "round" : "rect");
    out += "},\"source\":";
    append_json_string(out, source);
    out += ",\"instruction\":";
    append_json_string(out, attempt.instruction);
    out += '}';
    return Encoded::success(std::move(out));
}

Result<Bytes> decode_screen_ai_reply(const std::string& body, std::string_view request_id, std::size_t max_source_bytes) {
    using Decoded = Result<Bytes>;
    const auto invalid = [] { return Decoded::failure(sc_error("generation_invalid", "Invalid screen generation response")); };
    if (body.size() > 2 * 1024 * 1024) return invalid();
    const auto parsed = detail::parse_json_text(body);
    if (!parsed.ok) return invalid();
    const auto* reply = detail::object(parsed.value);
    if (!reply) return invalid();
    const auto* version_field = detail::field(*reply, "version");
    const auto* id_field = detail::field(*reply, "request_id");
    const auto* version = version_field ? std::get_if<double>(&version_field->data) : nullptr;
    const auto* id = id_field ? std::get_if<std::string>(&id_field->data) : nullptr;
    if (!version || *version != 1 || !id || *id != request_id) return invalid();
    const auto* yaml_field = detail::field(*reply, "yaml");
    if (const auto* error = detail::field(*reply, "error")) {
        if (yaml_field) return invalid();
        const auto* object = detail::object(*error);
        const auto* code_field = object ? detail::field(*object, "code") : nullptr;
        const auto* code = code_field ? std::get_if<std::string>(&code_field->data) : nullptr;
        if (code && (*code == "capacity" || *code == "unavailable"))
            return Decoded::failure(sc_error("generation_unavailable", "The generation service is at capacity or unavailable"));
        return Decoded::failure(sc_error("generation_rejected", "The generation service declined the request"));
    }
    const auto* yaml = yaml_field ? std::get_if<std::string>(&yaml_field->data) : nullptr;
    if (!yaml || yaml->size() > max_source_bytes || !detail::valid_utf8(*yaml) ||
        yaml->find_first_not_of(" \t\r\n") == std::string::npos) return invalid();
    return Decoded::success(Bytes(yaml->begin(), yaml->end()));
}

} // namespace smoothie_control
