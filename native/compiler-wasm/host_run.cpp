// host_run: sc-compile with every compile running inside data/system/screen-compiler-v1.wasm under WAMR, built with
// the firmware's interpreter configuration (CMakeLists.txt here). Plan Task 6.1 Step 3: its compiled/ tree must be
// byte-identical to sc-compile's. Environment:
//   SC_COMPILER_WASM   module path (required)
//   SC_HOST_RUN_STATS  optional JSONL file: one line per compile {source, target, ms, pages, runtime_bytes, native_ms}
#include <smoothie_control/core.hpp>
#include <smoothie_control/screen_compiler.hpp>
#include <smoothie_control/screen_compiler_module.hpp>
#include <smoothie_control/screen_pack.hpp>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>

namespace {
smoothie_control::CompileResult wasm_compile(const smoothie_control::CompileInput& input) {
    using namespace smoothie_control;
    static std::unique_ptr<plugins::ScreenCompilerModule> module;
    static std::ofstream stats;
    if (!module || !module->usable()) {
        const char* path = std::getenv("SC_COMPILER_WASM");
        if (!path) { std::fprintf(stderr, "host_run: SC_COMPILER_WASM is not set\n"); std::exit(3); }
        std::ifstream in(path, std::ios::binary);
        Bytes bytes{std::istreambuf_iterator<char>(in), {}};
        plugins::CompilerModuleOptions options;
        options.expected_sha256 = screen_source_sha256(bytes);   // the harness pins what it was given
        options.log = [](int level, const std::string& line) { std::fprintf(stderr, "module[%d]: %s\n", level, line.c_str()); };
        auto loaded = plugins::ScreenCompilerModule::load(bytes, options);
        if (!loaded.ok) { std::fprintf(stderr, "host_run: %s: %s\n", loaded.error.code.c_str(), loaded.error.message.c_str()); std::exit(3); }
        module = std::move(loaded.value);
        if (const char* file = std::getenv("SC_HOST_RUN_STATS")) stats.open(file, std::ios::app);
    }
    const auto native_start = std::chrono::steady_clock::now();
    const auto native = compile_source(input);
    const auto native_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - native_start).count();
    auto result = module->compile(input);
    if (native.ok != result.ok || native.pack != result.pack)
        std::fprintf(stderr, "host_run: %s differs from the native compiler\n", input.source_path.c_str());
    if (stats.is_open()) {
        const auto s = module->stats();
        stats << "{\"source\":\"" << input.source_path << "\",\"target\":\"" << target_key(input.target) << "\",\"ok\":" << (result.ok ? "true" : "false")
              << ",\"ms\":" << s.last_job_ms << ",\"native_ms\":" << native_ms << ",\"pages\":" << s.memory_pages
              << ",\"runtime_bytes\":" << s.runtime_bytes << ",\"peak_runtime_bytes\":" << s.peak_runtime_bytes << "}\n";
    }
    return result;
}
}  // namespace

#define SC_COMPILE_FUNCTION wasm_compile
#include "../../tools/screen-compiler/main.cpp"
