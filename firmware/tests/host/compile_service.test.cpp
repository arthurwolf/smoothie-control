// Host tests for CompileService and NativeCompilerBackend (plan Task 4.2, §3.8).
#include "sc_platform/compile_service.hpp"
#include "content_store_fakes.hpp"
#ifdef SC_TEST_WASM_BACKEND
#include <smoothie_control/core.hpp>
#include <cstdlib>
#include <fstream>
#include <iterator>
#endif

using namespace sc_test;
using smoothie_control::Bytes;
using smoothie_control::CompileDiagnostic;
using smoothie_control::CompileInput;
using smoothie_control::CompileResult;
using smoothie_control::Viewport;
namespace {
Viewport round360() {
    Viewport v;
    v.shape = Viewport::Shape::round;
    v.width = v.height = 360;
    return v;
}
Viewport rect800() {
    Viewport v;
    v.width = 800;
    v.height = 480;
    return v;
}
CompileJob job(const std::string& source, CompileJob::Priority priority = CompileJob::Priority::background,
               Viewport target = round360()) {
    return CompileJob{ContentRoot::sd, source, target, priority};
}

/** Reads the source (and `dependencies`) through the reader and packs the source bytes; no YAML involved. */
struct FakeBackend final : ScreenCompilerBackend {
    std::vector<std::string> compiled;
    std::vector<std::string> dependencies;
    bool fail = false;
    std::function<void(const CompileInput&)> during;  // runs after the reads, before returning
    CompileResult compile(const CompileInput& input) override {
        compiled.push_back(input.source_path);
        CompileResult result;
        const auto source = input.read(input.source_path);
        if (!source) {
            result.diagnostics.push_back(CompileDiagnostic{input.source_path, 0, 0, "source_missing", "missing"});
            return result;
        }
        for (const auto& dependency : dependencies)
            if (auto file = input.read(dependency))
                result.header.dependencies.push_back(smoothie_control::PackDependency{dependency, {file->stamp.size, file->stamp.mtime, {}}});
        if (during) during(input);
        if (fail) {
            result.diagnostics.push_back(CompileDiagnostic{input.source_path, 3, 7, "yaml_invalid", "bad indentation"});
            return result;
        }
        result.ok = true;
        result.header.source_path = input.source_path;
        result.pack = bytes_of("PACK ");
        result.pack.insert(result.pack.end(), source->bytes.begin(), source->bytes.end());
        return result;
    }
};

struct Fixture {
    fs::path root = make_root("compile-service");
    ContentFiles files{root.string(), ""};
    CountingStore store{files};
    CheckedSet checked;
    FakeBackend backend;
    ManualWorker worker;
    CompileService service{store, checked, backend, worker.poster(), run_inline};
    Fixture() { files.subscribe([this](const ChangeEvent& event) { checked.invalidate(event); }); }
    uint64_t gen() const { return files.generation(ContentRoot::sd); }
    ~Fixture() { fs::remove_all(root); }
};

void deduplicates_same_job_and_calls_both_callbacks() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "id: home\n");
    int first = 0, second = 0;
    f.service.submit(job("cnc/home.yaml"), [&](const CompileResult& r) { first += r.ok; });
    f.service.submit(job("cnc/home.yaml"), [&](const CompileResult& r) { second += r.ok; });
    f.service.submit(job("cnc/home.yaml", CompileJob::Priority::background, rect800()), {});  // another target: separate job
    CHECK(f.service.queued() == 2);
    CHECK(f.service.counters().deduplicated == 1);
    CHECK(f.worker.posted.size() == 1);  // one drain posted, not one per submit
    f.worker.run_all();
    CHECK(first == 1 && second == 1);
    CHECK(f.backend.compiled.size() == 2);
    CHECK(f.service.counters().ok == 2);
    CHECK(fs::exists(f.root / "data/screens/compiled/round-360/cnc/home.scpk"));
    CHECK(fs::exists(f.root / "data/screens/compiled/rect-800x480/cnc/home.scpk"));
}
void rejected_dispatch_finishes_waiters_and_can_restart() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "id: home\n");
    int failures_seen = 0, successes = 0;
    const auto rejected = [&](const CompileResult& r) {
        CHECK(!r.ok && !r.diagnostics.empty() && r.diagnostics.front().code == "compiler_unavailable");
        ++failures_seen;
    };
    f.worker.accepting = false;
    f.service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), rejected);
    CHECK(failures_seen == 1 && !f.service.foreground_active() && f.service.queued() == 0);
    f.worker.accepting = true;
    const auto accepted = [&](const CompileResult& r) { if (r.ok) ++successes; };
    f.service.submit(job("cnc/home.yaml"), accepted);
    f.service.submit(job("cnc/other.yaml"), rejected);
    f.service.submit(job("cnc/other.yaml"), rejected);
    f.worker.accepting = false;  // A continuation can also be refused.
    CHECK(f.worker.run_all() == 1);
    CHECK(failures_seen == 3 && successes == 1 && f.service.queued() == 0);
    CHECK(f.service.counters().dropped == 2);
    f.worker.accepting = true;
    f.service.submit(job("cnc/home.yaml"), accepted);
    CHECK(f.worker.run_all() == 1 && successes == 2);
}

