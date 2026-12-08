#include <smoothie_control/screen_compiler_module.hpp>
#include "compiler_imports.hpp"
#include "wamr_internal.hpp"
#include "wamr_runtime.hpp"
#include <smoothie_control/compiler_job.hpp>
#include <smoothie_control/core.hpp>
#include <smoothie_control/screen_pack.hpp>
#include <algorithm>
#include <chrono>
#include <cstring>

namespace smoothie_control::plugins {
namespace job = smoothie_control::compiler_job;
namespace imports = compiler_imports;

struct ScreenCompilerModule::State {
    CompilerModuleOptions options;
    Bytes bytes;   // WAMR keeps pointers into the loaded buffer
    wasm_module_t module = nullptr;
    wasm_module_inst_t instance = nullptr;
    wasm_exec_env_t env = nullptr;
    bool acquired = false, broken = false;
    CompilerModuleStats stats;

    std::uint64_t now() const {
        if (options.now_ms) return options.now_ms();
        return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    }
    ~State() {
        wamr_runtime::ToolScope scope;
        if (env) wasm_runtime_destroy_exec_env(env);
        if (instance) { wasm_runtime_set_custom_data(instance, nullptr); wasm_runtime_deinstantiate(instance); }
        if (module) wasm_runtime_unload(module);
        if (acquired) wamr_runtime::release_tool();
    }
    std::string exception() const {
        const char* text = instance ? wasm_runtime_get_exception(instance) : nullptr;
        return text ? std::string(text).substr(0, 256) : std::string("unknown");
    }
    bool call(const char* name, std::uint32_t argc, std::uint32_t* cells) {
        auto function = wasm_runtime_lookup_function(instance, name);
        if (!function) return false;
        wasm_runtime_clear_exception(instance);
        return wasm_runtime_call_wasm(env, function, argc, cells);
    }
    std::uint32_t pages() const {
        auto memory = wasm_runtime_get_memory(instance, 0);
        return memory ? std::uint32_t(wasm_memory_get_cur_page_count(memory)) : 0;
    }
    /** Runs one export over `request`; output and status, or an engine failure (code, message). */
    struct Outcome { bool ran = false; std::int32_t status = 0; Bytes output; std::string code, message; };
    Outcome run(const char* name, const Bytes& request, const SourceReader* read) {
        Outcome out;
        if (broken) { out.code = "compiler_internal"; out.message = "Screen compiler instance unusable after an earlier failure"; return out; }
        wamr_runtime::ToolScope scope;
        const auto started = now();
        imports::JobContext context;
        context.read = read;
        context.max_output = options.max_output_bytes;
        context.deadline_ms = started + options.timeout_ms;
        context.now_ms = [this] { return now(); };
        context.log = options.log;
        wasm_runtime_set_custom_data(instance, &context);
        std::uint32_t cells[2] = {std::uint32_t(request.size()), 0};
        bool ok = call("scc_alloc", 1, cells);
        const std::uint32_t at = cells[0];
        if (ok && at && wasm_runtime_validate_app_addr(instance, at, request.size())) {
            std::memcpy(wasm_runtime_addr_app_to_native(instance, at), request.data(), request.size());
            cells[0] = at;
            cells[1] = std::uint32_t(request.size());
            ok = call(name, 2, cells);
            const std::int32_t status = std::int32_t(cells[0]);
            if (ok) {
                std::uint32_t free_cells[1] = {at};
                ok = call("scc_free", 1, free_cells);
                out.status = status;
            }
        } else if (ok) {
            out.code = "resource_exhausted";
            out.message = "Screen compiler could not allocate the job";
            wasm_runtime_set_custom_data(instance, nullptr);
            return out;
        }
        wasm_runtime_set_custom_data(instance, nullptr);
        stats.last_job_ms = now() - started;
        ++stats.jobs;
        stats.memory_pages = pages();
        stats.runtime_bytes = wamr_runtime::tool_bytes();
        stats.peak_runtime_bytes = std::max(stats.peak_runtime_bytes, wamr_runtime::tool_peak_bytes());
        if (!ok) {
            ++stats.traps;
            broken = true;
            out.code = context.timed_out ? "compiler_timeout" : "compiler_trap";
            out.message = context.timed_out ? "Screen compiler exceeded " + std::to_string(options.timeout_ms / 1000) + " s"
                                            : "Screen compiler trapped: " + exception();
            return out;
        }
        out.ran = true;
        out.output = std::move(context.output);
        return out;
    }
};

ScreenCompilerModule::ScreenCompilerModule(std::unique_ptr<State> state) : state_(std::move(state)) {}
ScreenCompilerModule::~ScreenCompilerModule() = default;
bool ScreenCompilerModule::usable() const { return !state_->broken; }
CompilerModuleStats ScreenCompilerModule::stats() const { return state_->stats; }

Result<std::unique_ptr<ScreenCompilerModule>> ScreenCompilerModule::load(Bytes module, CompilerModuleOptions options) {
    using R = Result<std::unique_ptr<ScreenCompilerModule>>;
    if (module.empty() || module.size() > options.max_module_bytes)
        return R::failure(sc_error("compiler_missing", "Screen compiler module missing or larger than " + std::to_string(options.max_module_bytes) + " bytes"));
    // Digest first: WAMR never parses bytes the firmware did not pin.
    if (screen_source_sha256(module) != options.expected_sha256)
        return R::failure(sc_error("compiler_missing", "Screen compiler module digest differs from the firmware's " + options.expected_sha256));
    Budgets budgets;
    budgets.module_bytes = options.max_module_bytes;
    budgets.memory_pages = options.max_memory_pages;
    if (auto inspected = inspect_module(module, budgets, ModuleProfile::system_tool); !inspected.ok) return R::failure(inspected.error);
    std::uint32_t pages = options.max_memory_pages;
    if (options.available) {
        const auto free = options.available();
        const auto usable = free > options.reserve_bytes ? free - options.reserve_bytes : 0;
        // memory.grow allocates the new block before freeing the old one (runtime_realloc, WAMR's os_mremap_slow on
        // ESP-IDF), so a grow to N pages briefly needs up to 2N pages: half the usable bytes keeps the reserve free.
        pages = std::uint32_t(std::min<std::size_t>(pages, usable / 2 / 65536));
    }
    auto state = std::make_unique<State>();
    state->options = std::move(options);
    state->bytes = std::move(module);   // WAMR keeps pointers into this buffer while loaded
    std::string error;
    wamr_runtime::ToolAllocator allocator{state->options.allocate, state->options.release};
    if (!wamr_runtime::acquire_tool(allocator, error)) return R::failure(sc_error("resource_exhausted", error));
    state->acquired = true;
    wamr_runtime::ToolScope scope;
    wamr_runtime::reset_tool_peak();
    char message[256] = {};
    state->module = wasm_runtime_load(state->bytes.data(), std::uint32_t(state->bytes.size()), message, sizeof message);
    if (!state->module) return R::failure(sc_error("engine_load_failed", message));
    InstantiationArgs2* args = nullptr;
    if (!wasm_runtime_instantiation_args_create(&args)) return R::failure(sc_error("resource_exhausted", "WAMR instantiation arguments"));
    wasm_runtime_instantiation_args_set_default_stack_size(args, state->options.stack_bytes);
    wasm_runtime_instantiation_args_set_host_managed_heap_size(args, 0);
    wasm_runtime_instantiation_args_set_max_memory_pages(args, pages);
    state->instance = wasm_runtime_instantiate_ex2(state->module, args, message, sizeof message);
    wasm_runtime_instantiation_args_destroy(args);
    if (!state->instance) return R::failure(sc_error("resource_exhausted", std::string("Screen compiler instance: ") + message));
    state->env = wasm_runtime_create_exec_env(state->instance, state->options.stack_bytes);
    if (!state->env) return R::failure(sc_error("resource_exhausted", "Screen compiler execution stack"));
    std::uint32_t cells[1] = {};
    if (!state->call("_initialize", 0, cells)) return R::failure(sc_error("engine_load_failed", "Screen compiler start trapped: " + state->exception()));
    if (!state->call("scc_abi_version", 0, cells)) return R::failure(sc_error("engine_load_failed", "Screen compiler ABI trap: " + state->exception()));
    if (std::int32_t(cells[0]) != job::kAbi)
        return R::failure(sc_error("unsupported_abi", "Screen compiler ABI " + std::to_string(std::int32_t(cells[0])) + ", firmware expects " + std::to_string(job::kAbi)));
    state->stats.memory_pages = state->pages();
    state->stats.runtime_bytes = wamr_runtime::tool_bytes();
    state->stats.peak_runtime_bytes = wamr_runtime::tool_peak_bytes();
    return R::success(std::unique_ptr<ScreenCompilerModule>(new ScreenCompilerModule(std::move(state))));
}

CompileResult ScreenCompilerModule::compile(const CompileInput& input) {
    CompileResult result;
    job::CompileJob request{input.source_path, input.target, input.limits, input.pc_stamps, input.retain_adaptive_variants};
    auto out = state_->run("scc_compile", job::encode_compile_job(request), &input.read);
    auto failure = [&](std::string code, std::string message) {
        result.diagnostics.push_back(CompileDiagnostic{input.source_path, 0, 0, std::move(code), std::move(message)});
        return result;
    };
    if (!out.ran) return failure(out.code, out.message);
    if (out.status == job::ok) {
        auto header = read_pack_header(out.output.data(), out.output.size(), input.limits);
        if (!header.ok) return failure("compiler_internal", "Screen compiler produced an unreadable pack: " + header.error.code);
        result.ok = true;
        result.header = std::move(header.value);
        result.pack = std::move(out.output);
        return result;
    }
    if (out.status == job::diagnostics) {
        auto diagnostics = job::decode_diagnostics(out.output.data(), out.output.size());
        if (!diagnostics) return failure("compiler_internal", "Screen compiler returned malformed diagnostics");
        result.diagnostics = std::move(*diagnostics);
        return result;
    }
    auto error = job::decode_error(out.output.data(), out.output.size());
    return failure("compiler_internal", error ? error->second : "Screen compiler internal error " + std::to_string(out.status));
}

Result<ScreenCustomizationResult> ScreenCompilerModule::customize(const Bytes& base, const Bytes& current, const ScreenCustomization& customization,
                                                                  const Limits& limits) {
    using R = Result<ScreenCustomizationResult>;
    auto out = state_->run("scc_customize", job::encode_customize_job({base, current, customization, limits}), nullptr);
    if (!out.ran) return R::failure(sc_error(out.code, out.message));
    if (out.status == job::ok) {
        auto decoded = job::decode_customization(out.output.data(), out.output.size());
        if (!decoded) return R::failure(sc_error("compiler_internal", "Screen compiler returned a malformed customization"));
        return R::success(std::move(*decoded));
    }
    auto error = job::decode_error(out.output.data(), out.output.size());
    if (!error) return R::failure(sc_error("compiler_internal", "Screen compiler customization failed"));
    return R::failure(sc_error(error->first, error->second));
}
}  // namespace smoothie_control::plugins
