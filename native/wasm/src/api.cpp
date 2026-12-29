// C entry point of the browser engine module. The wrapper (packages/core/src/engine) writes one request
// {"fn": name, "args": value} as UTF-8 JSON into module memory and reads the UTF-8 JSON reply back.
// Calls are synchronous and not reentrant: host callbacks made during a call never call sc_invoke.
#include "handlers.hpp"
#include "../../core/src/components.hpp"
#include <emscripten/emscripten.h>
#include <cstdlib>
#include <string>

namespace {
using namespace smoothie_control;

wire::HandlerTable& table() {
    static wire::HandlerTable instance = [] {
        wire::HandlerTable created;
        wire::register_content_handlers(created);
        wire::register_machine_handlers(created);
        wire::register_screen_handlers(created);
        wire::register_runtime_handlers(created);
        wire::register_host_handlers(created);
        wire::register_entry_handlers(created);
        return created;
    }();
    return instance;
}

std::string& reply_buffer() {
    static std::string buffer;
    return buffer;
}

JsonValue protocol_error(const std::string& message) {
    return wire::failure_json(sc_error("engine_protocol", message));
}

JsonValue route(const char* data, std::size_t length) {
    auto request = detail::parse_json_text(std::string(data, length));
    if (!request.ok) return protocol_error("Malformed engine request: " + request.error.message);
    const std::string name = wire::string_member(request.value, "fn");
    const auto* handler = table().find(name);
    if (!handler) return protocol_error("Unknown engine operation: " + name);
    const auto* args = wire::member(request.value, "args");
    return (*handler)(args ? *args : JsonValue());
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void* sc_alloc(std::size_t size) { return std::malloc(size == 0 ? 1 : size); }
EMSCRIPTEN_KEEPALIVE void sc_free(void* pointer) { std::free(pointer); }

/** Returns a pointer to the reply; it stays valid until the next sc_invoke. Its length is sc_reply_length(). */
EMSCRIPTEN_KEEPALIVE const char* sc_invoke(const char* data, std::size_t length) {
    reply_buffer() = wire::write_json(route(data, length));
    return reply_buffer().data();
}
EMSCRIPTEN_KEEPALIVE std::size_t sc_reply_length() { return reply_buffer().size(); }
}