void publishing_reuses_format_until_changed() {
    Fixture f;
    const std::string format = "data/screens/compiled/FORMAT";
    put(f.root / "data/screens/src/cnc/home.yaml", "id: home\n");
    const auto publish = [&] {
        f.service.submit(job("cnc/home.yaml"), [](const CompileResult& result) { CHECK(result.ok); });
        CHECK(f.worker.run_all() == 1);
    };
    publish();  // Create marker.
    publish();  // Verify new bytes once.
    publish();
    CHECK(f.store.reads[format] == 2 && f.store.writes[format] == 1);
    CHECK(f.files.write_atomic({ContentRoot::sd, format}, bytes_of("outdated"), ChangeOrigin::mtp).ok());
    publish();
    CHECK(f.store.reads[format] == 3 && f.store.writes[format] == 2);
    CHECK(get(f.root / format) == smoothie_control::compiled_format_line({}) + "\n");
    publish();
    publish();
    CHECK(f.store.reads[format] == 4 && f.store.writes[format] == 2);
}

void foreground_jumps_background_queue() {
    Fixture f;
    for (const char* name : {"b1", "b2", "f1", "f2", "b3"}) put(f.root / "data/screens/src/cnc" / (std::string(name) + ".yaml"), name);
    f.service.submit(job("cnc/b1.yaml"), {});
    f.service.submit(job("cnc/b2.yaml"), {});
    f.service.submit(job("cnc/f1.yaml", CompileJob::Priority::foreground), {});
    CHECK(f.service.foreground_active());
    f.service.submit(job("cnc/f2.yaml", CompileJob::Priority::foreground), {});
    f.service.submit(job("cnc/b3.yaml"), {});
    // A background job asked again in the foreground moves ahead of the other background jobs.
    f.service.submit(job("cnc/b3.yaml", CompileJob::Priority::foreground), {});
    f.worker.run_all();
    const std::vector<std::string> expected{"cnc/f1.yaml", "cnc/f2.yaml", "cnc/b3.yaml", "cnc/b1.yaml", "cnc/b2.yaml"};
    CHECK(f.backend.compiled == expected);
    CHECK(!f.service.foreground_active());
    // A running job is not interrupted: a foreground submit during a background compile runs next.
    f.backend.compiled.clear();
    f.service.submit(job("cnc/b1.yaml"), {});
    f.service.submit(job("cnc/b2.yaml"), {});
    f.backend.during = [&](const CompileInput& input) {
        if (input.source_path == "cnc/b1.yaml") f.service.submit(job("cnc/f1.yaml", CompileJob::Priority::foreground), {});
    };
    f.worker.run_all();
    CHECK((f.backend.compiled == std::vector<std::string>{"cnc/b1.yaml", "cnc/f1.yaml", "cnc/b2.yaml"}));
}
void queue_bounded_at_32_drops_oldest_background() {
    Fixture f;
    std::vector<std::string> dropped;
    for (int i = 0; i < 33; ++i)
        f.service.submit(job("cnc/s" + std::to_string(i) + ".yaml"), [&, i](const CompileResult& r) {
            if (!r.ok && !r.diagnostics.empty() && r.diagnostics[0].code == "compile_queue_full") dropped.push_back("s" + std::to_string(i));
        });
    CHECK(f.service.queued() == CompileService::kMaxQueued);
    CHECK(dropped == std::vector<std::string>{"s0"});
    CHECK(f.service.counters().dropped == 1);
    // A foreground job on a full queue also drops the oldest background job.
    f.service.submit(job("cnc/fg.yaml", CompileJob::Priority::foreground), {});
    CHECK((dropped == std::vector<std::string>{"s0", "s1"}));
    CHECK(f.service.queued() == CompileService::kMaxQueued);
    // 32 foreground jobs: the next one is refused with the same diagnostic.
    Fixture g;
    for (int i = 0; i < 32; ++i) g.service.submit(job("cnc/f" + std::to_string(i) + ".yaml", CompileJob::Priority::foreground), {});
    bool refused = false;
    g.service.submit(job("cnc/extra.yaml", CompileJob::Priority::foreground),
                     [&](const CompileResult& r) { refused = !r.ok && r.diagnostics.at(0).code == "compile_queue_full"; });
    CHECK(refused);
    CHECK(g.service.queued() == CompileService::kMaxQueued);
}
void writes_pack_then_marks_then_calls_back() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "id: home\n");
    put(f.root / "data/screens/src/cnc/theme.yaml", "theme\n");
    f.backend.dependencies = {"cnc/theme.yaml"};
    const auto key = CheckedSet::key(ContentRoot::sd, "cnc/home.yaml");
    std::vector<std::string> order;
    f.files.subscribe([&](const ChangeEvent& event) {
        if (event.path.relative == "data/screens/compiled/round-360/cnc/home.scpk" && event.kind == ChangeKind::written) {
            CHECK(event.origin == ChangeOrigin::compiler);
            order.push_back(f.checked.contains(ContentRoot::sd, f.gen(), key) ? "written-after-mark" : "written");
        }
    });
    f.service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) {
        CHECK(r.ok);
        order.push_back(f.checked.contains(ContentRoot::sd, f.gen(), key) ? "callback-marked" : "callback-unmarked");
    });
    f.worker.run_all();
    CHECK((order == std::vector<std::string>{"written", "callback-marked"}));
    CHECK(get(f.root / "data/screens/compiled/round-360/cnc/home.scpk") == "PACK id: home\n");
    // The dependency was recorded: writing it clears the root.
    f.files.write_atomic(src("cnc/theme.yaml"), bytes_of("theme 2\n"), ChangeOrigin::mtp);
    CHECK(!f.checked.contains(ContentRoot::sd, f.gen(), key));
}
void pack_write_failure_still_delivers() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "id: home\n");
    f.store.fail_write_prefix = "data/screens/compiled/";
    bool delivered = false;
    f.service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) {
        delivered = r.ok && !r.pack.empty();
    });
    f.worker.run_all();
    CHECK(delivered);
    CHECK(!f.checked.contains(ContentRoot::sd, f.gen(), CheckedSet::key(ContentRoot::sd, "cnc/home.yaml")));
    CHECK(!fs::exists(f.root / "data/screens/compiled/round-360/cnc/home.scpk"));
    CHECK(f.service.counters().write_failures == 1);
    CHECK(f.service.counters().ok == 1);
}
void compile_failure_marks_nothing() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "id: [\n");
    f.backend.fail = true;
    CompileResult seen;
    f.service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) { seen = r; });
    f.worker.run_all();
    CHECK(!seen.ok);
    CHECK(seen.diagnostics.size() == 1 && seen.diagnostics[0].line == 3 && seen.diagnostics[0].code == "yaml_invalid");
    CHECK(f.checked.size() == 0);
    CHECK(!fs::exists(f.root / "data/screens/compiled/round-360/cnc/home.scpk"));
    CHECK(f.store.writes.empty());
    CHECK(f.service.counters().failed == 1);
}
void source_changed_during_compile_is_compiled_again() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "id: old\n");
    int edits = 0;
    f.backend.during = [&](const CompileInput&) {
        if (edits++ == 0) f.files.write_atomic(src("cnc/home.yaml"), bytes_of("id: new\n"), ChangeOrigin::mtp);
    };
    int calls = 0;
    std::string delivered;
    f.service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) {
        ++calls;
        delivered.assign(r.pack.begin(), r.pack.end());
    });
    f.worker.run_all();
    CHECK(calls == 1);
    CHECK(f.backend.compiled.size() == 2);
    CHECK(f.service.counters().conflicts == 1);
    CHECK(delivered == "PACK id: new\n");
    CHECK(get(f.root / "data/screens/compiled/round-360/cnc/home.scpk") == "PACK id: new\n");
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), CheckedSet::key(ContentRoot::sd, "cnc/home.yaml")));
}
void source_created_after_reported_absent_conflicts() {
    // An optional file the compiler found absent (package.yaml) that appears during the compile is a conflict too.
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "id: home\n");
    f.backend.dependencies = {"cnc/package.yaml"};
    int edits = 0;
    f.backend.during = [&](const CompileInput&) {
        if (edits++ == 0) f.files.write_atomic(src("cnc/package.yaml"), bytes_of("entry_screen: home.yaml\n"), ChangeOrigin::mtp);
    };
    f.service.submit(job("cnc/home.yaml"), {});
    f.worker.run_all();
    CHECK(f.service.counters().conflicts == 1);
    CHECK(f.backend.compiled.size() == 2);
}
void retry_keeps_foreground_priority_when_merged() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "old");
    int callbacks = 0;
    auto done = [&](const CompileResult& r) {
        CHECK(r.ok && r.pack == bytes_of("PACK new"));
        ++callbacks;
    };
    f.backend.during = [&](const CompileInput&) {
        if (f.backend.compiled.size() != 1) return;
        f.service.submit(job("cnc/later.yaml"), {});
        f.service.submit(job("cnc/home.yaml"), done);
        put(f.root / "data/screens/src/cnc/home.yaml", "new");
    };
    f.service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), done);
    CHECK(f.worker.run_one());
    CHECK(f.service.foreground_active() && f.service.queued() == 2);
    CHECK(f.worker.run_one());
    CHECK(callbacks == 2 && !f.service.foreground_active());
    f.worker.run_all();
}

