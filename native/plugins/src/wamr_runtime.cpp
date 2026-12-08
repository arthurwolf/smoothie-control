#include "wamr_runtime.hpp"
#if SC_PLUGINS_SYSTEM_TOOL
#include "compiler_imports.hpp"
#endif
#include "wamr_internal.hpp"
#include <smoothie_control/plugin_abi.hpp>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>

// WAMR's pool allocator (core/shared/mem-alloc), linked into the WAMR library; declared here so no WAMR-internal
// platform headers are needed. Signatures as in WAMR 2.4.4 mem_alloc.h.
extern "C" {
void* mem_allocator_create(void* mem, std::uint32_t size);
void mem_allocator_destroy(void* allocator);
void* mem_allocator_malloc(void* allocator, std::uint32_t size);
void* mem_allocator_realloc(void* allocator, void* ptr, std::uint32_t size);
void mem_allocator_free(void* allocator, void* ptr);
}

namespace smoothie_control::plugins::wamr_runtime {
namespace {
// Header in front of each tool allocation: its size, padded to keep 8-byte alignment of the payload.
constexpr std::size_t kHeader = 16;
std::mutex owner_mutex;
unsigned tool_owners = 0;
bool plugin_owner = false, initialized = false;
void* pool = nullptr;
std::uintptr_t pool_begin = 0, pool_end = 0;
ToolAllocator tool;
std::atomic<std::size_t> held{0}, peak{0};
thread_local bool in_tool = false;

bool in_pool(void* p) {
    const auto at = reinterpret_cast<std::uintptr_t>(p);
    return pool && at >= pool_begin && at < pool_end;
}
void* tool_allocate(std::size_t size) {
    const std::size_t total = size + kHeader;
    auto* raw = static_cast<std::uint8_t*>(tool.allocate ? tool.allocate(total) : std::malloc(total));
    if (!raw) return nullptr;
    std::memcpy(raw, &total, sizeof total);
    const auto now = held.fetch_add(total) + total;
    for (auto seen = peak.load(); now > seen && !peak.compare_exchange_weak(seen, now);) {}
    return raw + kHeader;
}
void tool_free(void* p) {
    auto* raw = static_cast<std::uint8_t*>(p) - kHeader;
    std::size_t total;
    std::memcpy(&total, raw, sizeof total);
    held.fetch_sub(total);
    if (tool.release) tool.release(raw); else std::free(raw);
}
void* runtime_malloc(unsigned int size) {
    if (!in_tool && pool) return mem_allocator_malloc(pool, size);
    return tool_allocate(size);
}
void runtime_free(void* p) {
    if (!p) return;
    if (in_pool(p)) mem_allocator_free(pool, p);
    else tool_free(p);
}
void* runtime_realloc(void* p, unsigned int size) {
    if (!p) return runtime_malloc(size);
    if (in_pool(p)) return mem_allocator_realloc(pool, p, size);
    std::size_t total;
    std::memcpy(&total, static_cast<std::uint8_t*>(p) - kHeader, sizeof total);
    void* moved = tool_allocate(size);
    if (!moved) return nullptr;
    std::memcpy(moved, p, std::min<std::size_t>(size, total - kHeader));
    tool_free(p);
    return moved;
}
bool start(std::string& error) {
    if (initialized) return true;
    RuntimeInitArgs args{};
    args.mem_alloc_type = Alloc_With_Allocator;
    args.mem_alloc_option.allocator.malloc_func = reinterpret_cast<void*>(&runtime_malloc);
    args.mem_alloc_option.allocator.realloc_func = reinterpret_cast<void*>(&runtime_realloc);
    args.mem_alloc_option.allocator.free_func = reinterpret_cast<void*>(&runtime_free);
    args.running_mode = Mode_Interp;
    args.native_module_name = plugin_abi::import_module;
    args.native_symbols = native_symbols();
    args.n_native_symbols = native_symbol_count();
    if (!wasm_runtime_full_init(&args)) { error = "WAMR runtime initialization failed"; return false; }
#if SC_PLUGINS_SYSTEM_TOOL
    // The screen compiler's imports (plan Task 6.2); firmware without the Wasm compiler leaves them out.
    if (!wasm_runtime_register_natives(compiler_imports::module_name, compiler_imports::symbols(), compiler_imports::symbol_count()) ||
        !wasm_runtime_register_natives(compiler_imports::wasi_module_name, compiler_imports::wasi_symbols(), compiler_imports::wasi_symbol_count())) {
        wasm_runtime_destroy();
        error = "WAMR system tool import registration failed";
        return false;
    }
#endif
    initialized = true;
    return true;
}
void stop_if_unused() {
    if (!initialized || plugin_owner || tool_owners) return;
    wasm_runtime_destroy();
    initialized = false;
}
}  // namespace

bool acquire_plugin(void* arena, std::size_t bytes, std::string& error) {
    std::lock_guard<std::mutex> lock(owner_mutex);
    if (plugin_owner) { error = "WAMR global runtime already owned"; return false; }
    void* created = mem_allocator_create(arena, std::uint32_t(bytes));
    if (!created) { error = "WAMR runtime arena admission failed"; return false; }
    pool = created;
    pool_begin = reinterpret_cast<std::uintptr_t>(arena);
    pool_end = pool_begin + bytes;
    if (!start(error)) {
        mem_allocator_destroy(pool);
        pool = nullptr;
        pool_begin = pool_end = 0;
        return false;
    }
    plugin_owner = true;
    return true;
}
void release_plugin() {
    std::lock_guard<std::mutex> lock(owner_mutex);
    if (!plugin_owner) return;
    plugin_owner = false;
    stop_if_unused();
    // Runtime structures made by plugin calls live in the pool; destroy it only once the runtime is gone, else keep
    // routing (the next plugin owner brings a new arena only after the runtime restarted).
    if (!initialized) {
        mem_allocator_destroy(pool);
        pool = nullptr;
        pool_begin = pool_end = 0;
    }
}
bool acquire_tool(const ToolAllocator& allocator, std::string& error) {
    std::lock_guard<std::mutex> lock(owner_mutex);
    if (!tool_owners && !initialized) tool = allocator;
    else if (!tool_owners && held.load() == 0) tool = allocator;   // no tool allocation outstanding: may switch
    if (!start(error)) return false;
    ++tool_owners;
    return true;
}
void release_tool() {
    std::lock_guard<std::mutex> lock(owner_mutex);
    if (!tool_owners) return;
    --tool_owners;
    if (!tool_owners) {
        // The runtime's own structures made at full_init on a tool thread are tool allocations too: they go with it.
        ToolScope scope;
        stop_if_unused();
    }
}
std::size_t tool_bytes() { return held.load(); }
std::size_t tool_peak_bytes() { return peak.load(); }
void reset_tool_peak() { peak.store(held.load()); }

ToolScope::ToolScope() : previous_(in_tool) { in_tool = true; }
ToolScope::~ToolScope() { in_tool = previous_; }
}  // namespace smoothie_control::plugins::wamr_runtime
