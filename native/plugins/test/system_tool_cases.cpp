// system_tool admission profile and screen compiler host cases (plan Task 6.2 Step 1, Task 6.5 Step 1).
//   sc_compiler_module_cases MODULE.wasm REPOSITORY_ROOT
// Built by native/compiler-wasm/CMakeLists.txt with the firmware's WAMR configuration. Plugin admission cases stay in
// wamr.cpp/codec.cpp, unchanged.
#include "compiler_imports.hpp"
#include "internal.hpp"
#include "wamr_runtime.hpp"
#include <smoothie_control/core.hpp>
#include <smoothie_control/screen_compiler.hpp>
#include <smoothie_control/screen_compiler_module.hpp>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

using namespace smoothie_control;
using namespace smoothie_control::plugins;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) { if (!ok) { ++failures; std::printf("  FAIL: %s\n", what.c_str()); } }
Bytes file(const std::filesystem::path& path) { std::ifstream in(path, std::ios::binary); return Bytes{std::istreambuf_iterator<char>(in), {}}; }

// Minimal Wasm builder for hand-made modules.
void uleb(Bytes& b, std::uint64_t v) { do { std::uint8_t byte = v & 127; v >>= 7; if (v) byte |= 128; b.push_back(byte); } while (v); }
void sleb(Bytes& b, std::int64_t v) { for (bool more = true; more;) { std::uint8_t byte = v & 127; v >>= 7; more = !((v == 0 && !(byte & 64)) || (v == -1 && (byte & 64))); if (more) byte |= 128; b.push_back(byte); } }
void name(Bytes& b, const std::string& s) { uleb(b, s.size()); b.insert(b.end(), s.begin(), s.end()); }
void section(Bytes& m, std::uint8_t id, const Bytes& body) { m.push_back(id); uleb(m, body.size()); m.insert(m.end(), body.begin(), body.end()); }
/** One imported function (module.field, type params/results) and one exported "run" ()->i32 with `code`. */
Bytes module_with_import(const std::string& module, const std::string& field, const Bytes& params, const Bytes& results, const Bytes& code) {
    Bytes m = {0, 'a', 's', 'm', 1, 0, 0, 0}, s;
    s = {2, 0x60}; uleb(s, params.size()); s.insert(s.end(), params.begin(), params.end()); uleb(s, results.size()); s.insert(s.end(), results.begin(), results.end());
    s.insert(s.end(), {0x60, 0, 1, 0x7f}); section(m, 1, s);
    s = {1}; name(s, module); name(s, field); s.insert(s.end(), {0, 0}); section(m, 2, s);
    section(m, 3, {1, 1});
    section(m, 5, {1, 1, 1, 1});   // one memory, 1 page, max 1
    s = {2}; name(s, "memory"); s.insert(s.end(), {2, 0}); name(s, "run"); s.insert(s.end(), {0, 1}); section(m, 7, s);
    Bytes body = {0}; body.insert(body.end(), code.begin(), code.end()); body.push_back(0x0b);
    s = {1}; uleb(s, body.size()); s.insert(s.end(), body.begin(), body.end()); section(m, 10, s);
    return m;
}

void plugin_profile_still_rejects_wasi(const Bytes& compiler) {
    const auto fd_write = module_with_import("wasi_snapshot_preview1", "fd_write", {0x7f, 0x7f, 0x7f, 0x7f}, {0x7f}, {0x41, 0});
    Budgets plugin;
    check(!inspect_module(fd_write, plugin).ok, "plugin profile accepted a WASI import");
    Budgets big; big.module_bytes = 2u << 20; big.memory_pages = 128;
    const auto real = inspect_module(compiler, big, ModuleProfile::plugin);
    check(!real.ok && real.error.code == "unsupported_module", "plugin profile accepted the screen compiler module");
}

void system_tool_accepts_audited_imports_only(const Bytes& compiler) {
    Budgets tool; tool.module_bytes = 2u << 20; tool.memory_pages = 128;
    const auto real = inspect_module(compiler, tool, ModuleProfile::system_tool);
    check(real.ok, "system_tool rejected the audited compiler module: " + real.error.message);
    const auto path_open = module_with_import("wasi_snapshot_preview1", "path_open", {0x7f, 0x7f, 0x7f, 0x7f, 0x7f, 0x7e, 0x7e, 0x7f, 0x7f}, {0x7f}, {0x41, 0});
    const auto rejected = inspect_module(path_open, tool, ModuleProfile::system_tool);
    check(!rejected.ok && rejected.error.message == "Unsupported import", "system_tool accepted wasi path_open");
    const auto wrong_signature = module_with_import("smoothie_compiler_v1", "source_size", {0x7f, 0x7f}, {0x7f}, {0x41, 0});
    check(!inspect_module(wrong_signature, tool, ModuleProfile::system_tool).ok, "system_tool accepted a mistyped source_size");
    const auto plugin_import = module_with_import("smoothie_control_v1", "host_log", {0x7f, 0x7f, 0x7f}, {0x7f}, {0x41, 0});
    check(!inspect_module(plugin_import, tool, ModuleProfile::system_tool).ok, "system_tool accepted a plugin import");
}