void retry_obeys_queue_limit_when_an_edit_fills_the_queue() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "old");
    int dropped = 0;
    f.backend.during = [&](const CompileInput&) {
        if (f.backend.compiled.size() != 1) return;
        for (size_t i = 0; i < CompileService::kMaxQueued; ++i)
            f.service.submit(job("cnc/new" + std::to_string(i) + ".yaml"), [&](const CompileResult& r) {
                if (!r.ok && r.diagnostics.at(0).code == "compile_queue_full") {
                    CHECK(f.service.queued() == CompileService::kMaxQueued);
                    ++dropped;
                }
            });
        put(f.root / "data/screens/src/cnc/home.yaml", "new");
    };
    f.service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), {});
    CHECK(f.worker.run_one());
    CHECK(f.service.queued() == CompileService::kMaxQueued && dropped == 1);
    CHECK(f.service.counters().dropped == 1);
    f.worker.run_all();
}

void repeated_conflict_and_card_swap_never_deliver_stale_bytes() {
    for (bool swap : {false, true}) {
        Fixture f;
        put(f.root / "data/screens/src/cnc/home.yaml", "initial");
        f.backend.during = [&](const CompileInput&) {
            if (swap) f.files.notify_volume_reset(ContentRoot::sd);
            else put(f.root / "data/screens/src/cnc/home.yaml", std::to_string(f.backend.compiled.size()));
        };
        int called = 0;
        f.service.submit(job("cnc/home.yaml"), [&](const CompileResult& r) {
            ++called;
            CHECK(!r.ok && r.pack.empty());
            CHECK(!r.diagnostics.empty() && r.diagnostics[0].code == (swap ? "content_volume_changed" : "edit_conflict"));
        });
        f.worker.run_all();
        CHECK(f.backend.compiled.size() == (swap ? 1 : 1 + CompileService::kMaxConflictRetries));
        CHECK(called == 1 && f.checked.size() == 0);
        CHECK(!fs::exists(f.root / "data/screens/compiled/round-360/cnc/home.scpk"));
    }
}

