// WasmCompilerBackend (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md Tasks 6.3 and 6.5): the screen
// compiler module from the SD card, run by plugins::ScreenCompilerModule (system_tool profile).
#include "sc_platform/compile_service.hpp"
#if defined(ESP_PLATFORM)
#include <sdkconfig.h>
#endif
#if !defined(ESP_PLATFORM) || CONFIG_SC_SCREEN_COMPILER_WASM
#include <smoothie_control/screen_compiler_module.hpp>
#include <algorithm>
#include <chrono>
#include <mutex>

#if defined(ESP_PLATFORM)
#include <sc_platform/compiler_digest.hpp>
// Read by firmware updates from the staged image (system_files.hpp, plan Task 6.7); kept by the linker.
extern "C" __attribute__((used)) const char sc_screen_compiler_marker[] = SC_SCREEN_COMPILER_MARKER;
#endif

namespace smoothie_control::platform {
struct WasmCompilerBackend::Impl {
    Options options;
    std::mutex job;                  // held for a whole load + job
    mutable std::mutex stats_mutex;  // stats and `loaded`; never held across a job
    bool loaded = false;
    std::unique_ptr<plugins::ScreenCompilerModule> module;
    std::uint64_t last_use = 0;
    Stats stats;

    std::uint64_t now() const {
        if (options.now_ms) return options.now_ms();
        return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    }
    std::string missing_message(const std::string& why) const {
        return "Screen compiler not found on the SD card: copy " + options.path + " from the release (expected SHA-256 " +
               options.expected_sha256 + "; " + why + ")";
    }
    /** Loads the module when needed; empty string = ready, else the compiler_missing message. */
    std::string ensure_loaded() {
        if (module && module->usable()) return {};
        drop();
        if (!options.store || options.path.empty() || options.expected_sha256.empty()) return missing_message("this firmware pins no module");
        const auto started = now();
        Bytes bytes;
        const ContentPath path{options.root, options.path};
        const auto io = [&]() -> Status { return options.store->read(path, plugins::CompilerModuleOptions{}.max_module_bytes, bytes); };
        const Status read = options.run_io ? options.run_io(io) : io();
        if (!read.ok()) { note([](Stats& s) { ++s.missing; }); return missing_message(read.code); }
        plugins::CompilerModuleOptions module_options;
        module_options.expected_sha256 = options.expected_sha256;
        module_options.available = options.available;
        module_options.allocate = options.allocate;
        module_options.release = options.release;
        module_options.now_ms = options.now_ms;
        module_options.log = options.log;
        auto loaded = plugins::ScreenCompilerModule::load(std::move(bytes), std::move(module_options));
        if (!loaded.ok) {
            note([&](Stats& s) { ++s.missing; s.last_error = loaded.error.code + ": " + loaded.error.message; });
            if (loaded.error.code == "compiler_missing") return missing_message("the file on the card is a different build");
            return missing_message(loaded.error.code + ": " + loaded.error.message);
        }
        module = std::move(loaded.value);
        const auto load_ms = now() - started;
        note([&](Stats& s) { ++s.loads; s.load_ms = load_ms; });
        set_loaded(true);
        return {};
    }
    template <typename F> void note(F&& change) {
        std::lock_guard<std::mutex> lock(stats_mutex);
        change(stats);
    }
    void set_loaded(bool value) { note([&](Stats&) { loaded = value; }); }
    void drop() {
        module.reset();
        set_loaded(false);
    }
    void after_job(const std::string& error) {
        last_use = now();
        if (!module) return;
        const auto m = module->stats();
        const bool broken = !module->usable();
        note([&](Stats& s) {
            ++s.jobs;
            s.last_job_ms = m.last_job_ms;
            s.max_job_ms = std::max(s.max_job_ms, m.last_job_ms);
            s.memory_pages = m.memory_pages;
            s.runtime_bytes = m.runtime_bytes;
            s.peak_runtime_bytes = std::max(s.peak_runtime_bytes, m.peak_runtime_bytes);
            if (!error.empty()) s.last_error = error;
            if (broken) ++s.traps;
        });
        if (broken) drop();
    }
};

WasmCompilerBackend::WasmCompilerBackend(Options options) : impl_(std::make_unique<Impl>()) { impl_->options = std::move(options); }
WasmCompilerBackend::~WasmCompilerBackend() = default;

CompileResult WasmCompilerBackend::compile(const CompileInput& input) {
    std::lock_guard<std::mutex> lock(impl_->job);
    if (auto missing = impl_->ensure_loaded(); !missing.empty()) {
        CompileResult result;
        result.diagnostics.push_back(CompileDiagnostic{input.source_path, 0, 0, "compiler_missing", missing});
        impl_->last_use = impl_->now();
        return result;
    }
    auto result = impl_->module->compile(input);
    impl_->after_job(!result.ok && !result.diagnostics.empty() ? result.diagnostics.front().code : std::string());
    return result;
}

Result<ScreenCustomizationResult> WasmCompilerBackend::customize(const Bytes& base, const Bytes& current, const ScreenCustomization& customization,
                                                                 const Limits& limits) {
    std::lock_guard<std::mutex> lock(impl_->job);
    if (auto missing = impl_->ensure_loaded(); !missing.empty())
        return Result<ScreenCustomizationResult>::failure(sc_error("compiler_missing", missing));
    auto result = impl_->module->customize(base, current, customization, limits);
    impl_->after_job(result.ok ? std::string() : result.error.code);
    return result;
}

bool WasmCompilerBackend::release_if_idle() {
    // Never waits for a running job (called from the scheduler turn).
    std::unique_lock<std::mutex> lock(impl_->job, std::try_to_lock);
    if (!lock.owns_lock() || !impl_->module || impl_->now() - impl_->last_use < impl_->options.idle_ms) return false;
    impl_->drop();
    return true;
}

WasmCompilerBackend::Stats WasmCompilerBackend::stats() const {
    std::lock_guard<std::mutex> lock(impl_->stats_mutex);
    auto s = impl_->stats;
    s.loaded = impl_->loaded;
    return s;
}
}  // namespace smoothie_control::platform
#endif
