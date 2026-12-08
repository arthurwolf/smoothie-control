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
#include "screen_ai_authoring.inc"

bool valid_dimension(double value) {
    return value >= 1 && value <= 9007199254740991.0 && std::floor(value) == value;
}

bool append_xml_text(std::string& out, std::string_view value) {
    if (!detail::valid_utf8(value) || value.find("\xef\xbf\xbe") != std::string_view::npos ||
        value.find("\xef\xbf\xbf") != std::string_view::npos) return false;
    for (unsigned char ch : value) {
        switch (ch) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        default:
            if (ch < 32 && ch != '\t' && ch != '\n' && ch != '\r') return false;
            out += static_cast<char>(ch);
        }
    }
    return true;
}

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

void append_reference_value(std::string& out, const JsonValue& value) {
    if (const auto* object = detail::object(value)) {
        out += '{';
        const auto start = out.size();
        for (const auto& [name, child] : *object) {
            if (out.size() != start) out += ',';
            append_json_string(out, name);
            out += ':';
            append_reference_value(out, child);
        }
        out += '}';
    } else if (const auto* array = detail::array(value)) {
        out += '[';
        const auto start = out.size();
        for (const auto& child : *array) {
            if (out.size() != start) out += ',';
            append_reference_value(out, child);
        }
        out += ']';
    } else if (const auto* string = std::get_if<std::string>(&value.data)) {
        append_json_string(out, *string);
    } else if (const auto* number = std::get_if<double>(&value.data)) {
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%.17g", *number);
        out += buffer;
    } else if (const auto* boolean = std::get_if<bool>(&value.data)) {
        out += *boolean ? "true" : "false";
    } else {
        out += "null";
    }
}