void optional_dependency_io_failure_is_not_absence() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", "home");
    f.backend.dependencies = {"cnc/package.yaml"};
    f.store.fail_stat_path = "data/screens/src/cnc/package.yaml";
    int calls = 0;
    f.service.submit(job("cnc/home.yaml"), [&](const CompileResult& r) {
        ++calls;
        CHECK(!r.ok && !r.diagnostics.empty() && r.diagnostics[0].code == "content_io_error");
    });
    f.worker.run_all();
    CHECK(calls == 1 && f.checked.size() == 0 && f.store.writes.empty());
}

void builtin_root_is_refused() {
    Fixture f;
    bool refused = false;
    f.service.submit(CompileJob{ContentRoot::builtin, "demo/home.yaml", round360(), CompileJob::Priority::foreground},
                     [&](const CompileResult& r) { refused = !r.ok; });
    f.worker.run_all();
    CHECK(refused);
    CHECK(f.backend.compiled.empty());
}
void native_backend_compiles_real_source() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml",
        "schema_version: \"0.1\"\nid: \"home\"\nroot:\n  kind: \"container\"\n  id: \"home-root\"\n  children:\n"
        "    - {kind: \"button\", id: \"jog\", text: \"Jog\", events: {activate: [{kind: navigate, target: \"jog.yaml\"}]}}\n");
    NativeCompilerBackend native;
    CompileService service{f.store, f.checked, native, f.worker.poster(), run_inline};
    CompileResult seen;
    service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) { seen = r; });
    f.worker.run_all();
    CHECK(seen.ok);
    for (const auto& d : seen.diagnostics) std::cerr << "  diagnostic " << d.path << ":" << d.line << " " << d.code << " " << d.message << "\n";
    const auto pack = get(f.root / "data/screens/compiled/round-360/cnc/home.scpk");
    const Bytes bytes(pack.begin(), pack.end());
    const auto header = smoothie_control::read_pack_header(bytes.data(), bytes.size(), {});
    CHECK(header.ok);
    if (header.ok) {
        CHECK(header.value.target == "round-360");
        CHECK(header.value.source_path == "cnc/home.yaml");
        CHECK(!header.value.pc_stamps);
        CHECK(header.value.registry_sha256 == smoothie_control::generated_registry_sha256_bytes());
        CHECK(header.value.links == std::vector<std::string>{"cnc/jog.yaml"});
    }
    const auto screen = smoothie_control::decode_screen_pack(bytes.data(), bytes.size(), {});
    CHECK(screen.ok);
}

