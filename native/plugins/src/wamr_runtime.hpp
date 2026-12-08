#pragma once
// The one WAMR global runtime, shared by the plugin engine and the system tools (the screen compiler module, plan
// docs/plan/2026-11-20-compiled-screens-plain-folders.md Task 6.2). WAMR keeps a single process-wide runtime and
// allocator, so both owners acquire it here, reference counted, instead of calling wasm_runtime_full_init themselves.
//
// Memory: the runtime uses WAMR's user-allocator mode. Allocations made while a ToolScope is active on the calling
// thread (module structures, instances, the interpreter stack of a tool) come from the tool allocator (PSRAM on the
// device, byte-accounted); all others come from the plugin arena (WAMR's own pool allocator over the arena the plugin
// engine is given, unchanged plugin budget). Frees and reallocs are routed by address. Linear memory itself is
// allocated by WAMR's platform layer (os_mmap: heap_caps_malloc on ESP-IDF, mmap on Linux), outside both.
#include <cstddef>
#include <functional>
#include <string>
#include <wasm_export.h>

namespace smoothie_control::plugins::wamr_runtime {
struct ToolAllocator {
    std::function<void*(std::size_t)> allocate;   // empty = std::malloc
    std::function<void(void*)> release;           // empty = std::free
};
/** Plugin engine: brings its arena (WAMR pool). Fails when another plugin engine already owns the runtime. */
bool acquire_plugin(void* arena, std::size_t bytes, std::string& error);
void release_plugin();
/** System tools. The tool allocator is fixed by the first tool owner (later owners share it). */
bool acquire_tool(const ToolAllocator& allocator, std::string& error);
void release_tool();
/** Bytes currently and at most held by tool allocations (headers included). */
std::size_t tool_bytes();
std::size_t tool_peak_bytes();
void reset_tool_peak();

/** While alive, runtime allocations on this thread are tool allocations. */
class ToolScope {
public:
    ToolScope();
    ~ToolScope();
    ToolScope(const ToolScope&) = delete;
    ToolScope& operator=(const ToolScope&) = delete;
private:
    bool previous_;
};
}  // namespace smoothie_control::plugins::wamr_runtime
