#pragma once
// Runs the screen compiler Wasm module (data/system/screen-compiler-v1.wasm) in WAMR: the `system_tool` profile of plan
// docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.8 (Tasks 6.2, 6.3 and 6.5). The module digest is checked
// against the expected SHA-256 before WAMR sees the bytes; the profile allows only the audited imports
// (native/compiler-wasm/IMPORTS.md); every job has a deadline checked on each host import call; a trap discards the
// instance (the next job loads a fresh one). One job at a time per object; the caller serializes.
#include <smoothie_control/screen_compiler.hpp>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace smoothie_control::plugins {
struct CompilerModuleOptions {
    /** Lower-case hex SHA-256 the module bytes must have (kScreenCompilerSha256 on the device). */
    std::string expected_sha256;
    std::size_t max_module_bytes = 2u << 20;
    /** Declared maximum accepted; the effective cap is min(this, (available() - reserve_bytes) / 2 / 64 KiB): a grow
     *  copies the memory into a new block, so it briefly holds both. */
    std::uint32_t max_memory_pages = 128;
    std::size_t reserve_bytes = 3u << 19;   // 1.5 MiB kept free
    std::uint32_t stack_bytes = 262144;      // interpreter stack of the exec env
    std::uint64_t timeout_ms = 120000;
    std::size_t max_output_bytes = 4u << 20;
    /** Bytes free for linear memory (free PSRAM on the device); empty = no runtime cap below max_memory_pages. */
    std::function<std::size_t()> available;
    /** Monotonic milliseconds; empty = steady_clock. Tests pass a fake clock. */
    std::function<std::uint64_t()> now_ms;
    /** Runtime structure memory (PSRAM on the device); empty = malloc/free. Must return 8-byte aligned blocks. */
    std::function<void*(std::size_t)> allocate;
    std::function<void(void*)> release;
    /** Module log lines (level 0 debug .. 3 error). */
    std::function<void(int, const std::string&)> log;
};

struct CompilerModuleStats {
    std::uint32_t memory_pages = 0;      // linear memory now (it never shrinks while loaded)
    std::size_t runtime_bytes = 0;       // runtime structures (module, instance, stacks) from `allocate`
    std::size_t peak_runtime_bytes = 0;
    std::uint64_t last_job_ms = 0;
    std::uint32_t jobs = 0, traps = 0;
};

class ScreenCompilerModule {
public:
    /** Checks size and digest, inspects the module (system_tool profile), loads and instantiates it, runs _initialize
     *  and checks scc_abi_version. Failure codes: compiler_missing (digest/size), unsupported_module, engine_load_failed,
     *  unsupported_abi, resource_exhausted. */
    static Result<std::unique_ptr<ScreenCompilerModule>> load(Bytes module, CompilerModuleOptions options);
    ~ScreenCompilerModule();
    ScreenCompilerModule(const ScreenCompilerModule&) = delete;
    ScreenCompilerModule& operator=(const ScreenCompilerModule&) = delete;

    /** compile_source through the module. input.registry/registry_sha256 are ignored: the module embeds its registry.
     *  Engine failures come back as one diagnostic: compiler_trap, compiler_timeout or compiler_internal. */
    CompileResult compile(const CompileInput& input);
    /** customize_screen_yaml through the module. */
    Result<ScreenCustomizationResult> customize(const Bytes& base, const Bytes& current, const ScreenCustomization&, const Limits&);
    /** False after a trap or timeout: discard this object and load again. */
    bool usable() const;
    CompilerModuleStats stats() const;

    struct State;
private:
    explicit ScreenCompilerModule(std::unique_ptr<State>);
    std::unique_ptr<State> state_;
};
}  // namespace smoothie_control::plugins
