#pragma once
#include "internal.hpp"
#include <wasm_export.h>
// Configuration must precede upstream WAMR target creation. Fail closed if composition enables extra engines or authority.
#if !defined(WASM_ENABLE_INTERP) || WASM_ENABLE_INTERP != 1
#error "sc_plugins requires the WAMR interpreter"
#endif
#if WASM_ENABLE_AOT || WASM_ENABLE_JIT || WASM_ENABLE_FAST_JIT || WASM_ENABLE_LIBC_WASI || WASM_ENABLE_LIBC_BUILTIN || WASM_ENABLE_MULTI_MODULE || WASM_ENABLE_SHARED_MEMORY || WASM_ENABLE_THREAD_MGR || WASM_ENABLE_LIB_PTHREAD || WASM_ENABLE_MEMORY64 || WASM_ENABLE_GC || WASM_ENABLE_SIMD
#error "sc_plugins requires the restricted interpreter-only WAMR configuration"
#endif
namespace smoothie_control::plugins {
struct WamrInstance {
 U32 session_id=0,next_request=1;Budgets limits;PluginCapabilitySnapshot capabilities;
 bool pull=false,accept_imports=false;std::atomic<bool> executing{false},stop_requested{false};
 wasm_module_t module=nullptr;wasm_module_inst_t instance=nullptr;wasm_exec_env_t environment=nullptr;
 Bytes module_bytes;std::deque<Bytes> events;std::size_t event_bytes=0;std::map<U32,std::size_t> pending;std::size_t pending_bytes=0;
 std::mutex mutex;WamrOptions options;std::uint64_t log_epoch=0;unsigned logs=0,dropped_logs=0;
 // Destruction only after the execution task has returned. No other task frees this record.
 ~WamrInstance();
};
bool range(wasm_module_inst_t,U32,U32);
Result<Bytes> copy_guest(wasm_module_inst_t,U32,U32,std::size_t);
bool write_guest(wasm_module_inst_t,U32,const Bytes&);
NativeSymbol* native_symbols();U32 native_symbol_count();
}
