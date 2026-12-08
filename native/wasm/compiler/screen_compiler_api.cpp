// Wire boundary of the browser/PC screen compiler module (plan Task 5.1): the `sc_compiler` library behind a small C API.
// One compile at a time; the result stays in the module until the next sc_compile call. The host serves source files
// synchronously through `Module.sc_read(path) -> {bytes, mtime} | null`; size and mtime become the pack's stamps.
#include "cli_support.hpp"
#include <emscripten.h>
#include <cstdint>
#include <cstdlib>
#include <string>

using namespace smoothie_control;
using compiler_cli::json_string;

// out[0] = data pointer (owned by the caller, from sc_alloc), out[1] = byte length, out[2] = mtime in seconds.
// Returns 1 for a file, 0 for "no such file". A throwing host callback counts as a missing file and is kept in
// Module.sc_read_error, because an exception must not unwind through the compiler (built without exceptions).
EM_JS(int, sc_host_read, (const char* path, uint32_t path_length, double* out), {
    try {
        const file = Module.sc_read(UTF8ToString(path, path_length));
        if (!file) return 0;
        const data = _sc_alloc(file.bytes.length || 1);
        if (!data) throw new Error('out of memory');
        HEAPU8.set(file.bytes, data);
        const at = out / 8;
        HEAPF64[at] = data;
        HEAPF64[at + 1] = file.bytes.length;
        HEAPF64[at + 2] = file.mtime;
        return 1;
    } catch (error) {
        Module.sc_read_error = error;
        return 0;
    }
});
EM_JS_DEPS(sc_host_read_dependencies, "$UTF8ToString");

namespace {
std::string pack, diagnostics, text;

std::optional<SourceFile> read_source(std::string_view path) {
    double out[3] = {0, 0, 0};
    if (!sc_host_read(path.data(), std::uint32_t(path.size()), out)) return std::nullopt;
    auto* data = reinterpret_cast<std::uint8_t*>(std::uintptr_t(out[0]));
    const auto size = std::size_t(out[1]);
    SourceFile file{std::string(path), Bytes(data, data + size), SourceStamp{std::uint64_t(size), std::int64_t(out[2])}};
    std::free(data);
    return file;
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void* sc_alloc(std::size_t size) { return std::malloc(size); }
EMSCRIPTEN_KEEPALIVE void sc_free(void* pointer) { std::free(pointer); }

/** Returns 0 (pack ready), 2 (diagnostics) or 3 (unknown target key). */
EMSCRIPTEN_KEEPALIVE int sc_compile(const char* source, std::size_t source_length, const char* target, std::size_t target_length,
                                    int pc_stamps) {
    pack.clear();
    diagnostics = "[]";
    const std::string key(target, target_length);
    const auto viewport = compiler_cli::parse_target(key);
    if (!viewport) return 3;
    CompileInput input;
    input.source_path.assign(source, source_length);
    input.target = *viewport;
    input.retain_adaptive_variants = key == kAdaptivePackTarget;
    input.read = read_source;
    input.registry = &generated_component_registry();
    input.registry_sha256 = generated_registry_sha256_bytes();
    input.pc_stamps = pc_stamps != 0;
    const auto result = compile_source(input);
    if (result.ok) {
        pack.assign(result.pack.begin(), result.pack.end());
        return 0;
    }
    diagnostics = "[";
    for (const auto& d : result.diagnostics) {
        if (diagnostics.size() > 1) diagnostics += ',';
        diagnostics += "{\"path\":" + json_string(d.path) + ",\"line\":" + std::to_string(d.line) + ",\"column\":" + std::to_string(d.column)
                       + ",\"code\":" + json_string(d.code) + ",\"message\":" + json_string(d.message) + "}";
    }
    diagnostics += ']';
    return 2;
}
EMSCRIPTEN_KEEPALIVE const char* sc_pack_data() { return pack.data(); }
EMSCRIPTEN_KEEPALIVE std::size_t sc_pack_size() { return pack.size(); }
EMSCRIPTEN_KEEPALIVE const char* sc_diagnostics() { return diagnostics.c_str(); }
/** The `compiled/FORMAT` line of this module. */
EMSCRIPTEN_KEEPALIVE const char* sc_format_line() {
    text = compiled_format_line(generated_registry_sha256_bytes());
    return text.c_str();
}
/** Comma-separated board target keys (tools/screen-compiler/targets.txt at build time). */
EMSCRIPTEN_KEEPALIVE const char* sc_board_targets() {
    text = SC_BOARD_TARGETS;
    return text.c_str();
}
}