void source_read_out_of_bounds_traps_cleanly(const Bytes& compiler, const std::string& root) {
    // run(): source_read(path = 65530, len = 100, 0, dst = 0, 10): the path span leaves the 1-page memory.
    Bytes code = {0x41}; sleb(code, 65530); code.push_back(0x41); sleb(code, 100); code.insert(code.end(), {0x42, 0, 0x41, 0, 0x41, 10, 0x10, 0});
    auto bytes = module_with_import("smoothie_compiler_v1", "source_read", {0x7f, 0x7f, 0x7e, 0x7f, 0x7f}, {0x7f}, code);
    std::string error;
    check(wamr_runtime::acquire_tool({}, error), "tool runtime: " + error);
    {
        wamr_runtime::ToolScope scope;
        char message[128] = {};
        auto module = wasm_runtime_load(bytes.data(), std::uint32_t(bytes.size()), message, sizeof message);
        check(module != nullptr, std::string("hand-made module did not load: ") + message);
        auto instance = module ? wasm_runtime_instantiate(module, 16384, 0, message, sizeof message) : nullptr;
        check(instance != nullptr, std::string("hand-made module did not instantiate: ") + message);
        if (instance) {
            compiler_imports::JobContext context;
            wasm_runtime_set_custom_data(instance, &context);
            auto env = wasm_runtime_create_exec_env(instance, 16384);
            std::uint32_t cells[1] = {};
            const bool ran = wasm_runtime_call_wasm(env, wasm_runtime_lookup_function(instance, "run"), 0, cells);
            const char* exception = wasm_runtime_get_exception(instance);
            check(!ran && exception && std::string(exception).find("out of bounds") != std::string::npos,
                  std::string("out-of-bounds source_read did not trap: ") + (exception ? exception : "no exception"));
            wasm_runtime_destroy_exec_env(env);
            wasm_runtime_deinstantiate(instance);
        }
        if (module) wasm_runtime_unload(module);
    }
    wamr_runtime::release_tool();
    // The runtime still serves a real compile afterwards.
    CompilerModuleOptions options;
    options.expected_sha256 = screen_source_sha256(compiler);
    auto loaded = ScreenCompilerModule::load(compiler, options);
    check(loaded.ok, "compiler did not load after the trap: " + loaded.error.message);
    if (!loaded.ok) return;
    CompileInput input;
    input.source_path = "3d-printer/print-confirm.yaml";   // sources live in an interface folder
    input.target.width = 360; input.target.height = 360; input.target.shape = Viewport::Shape::round;
    input.read = [&](std::string_view path) -> std::optional<SourceFile> {
        auto b = file(std::filesystem::path(root) / "demos" / std::string(path));
        if (b.empty()) return std::nullopt;
        return SourceFile{std::string(path), b, SourceStamp{b.size(), 1}};
    };
    input.registry = &generated_component_registry();
    input.registry_sha256 = generated_registry_sha256_bytes();
    const auto wasm = loaded.value->compile(input);
    const auto native = compile_source(input);
    const auto first = [](const CompileResult& r) { return r.ok ? std::string("ok") : r.diagnostics.empty() ? std::string("none") : r.diagnostics[0].code + " " + r.diagnostics[0].message; };
    check(wasm.ok && native.ok && wasm.pack == native.pack, "module pack differs from the native pack after the trap (wasm: " + first(wasm) + "; native: " + first(native) + ")");
}

void digest_mismatch_rejected_before_instantiate(const Bytes& compiler) {
    const auto before = wamr_runtime::tool_bytes();
    CompilerModuleOptions options;
    options.expected_sha256 = std::string(64, '0');
    auto wrong = ScreenCompilerModule::load(compiler, options);
    check(!wrong.ok && wrong.error.code == "compiler_missing", "a wrong expected digest was accepted");
    auto tampered = compiler;
    tampered[tampered.size() / 2] ^= 1;
    options.expected_sha256 = screen_source_sha256(compiler);
    auto flipped = ScreenCompilerModule::load(tampered, options);
    check(!flipped.ok && flipped.error.code == "compiler_missing", "a tampered module was accepted");
    check(wamr_runtime::tool_bytes() == before, "WAMR allocated for a module that failed the digest check");
    auto empty = ScreenCompilerModule::load({}, options);
    check(!empty.ok && empty.error.code == "compiler_missing", "an empty module was accepted");
}