#ifdef SC_TEST_WASM_BACKEND
// WasmCompilerBackend (plan Task 6.3). Built by native/compiler-wasm/CMakeLists.txt (it needs WAMR), run by
// native/compiler-wasm/build.sh with SC_TEST_COMPILER_WASM naming the module.
const char* kHome =
    "schema_version: \"0.1\"\nid: \"home\"\nroot:\n  kind: \"container\"\n  id: \"home-root\"\n  children:\n"
    "    - {kind: \"button\", id: \"jog\", text: \"Jog\", events: {activate: [{kind: navigate, target: \"jog.yaml\"}]}}\n";
Bytes module_bytes() {
    const char* path = std::getenv("SC_TEST_COMPILER_WASM");
    if (!path) return {};
    std::ifstream in(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(in), {});
}
WasmCompilerBackend::Options wasm_options(ContentStore& store, const std::string& sha) {
    WasmCompilerBackend::Options o;
    o.store = &store;
    o.path = "data/system/screen-compiler-v1.wasm";
    o.expected_sha256 = sha;
    return o;
}
void wasm_backend_matches_native_backend() {
    const auto module = module_bytes();
    CHECK(!module.empty());
    if (module.empty()) return;
    Fixture native_f, wasm_f;
    for (auto* f : {&native_f, &wasm_f}) put(f->root / "data/screens/src/cnc/home.yaml", kHome);
    put(wasm_f.root / "data/system/screen-compiler-v1.wasm", std::string(module.begin(), module.end()));
    NativeCompilerBackend native;
    WasmCompilerBackend wasm{wasm_options(wasm_f.store, smoothie_control::screen_source_sha256(module))};
    CompileService native_service{native_f.store, native_f.checked, native, native_f.worker.poster(), run_inline};
    CompileService wasm_service{wasm_f.store, wasm_f.checked, wasm, wasm_f.worker.poster(), run_inline};
    CompileResult a, b;
    native_service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) { a = r; });
    wasm_service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) { b = r; });
    native_f.worker.run_all();
    wasm_f.worker.run_all();
    for (const auto& d : b.diagnostics) std::cerr << "  wasm diagnostic " << d.code << " " << d.message << "\n";
    CHECK(a.ok && b.ok);
    const auto pack = "data/screens/compiled/round-360/cnc/home.scpk";
    CHECK(!get(wasm_f.root / pack).empty());
    CHECK(get(native_f.root / pack) == get(wasm_f.root / pack));
    CHECK(wasm_f.checked.size() == native_f.checked.size());
    const auto stats = wasm.stats();
    CHECK(stats.loaded && stats.loads == 1 && stats.jobs == 1 && stats.memory_pages > 0);
    // Customization goes through the same module (plan Task 6.5).
    smoothie_control::ScreenCustomization edit;
    edit.screen_id = "home"; edit.node_id = "amount"; edit.change.step = 0.5;   // Kind::increment
    const auto source = bytes_of("schema_version: \"0.1\"\nid: home\nroot:\n  id: amount\n  kind: number_input\n  step: 1\n  value: 10\n");
    const auto via_module = wasm.customize(source, source, edit, {});
    const auto via_native = smoothie_control::customize_screen_yaml(source, source, edit, {}, &smoothie_control::generated_component_registry());
    CHECK(via_module.ok == via_native.ok);
    CHECK(via_module.ok);
    if (via_module.ok && via_native.ok) CHECK(via_module.value.bytes == via_native.value.bytes);
}
void missing_module_yields_compiler_missing_diagnostic() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", kHome);
    const std::string sha(64, 'a');
    WasmCompilerBackend wasm{wasm_options(f.store, sha)};
    CompileService service{f.store, f.checked, wasm, f.worker.poster(), run_inline};
    CompileResult seen;
    service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) { seen = r; });
    f.worker.run_all();
    CHECK(!seen.ok && seen.diagnostics.size() == 1);
    if (seen.diagnostics.size() == 1) {
        CHECK(seen.diagnostics[0].code == "compiler_missing");
        CHECK(seen.diagnostics[0].message.find("data/system/screen-compiler-v1.wasm") != std::string::npos);
        CHECK(seen.diagnostics[0].message.find(sha) != std::string::npos);
    }
    CHECK(f.checked.size() == 0);
    // A module with a different digest is refused the same way (and nothing is loaded).
    const auto module = module_bytes();
    put(f.root / "data/system/screen-compiler-v1.wasm", module.empty() ? std::string("not wasm") : std::string(module.begin(), module.end()));
    service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [&](const CompileResult& r) { seen = r; });
    f.worker.run_all();
    CHECK(!seen.ok && !seen.diagnostics.empty() && seen.diagnostics[0].code == "compiler_missing");
    CHECK(!wasm.stats().loaded && wasm.stats().missing == 2);
}
void idle_module_is_released_after_30_s() {
    const auto module = module_bytes();
    if (module.empty()) return;
    Fixture f;
    put(f.root / "data/screens/src/cnc/home.yaml", kHome);
    put(f.root / "data/system/screen-compiler-v1.wasm", std::string(module.begin(), module.end()));
    std::uint64_t clock = 5000;
    auto options = wasm_options(f.store, smoothie_control::screen_source_sha256(module));
    options.now_ms = [&] { return clock; };
    WasmCompilerBackend wasm{std::move(options)};
    CompileService service{f.store, f.checked, wasm, f.worker.poster(), run_inline};
    service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [](const CompileResult&) {});
    f.worker.run_all();
    CHECK(wasm.stats().loaded);
    clock += 29999;
    CHECK(!wasm.release_if_idle());
    clock += 1;
    CHECK(wasm.release_if_idle());
    CHECK(!wasm.stats().loaded);
    // The next job loads it again.
    put(f.root / "data/screens/src/cnc/home.yaml", std::string(kHome) + "# edited\n");
    service.submit(job("cnc/home.yaml", CompileJob::Priority::foreground), [](const CompileResult&) {});
    f.worker.run_all();
    CHECK(wasm.stats().loaded && wasm.stats().loads == 2);
}
#endif
}  // namespace

int main() {
    deduplicates_same_job_and_calls_both_callbacks();
    rejected_dispatch_finishes_waiters_and_can_restart();
    publishing_reuses_format_until_changed();
    foreground_jumps_background_queue();
    queue_bounded_at_32_drops_oldest_background();
    writes_pack_then_marks_then_calls_back();
    pack_write_failure_still_delivers();
    compile_failure_marks_nothing();
    source_changed_during_compile_is_compiled_again();
    source_created_after_reported_absent_conflicts();
    retry_keeps_foreground_priority_when_merged();
    retry_obeys_queue_limit_when_an_edit_fills_the_queue();
    repeated_conflict_and_card_swap_never_deliver_stale_bytes();
    optional_dependency_io_failure_is_not_absence();
    builtin_root_is_refused();
    native_backend_compiles_real_source();
#ifdef SC_TEST_WASM_BACKEND
    wasm_backend_matches_native_backend();
    missing_module_yields_compiler_missing_diagnostic();
    idle_module_is_released_after_30_s();
#endif
    return finish("compile-service");
}