bool append_component_reference(std::string& out, const ComponentRegistry& registry,
                                std::string_view source, std::string_view instruction) {
    std::set<std::string> kinds;
    const auto collect = [&](std::string_view text) {
        constexpr std::string_view start = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
        constexpr std::string_view word = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789-";
        for (auto offset = text.find_first_of(start); offset != std::string_view::npos;) {
            const auto end = text.find_first_not_of(word, offset);
            const auto kind = text.substr(offset, end == std::string_view::npos ? end : end - offset);
            if (registry.contains(kind)) kinds.emplace(kind);
            if (end == std::string_view::npos) break;
            offset = text.find_first_of(start, end);
        }
    };
    collect(source);
    collect(instruction);
    const auto start = out.size();
    for (const auto& kind : kinds) {
        const auto definition = registry.lookup(kind).definition;
        const auto* object = definition ? detail::object(*definition) : nullptr;
        if (!object) return false;
        std::string reference = "{";
        for (const auto& [name, value] : *object) {
            if (name == "expand") continue;
            if (reference.size() != 1) reference += ',';
            append_json_string(reference, name);
            reference += ':';
            append_reference_value(reference, value);
        }
        reference += '}';
        out += '\n';
        if (reference.size() > 96 * 1024 || !append_xml_text(out, reference) ||
            out.size() - start > 96 * 1024) return false;
    }
    return true;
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

Result<std::string> build_kilo_screen_edit_prompt(const OpenScreenAiEditor& origin,
    const ScreenAiEditSession::Attempt& attempt, std::size_t max_source_bytes, const Viewport& viewport,
    const ComponentRegistry* registry) {
    using Prompt = Result<std::string>;
    const auto invalid = [] { return Prompt::failure(sc_error("generation_invalid", "Invalid Kilo authoring data")); };
    if (attempt.input.empty() || attempt.input.size() > max_source_bytes || attempt.instruction.size() > 32768 ||
        !valid_dimension(viewport.width) || !valid_dimension(viewport.height)) return invalid();
    const std::string_view source(reinterpret_cast<const char*>(attempt.input.data()), attempt.input.size());
    std::string prompt(kilo_prompt_intro);
    prompt += "<scope>";
    prompt += attempt.scope == ScreenAiEditSession::Scope::current_version ? "current_version" : "all_versions";
    prompt += "</scope>\n<parameters>";
    for (const auto& [name, value] : origin.parameters) {
        const auto* label = std::get_if<std::string>(&value.data);
        prompt += "<parameter><name>";
        if (!label || !append_xml_text(prompt, name)) return invalid();
        prompt += "</name><value>";
        if (!append_xml_text(prompt, *label)) return invalid();
        prompt += "</value></parameter>";
    }
    prompt += "</parameters>\n<viewport><width>" + std::to_string(static_cast<long long>(viewport.width));
    prompt += "</width><height>" + std::to_string(static_cast<long long>(viewport.height));
    prompt += "</height><shape>";
    prompt += viewport.shape == Viewport::Shape::round ? "round" : "rect";
    prompt += "</shape></viewport>";
    prompt += kilo_prompt_reference;
    if (registry && !append_component_reference(prompt, *registry, source, attempt.instruction)) return invalid();
    prompt += kilo_prompt_examples;
    prompt += "<source>";
    if (!append_xml_text(prompt, source)) return invalid();
    prompt += "</source>\n<instruction>";
    if (!append_xml_text(prompt, attempt.instruction)) return invalid();
    prompt += "</instruction>\n</screen-edit>";
    return Prompt::success(std::move(prompt));
}

Result<std::string> encode_kilo_screen_edit(std::string_view prompt) {
    if (prompt.empty() || prompt.size() > 512 * 1024 || !detail::valid_utf8(prompt))
        return Result<std::string>::failure(sc_error("generation_limit", "Invalid Kilo authoring prompt"));
    std::string body = R"({"model":"kilo-auto/free","stream":false,"messages":[{"role":"user","content":)";
    append_json_string(body, prompt);
    body += "}]}";
    return Result<std::string>::success(std::move(body));
}

Result<Bytes> decode_kilo_screen_edit(const std::string& body, std::size_t max_source_bytes) {
    const auto invalid = [] {
        return Result<Bytes>::failure(sc_error("generation_invalid", "Invalid Kilo generation response"));
    };
    if (body.size() > 2 * 1024 * 1024) return invalid();
    const auto parsed = detail::parse_json_text(body);
    const auto* reply = parsed.ok ? detail::object(parsed.value) : nullptr;
    if (!reply) return invalid();
    if (const auto* error = detail::field(*reply, "error")) {
        const auto* object = detail::object(*error);
        const auto* code = object ? detail::field(*object, "code") : nullptr;
        const auto* numeric = code ? std::get_if<double>(&code->data) : nullptr;
        const auto* text = code ? std::get_if<std::string>(&code->data) : nullptr;
        for (const int status : {408, 429, 500, 502, 503, 504}) {
            if ((numeric && *numeric == status) || (text && *text == std::to_string(status)))
                return Result<Bytes>::failure(sc_error("generation_unavailable", "Kilo generation is unavailable"));
        }
        return Result<Bytes>::failure(sc_error("generation_rejected", "Kilo declined the request"));
    }
    const auto* choices = detail::field(*reply, "choices");
    const auto* list = choices ? detail::array(*choices) : nullptr;
    if (!list || list->size() != 1) return invalid();
    const auto* choice = detail::object(list->front());
    if (!choice) return invalid();
    const auto* finish = detail::field(*choice, "finish_reason");
    const auto* finish_text = finish ? std::get_if<std::string>(&finish->data) : nullptr;
    const auto* message_field = detail::field(*choice, "message");
    const auto* message = message_field ? detail::object(*message_field) : nullptr;
    if (!finish_text || *finish_text != "stop" || !message || detail::field(*message, "tool_calls")) return invalid();
    const auto* content = detail::field(*message, "content");
    const auto* yaml = content ? std::get_if<std::string>(&content->data) : nullptr;
    if (!yaml || yaml->size() > max_source_bytes || !detail::valid_utf8(*yaml)) return invalid();
    const auto first = yaml->find_first_not_of(" \t\r\n");
    if (first == std::string::npos || yaml->compare(first, 3, "```") == 0) return invalid();
    return Result<Bytes>::success(Bytes(yaml->begin(), yaml->end()));
}

} // namespace smoothie_control
