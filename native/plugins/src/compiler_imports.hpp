#pragma once
// Host side of the `smoothie_compiler_v1` imports and the audited WASI stubs (native/compiler-wasm/IMPORTS.md).
#include <smoothie_control/screen_compiler.hpp>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <wasm_export.h>

namespace smoothie_control::plugins::compiler_imports {
inline constexpr char module_name[] = "smoothie_compiler_v1";
inline constexpr char wasi_module_name[] = "wasi_snapshot_preview1";
inline constexpr std::uint32_t kMagic = 0x53434A43;   // "SCJC": custom data of a compiler instance

/** Per-job state behind the instance's custom data. */
struct JobContext {
    std::uint32_t magic = kMagic;
    const SourceReader* read = nullptr;
    std::string cached_path;
    std::optional<SourceFile> cached;
    bool has_cache = false;
    Bytes output;
    std::size_t max_output = 0;
    std::uint64_t deadline_ms = 0;
    std::function<std::uint64_t()> now_ms;
    std::function<void(int, const std::string&)> log;
    bool timed_out = false;
};

NativeSymbol* symbols();
std::uint32_t symbol_count();
NativeSymbol* wasi_symbols();
std::uint32_t wasi_symbol_count();
}  // namespace smoothie_control::plugins::compiler_imports