void timeout_120s_aborts_job_and_frees_arena(const Bytes& compiler, const std::string& root) {
    std::uint64_t clock = 1000;
    CompilerModuleOptions options;
    options.expected_sha256 = screen_source_sha256(compiler);
    options.now_ms = [&] { return clock; };
    auto loaded = ScreenCompilerModule::load(compiler, options);
    check(loaded.ok, "compiler did not load: " + loaded.error.message);
    if (!loaded.ok) return;
    check(wamr_runtime::tool_bytes() > 0, "the loaded module holds no tool memory");
    CompileInput input;
    input.source_path = "3d-printer/print-confirm.yaml";   // sources live in an interface folder
    input.target.width = 360; input.target.height = 360;
    input.read = [&](std::string_view path) -> std::optional<SourceFile> {
        clock += 121000;   // the first read takes "121 s": the next import call is past the 120 s deadline
        auto b = file(std::filesystem::path(root) / "demos" / std::string(path));
        return SourceFile{std::string(path), b, SourceStamp{b.size(), 1}};
    };
    input.registry = &generated_component_registry();
    input.registry_sha256 = generated_registry_sha256_bytes();
    const auto result = loaded.value->compile(input);
    check(!result.ok && result.diagnostics.size() == 1 && result.diagnostics[0].code == "compiler_timeout",
          "a job past 120 s was not aborted with compiler_timeout (" + (result.diagnostics.empty() ? std::string("ok") : result.diagnostics[0].code) + ")");
    check(!loaded.value->usable(), "a timed-out instance stayed usable");
    loaded.value.reset();
    check(wamr_runtime::tool_bytes() == 0, "tool memory not freed after the timed-out module was dropped: " + std::to_string(wamr_runtime::tool_bytes()));
}

void customize_via_wasm_equals_native(const Bytes& compiler) {
    const std::string source = "schema_version: \"0.1\"\nid: home\nroot:\n  id: amount\n  kind: number_input\n  step: 1 # authored\n  value: 10\n";
    const Bytes bytes(source.begin(), source.end());
    CompilerModuleOptions options;
    options.expected_sha256 = screen_source_sha256(compiler);
    auto loaded = ScreenCompilerModule::load(compiler, options);
    check(loaded.ok, "compiler did not load: " + loaded.error.message);
    if (!loaded.ok) return;
    ScreenCustomization edit;
    edit.screen_id = "home"; edit.node_id = "amount"; edit.change.kind = ScreenCustomization::Kind::increment; edit.change.step = 0.25;
    const auto native = customize_screen_yaml(bytes, bytes, edit, Limits{}, &generated_component_registry());
    const auto wasm = loaded.value->customize(bytes, bytes, edit, Limits{});
    check(native.ok && wasm.ok && native.value.bytes == wasm.value.bytes && native.value.changed == wasm.value.changed &&
          native.value.target_pointer == wasm.value.target_pointer, "customization through the module differs from the native one");
    edit.node_id = "missing";
    const auto native_error = customize_screen_yaml(bytes, bytes, edit, Limits{}, &generated_component_registry());
    const auto wasm_error = loaded.value->customize(bytes, bytes, edit, Limits{});
    check(!native_error.ok && !wasm_error.ok && native_error.error.code == wasm_error.error.code, "customization error codes differ");
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: sc_compiler_module_cases MODULE.wasm REPOSITORY_ROOT\n"); return 2; }
    const auto compiler = file(argv[1]);
    const std::string root = argv[2];
    const std::vector<std::pair<const char*, std::function<void()>>> cases = {
        {"plugin_profile_still_rejects_wasi", [&] { plugin_profile_still_rejects_wasi(compiler); }},
        {"system_tool_accepts_audited_imports_only", [&] { system_tool_accepts_audited_imports_only(compiler); }},
        {"source_read_out_of_bounds_traps_cleanly", [&] { source_read_out_of_bounds_traps_cleanly(compiler, root); }},
        {"digest_mismatch_rejected_before_instantiate", [&] { digest_mismatch_rejected_before_instantiate(compiler); }},
        {"timeout_120s_aborts_job_and_frees_arena", [&] { timeout_120s_aborts_job_and_frees_arena(compiler, root); }},
        {"customize_via_wasm_equals_native", [&] { customize_via_wasm_equals_native(compiler); }},
    };
    for (const auto& [label, run] : cases) {
        const int before = failures;
        run();
        std::printf("{\"type\":\"case\",\"name\":\"%s\",\"result\":\"%s\"}\n", label, failures == before ? "passed" : "failed");
    }
    std::printf("{\"type\":\"summary\",\"suite\":\"system tool\",\"cases\":%zu,\"failed\":%d}\n", cases.size(), failures);
    return failures ? 1 : 0;
}
