// Host tests for PackLoader (plan Task 4.3, §3.6): the decision ladder from checked bit to foreground compile.
#include "sc_platform/pack_loader.hpp"
#include "content_store_fakes.hpp"
#include <mbedtls/sha256.h>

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
std::string screen_yaml(const std::string& id, bool with_frame = true) {
    return "schema_version: \"0.1\"\nid: \"" + id + "\"\n" + (with_frame ? "frame: \"frame.yaml\"\n" : "") +
           "root:\n  kind: \"container\"\n  id: \"" + id + "-root\"\n  children:\n"
           "    - {kind: \"button\", id: \"jog\", text: \"Jog\", events: {activate: [{kind: navigate, target: \"jog.yaml\"}]}}\n";
}
const char* kFrame =
    "schema_version: \"0.1\"\nid: \"frame\"\nroot:\n  kind: \"container\"\n  id: \"frame-root\"\n  children:\n"
    "    - {kind: \"container\", id: \"outlet\", outlet: true}\n";

/** The native compiler, or a missing one (`compiler_missing`). */
struct SwitchBackend final : ScreenCompilerBackend {
    NativeCompilerBackend native;
    bool missing = false;
    int calls = 0;
    CompileResult compile(const CompileInput& input) override {
        ++calls;
        if (!missing) return native.compile(input);
        CompileResult result;
        result.diagnostics.push_back(CompileDiagnostic{input.source_path, 0, 0, "compiler_missing",
                                                       "data/system/screen-compiler-v3.wasm missing"});
        return result;
    }
};
/** Packs compiled straight from YAML strings, served as the builtin root. */
std::map<std::string, Bytes> builtin_packs() {
    std::map<std::string, std::string> sources{
        {"system/compiling.yaml", screen_yaml("compiling", false)},
        {"system/compile-error.yaml", screen_yaml("compile-error", false)},
        {"demo/home.yaml", screen_yaml("demo-home", false)}};
    std::map<std::string, Bytes> out;
    for (const auto& [path, text] : sources) {
        smoothie_control::CompileInput input;
        input.source_path = path;
        input.target = round360();
        const auto bytes = bytes_of(text);
        input.read = [&](std::string_view p) -> std::optional<smoothie_control::SourceFile> {
            if (p != path) return std::nullopt;
            return smoothie_control::SourceFile{path, bytes, {bytes.size(), 1}};
        };
        input.registry = &smoothie_control::generated_component_registry();
        input.registry_sha256 = smoothie_control::generated_registry_sha256_bytes();
        auto result = smoothie_control::compile_source(input);
        if (!result.ok) std::abort();
        out[path] = result.pack;
    }
    return out;
}

struct Fixture {
    fs::path root = make_root("pack-loader");
    ContentFiles files{root.string(), ""};
    CountingStore store{files};
    CheckedSet checked;
    SwitchBackend backend;
    ManualWorker worker;
    CompileService service{store, checked, backend, worker.poster(), run_inline};
    std::map<std::string, Bytes> builtin = builtin_packs();
    std::unique_ptr<PackLoader> loader;
    explicit Fixture(Viewport target = round360(), std::array<uint8_t, 32> registry = smoothie_control::generated_registry_sha256_bytes()) {
        files.subscribe([this](const ChangeEvent& event) { checked.invalidate(event); });
        loader = std::make_unique<PackLoader>(store, checked, service, target, smoothie_control::Limits{}, registry,
                                              [this](std::string_view path) -> std::optional<Bytes> {
                                                  auto at = builtin.find(std::string(path));
                                                  if (at == builtin.end()) return std::nullopt;
                                                  return at->second;
                                              });
        put(root / "data/screens/src/cnc/frame.yaml", kFrame);
        put(root / "data/screens/src/cnc/home.yaml", screen_yaml("home"));
        put(root / "data/screens/src/cnc/plain.yaml", screen_yaml("plain", false));
        set_mtime(root / "data/screens/src/cnc/frame.yaml", 1763600000);
        set_mtime(root / "data/screens/src/cnc/home.yaml", 1763600001);
        set_mtime(root / "data/screens/src/cnc/plain.yaml", 1763600002);
    }
    ~Fixture() { fs::remove_all(root); }
    uint64_t gen() const { return files.generation(ContentRoot::sd); }
    uint64_t key(const std::string& below) const { return CheckedSet::key(ContentRoot::sd, below); }
    fs::path pack(const std::string& stem, const std::string& target = "round-360") const {
        return root / "data/screens/compiled" / target / (stem + ".scpk");
    }
    // On-device compile through the service (device stamps, marks, writes FORMAT).
    void device_compile(const std::string& below) {
        service.submit(CompileJob{ContentRoot::sd, below, round360(), CompileJob::Priority::background}, {});
        worker.run_all();
    }
    // What sc-compile on a PC writes: pc_stamps, FORMAT, plain file writes (no ContentFiles events).
    void pc_compile(const std::string& below) {
        smoothie_control::CompileInput input;
        input.source_path = below;
        input.target = round360();
        input.pc_stamps = true;
        input.read = [this](std::string_view p) -> std::optional<smoothie_control::SourceFile> {
            const auto path = root / "data/screens/src" / std::string(p);
            if (!fs::exists(path)) return std::nullopt;
            const auto text = get(path);
            struct stat st{};
            ::stat(path.c_str(), &st);
            return smoothie_control::SourceFile{std::string(p), bytes_of(text), {uint64_t(st.st_size), int64_t(st.st_mtime)}};
        };
        input.registry = &smoothie_control::generated_component_registry();
        input.registry_sha256 = smoothie_control::generated_registry_sha256_bytes();
        const auto result = smoothie_control::compile_source(input);
        CHECK(result.ok);
        const auto stem = below.substr(0, below.rfind('.'));
        put(pack(stem), std::string(result.pack.begin(), result.pack.end()));
        put(root / "data/screens/compiled/FORMAT",
            smoothie_control::compiled_format_line(smoothie_control::generated_registry_sha256_bytes()) + "\n");
    }
    std::vector<LoadedContent> load(const std::string& below, ContentRoot content_root = ContentRoot::sd) {
        std::vector<LoadedContent> out;
        loader->load(src(below, content_root), [&out](LoadedContent loaded) { out.push_back(std::move(loaded)); });
        worker.run_all();  // deliveries from the compile run before `out` goes out of scope
        return out;
    }
};
std::string id_of(const LoadedContent& loaded) { return loaded.screen ? loaded.screen->id : std::string("<none>"); }

void checked_file_loads_with_zero_source_reads_and_zero_stats() {
    Fixture f;
    f.device_compile("cnc/home.yaml");
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/home.yaml")));
    f.store.reset_counts();
    const auto got = f.load("cnc/home.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack && id_of(got[0]) == "home");
    CHECK(f.store.total_stats() == 0);
    CHECK(f.store.reads_under("data/screens/src/") == 0);
    CHECK(f.store.reads["data/screens/compiled/round-360/cnc/home.scpk"] == 1);
    CHECK(f.loader->counters().bit_hits == 1);
    CHECK(f.loader->counters().last_decode_us > 0);  // `storage status` reports the read/decode split of this open
}
void unchecked_matching_stamp_loads_without_source_read() {
    Fixture f;
    f.device_compile("cnc/home.yaml");
    f.checked.clear(ContentRoot::sd);
    f.store.reset_counts();
    const auto got = f.load("cnc/home.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack && id_of(got[0]) == "home");
    CHECK(f.store.reads_under("data/screens/src/") == 0);
    CHECK(f.store.stats["data/screens/src/cnc/home.yaml"] == 1);
    CHECK(f.store.stats["data/screens/src/cnc/frame.yaml"] == 1);
    CHECK(f.store.total_stats() == 2);
    CHECK(f.loader->counters().stamp_hits == 1);
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/home.yaml")));
    CHECK(f.backend.calls == 1);  // the device compile only
}
void pc_stamps_force_one_hash_then_restamp() {
    Fixture f;
    f.pc_compile("cnc/plain.yaml");
    f.store.reset_counts();
    auto got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack && id_of(got[0]) == "plain");
    CHECK(f.store.reads["data/screens/src/cnc/plain.yaml"] == 1);
    CHECK(f.store.write_log.size() == 1 && f.store.write_log[0].first == "data/screens/compiled/round-360/cnc/plain.scpk" &&
          f.store.write_log[0].second == ChangeOrigin::compiler);
    CHECK(f.loader->counters().hash_restamps == 1);
    CHECK(f.backend.calls == 0);
    const auto restamped = get(f.pack("cnc/plain"));
    const auto header = smoothie_control::read_pack_header(reinterpret_cast<const uint8_t*>(restamped.data()), restamped.size(), {});
    CHECK(header.ok && !header.value.pc_stamps);
    // After a reset the device stamps match: no source read.
    f.files.notify_volume_reset(ContentRoot::sd);
    f.store.reset_counts();
    got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack);
    CHECK(f.store.reads_under("data/screens/src/") == 0);
    CHECK(f.loader->counters().stamp_hits == 1);
}
void large_inputs_are_hashed_in_blocks() {
    Fixture f;
    std::string padding;
    for (unsigned line = 0; line < 768; ++line) padding += "# " + std::string(96, 'a') + "\n";
    put(f.root / "data/screens/src/cnc/home.yaml", screen_yaml("home", true) + padding);
    put(f.root / "data/screens/src/cnc/frame.yaml", std::string(kFrame) + padding);
    f.pc_compile("cnc/home.yaml");
    f.store.reset_counts();
    const auto got = f.load("cnc/home.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack && id_of(got[0]) == "home");
    CHECK(f.store.largest_range > 0 && f.store.largest_range <= 4096);
    CHECK(f.loader->counters().hash_restamps == 1);
    CHECK(f.backend.calls == 0);
}

void stamp_differs_hash_equal_restamps_no_compile() {
    Fixture f;
    f.device_compile("cnc/home.yaml");
    f.checked.clear(ContentRoot::sd);
    set_mtime(f.root / "data/screens/src/cnc/home.yaml", 1763609999);  // touched, same bytes
    f.store.reset_counts();
    const auto got = f.load("cnc/home.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack && id_of(got[0]) == "home");
    CHECK(f.store.reads["data/screens/src/cnc/home.yaml"] == 1);
    CHECK(f.store.reads["data/screens/src/cnc/frame.yaml"] == 0);  // its stamp still matches
    CHECK(f.loader->counters().hash_restamps == 1);
    CHECK(f.loader->counters().compiles == 0);
    CHECK(f.backend.calls == 1);
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/home.yaml")));
}
void hash_differs_compiles_foreground_and_delivers_placeholder_then_screen() {
    Fixture f;
    f.device_compile("cnc/home.yaml");
    f.checked.clear(ContentRoot::sd);
    // Edited while the card was elsewhere: the old pack is still there.
    put(f.root / "data/screens/src/cnc/home.yaml", screen_yaml("home2"));
    set_mtime(f.root / "data/screens/src/cnc/home.yaml", 1763605000);
    std::vector<LoadedContent> first, second;
    f.loader->load(src("cnc/home.yaml"), [&](LoadedContent loaded) { first.push_back(std::move(loaded)); });
    CHECK(first.size() == 1 && first[0].kind == LoadedContent::Kind::compiling_placeholder && id_of(first[0]) == "compiling");
    CHECK(first.size() == 1 && first[0].header.source_path == "cnc/home.yaml");
    CHECK(f.service.foreground_active());
    f.loader->load(src("cnc/home.yaml"), [&](LoadedContent loaded) { second.push_back(std::move(loaded)); });
    f.worker.run_all();
    CHECK(first.size() == 2 && first[1].kind == LoadedContent::Kind::pack && id_of(first[1]) == "home2");
    CHECK(second.size() == 2 && second[1].kind == LoadedContent::Kind::pack && id_of(second[1]) == "home2");
    CHECK(f.loader->counters().compiles == 2);
    CHECK(f.service.counters().deduplicated == 1);  // both opens shared one job
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/home.yaml")));
}
void dependency_stamp_change_recompiles() {
    Fixture f;
    f.device_compile("cnc/home.yaml");
    f.checked.clear(ContentRoot::sd);
    put(f.root / "data/screens/src/cnc/frame.yaml", std::string(kFrame) + "title: \"changed\"\n");
    set_mtime(f.root / "data/screens/src/cnc/frame.yaml", 1763605000);
    const auto got = f.load("cnc/home.yaml");
    CHECK(got.size() == 2 && got[1].kind == LoadedContent::Kind::pack);
    CHECK(f.loader->counters().compiles == 1);
    CHECK(f.backend.calls == 2);
}
void compile_failure_delivers_error_screen() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/broken.yaml", "schema_version: \"0.1\"\nid: \"broken\"\nroot: [\n  - x\n");
    const auto got = f.load("cnc/broken.yaml");
    CHECK(got.size() == 2);
    CHECK(got.size() == 2 && got[1].kind == LoadedContent::Kind::compile_error && id_of(got[1]) == "compile-error");
    CHECK(got.size() == 2 && !got[1].diagnostics.empty());
    if (got.size() == 2 && !got[1].diagnostics.empty()) {
        CHECK(got[1].diagnostics[0].path == "cnc/broken.yaml");
        CHECK(got[1].diagnostics[0].line > 0);
    }
    CHECK(!fs::exists(f.pack("cnc/broken")));
    CHECK(!f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/broken.yaml")));
}
void different_screen_at_a_checked_path_is_recompiled() {
    Fixture f;
    f.device_compile("cnc/home.yaml");
    f.device_compile("cnc/plain.yaml");
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/plain.yaml")));
    put(f.pack("cnc/plain"), get(f.pack("cnc/home")));
    const auto got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 2 && got.back().kind == LoadedContent::Kind::pack && id_of(got.back()) == "plain");
    CHECK(f.loader->counters().bit_hits == 0 && f.loader->counters().compiles == 1);
}

void format_changed_on_the_same_card_is_rechecked() {
    Fixture f;
    f.device_compile("cnc/plain.yaml");
    f.checked.clear(ContentRoot::sd);
    CHECK(f.load("cnc/plain.yaml").size() == 1);
    CHECK(f.loader->counters().stamp_hits == 1);
    const auto generation = f.gen();
    CHECK(f.files.write_atomic({ContentRoot::sd, "data/screens/compiled/FORMAT"},
                               bytes_of("other-format"), ChangeOrigin::mtp).ok());
    CHECK(f.gen() == generation);
    f.store.reset_counts();
    const auto got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 2 && id_of(got.back()) == "plain");
    CHECK(f.loader->counters().stamp_hits == 1 && f.loader->counters().compiles == 1);
    CHECK(f.store.reads["data/screens/compiled/FORMAT"] >= 1);
}

void foreign_target_or_abi_is_stale() {
    {
        // A pack for another target copied to this target's path.
        Fixture f;
        f.device_compile("cnc/plain.yaml");
        Fixture rect(rect800());
        rect.service.submit(CompileJob{ContentRoot::sd, "cnc/plain.yaml", rect800(), CompileJob::Priority::background}, {});
        rect.worker.run_all();
        put(f.pack("cnc/plain"), get(rect.pack("cnc/plain", "rect-800x480")));
        f.checked.clear(ContentRoot::sd);
        const auto got = f.load("cnc/plain.yaml");
        CHECK(got.size() == 2 && got[1].kind == LoadedContent::Kind::pack);
        CHECK(f.loader->counters().compiles == 1);
    }
    {
        // Another compiler ABI.
        Fixture f;
        f.device_compile("cnc/plain.yaml");
        auto bytes = get(f.pack("cnc/plain"));
        bytes[12] = 2;
        bytes[13] = bytes[14] = bytes[15] = 0;
        put(f.pack("cnc/plain"), bytes);
        f.checked.clear(ContentRoot::sd);
        const auto got = f.load("cnc/plain.yaml");
        CHECK(got.size() == 2 && got[1].kind == LoadedContent::Kind::pack);
        CHECK(f.loader->counters().compiles == 1);
    }
    {
        // compiled/FORMAT from another registry: stale although the stamps match.
        Fixture f;
        f.device_compile("cnc/plain.yaml");
        put(f.root / "data/screens/compiled/FORMAT", smoothie_control::compiled_format_line({}) + "\n");
        f.checked.clear(ContentRoot::sd);
        const auto got = f.load("cnc/plain.yaml");
        CHECK(got.size() == 2 && got[1].kind == LoadedContent::Kind::pack);
        CHECK(f.loader->counters().compiles == 1);
        CHECK(f.loader->counters().stamp_hits == 0);
        // The compile repaired FORMAT.
        CHECK(get(f.root / "data/screens/compiled/FORMAT") ==
              smoothie_control::compiled_format_line(smoothie_control::generated_registry_sha256_bytes()) + "\n");
    }
}
void missing_source_with_pack_is_not_found() {
    Fixture f;
    f.device_compile("cnc/plain.yaml");
    f.checked.clear(ContentRoot::sd);  // as after a reset: the deletion happened elsewhere
    fs::remove(f.root / "data/screens/src/cnc/plain.yaml");
    const auto got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::not_found);
    CHECK(fs::exists(f.pack("cnc/plain")));  // the orphan is left to the sweeper
    CHECK(f.backend.calls == 1);
}
void builtin_root_never_stats_or_marks() {
    Fixture f;
    auto got = f.load("demo/home.yaml", ContentRoot::builtin);
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack && id_of(got[0]) == "demo-home");
    CHECK(f.store.total_stats() == 0 && f.store.total_reads() == 0);
    CHECK(f.checked.size() == 0);
    got = f.load("demo/none.yaml", ContentRoot::builtin);
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::not_found);
    CHECK(f.loader->counters().builtin == 2);
}
void write_reset_reopen_never_serves_old_pack() {
    Fixture f;
    f.device_compile("cnc/plain.yaml");
    CHECK(fs::exists(f.pack("cnc/plain")));
    // Same size, and (no RTC) the same mtime as the old file: stamps cannot tell them apart.
    auto text = screen_yaml("plain", false);
    text.replace(text.find("Jog"), 3, "Gog");
    CHECK(f.files.write_atomic(src("cnc/plain.yaml"), bytes_of(text), ChangeOrigin::mtp).ok());
    set_mtime(f.root / "data/screens/src/cnc/plain.yaml", 1763600002);
    CHECK(!fs::exists(f.pack("cnc/plain")));  // removed before the source was published
    f.files.notify_volume_reset(ContentRoot::sd);
    CheckedSet fresh;  // a reboot: nothing in RAM survives
    (void)fresh;
    const auto got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 2 && got[1].kind == LoadedContent::Kind::pack);
    CHECK(f.loader->counters().compiles == 1);
    std::array<uint8_t, 32> digest{};
    mbedtls_sha256(reinterpret_cast<const uint8_t*>(text.data()), text.size(), digest.data(), 0);
    CHECK(got.size() == 2 && got[1].header.source.sha256 == digest);  // compiled from the new bytes
}
void registry_digest_change_is_stale() {
    std::array<uint8_t, 32> other{};
    other.fill(0xAB);
    Fixture f(round360(), other);
    f.device_compile("cnc/plain.yaml");
    f.checked.clear(ContentRoot::sd);
    const auto got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 2);
    CHECK(f.loader->counters().compiles == 1);
    CHECK(f.loader->counters().stamp_hits == 0 && f.loader->counters().bit_hits == 0);
}
void compiler_missing_still_serves_fresh_packs() {
    Fixture f;
    f.device_compile("cnc/home.yaml");
    f.device_compile("cnc/plain.yaml");
    f.backend.missing = true;
    f.checked.clear(ContentRoot::sd);
    auto got = f.load("cnc/home.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack && id_of(got[0]) == "home");
    put(f.root / "data/screens/src/cnc/plain.yaml", screen_yaml("plain2", false));
    set_mtime(f.root / "data/screens/src/cnc/plain.yaml", 1763605000);
    got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 2 && got[1].kind == LoadedContent::Kind::compile_error);
    CHECK(got.size() == 2 && !got[1].diagnostics.empty() && got[1].diagnostics[0].code == "compiler_missing");
}
void non_source_path_is_not_found() {
    Fixture f;
    std::vector<LoadedContent> got;
    f.loader->load(ContentPath{ContentRoot::sd, "config.yaml"}, [&](LoadedContent l) { got.push_back(std::move(l)); });
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::not_found && got[0].diagnostics.at(0).code == "source_path");
}

// Links read-ahead (plan Task 4.7): bytes read before the open, used once, never stale.
/** A store whose read() runs `during_read` first (to change things while a read-ahead reads). */
struct HookStore final : ContentStore {
    ContentStore& inner;
    std::function<void()> during_read;
    explicit HookStore(ContentStore& s) : inner(s) {}
    Status read(const ContentPath& p, size_t limit, std::vector<uint8_t>& out) const override {
        if (during_read) during_read();
        return inner.read(p, limit, out);
    }
    Status read_blocks(const ContentPath& p, const FileStamp& stamp,
                       const std::function<void(const uint8_t*, size_t)>& consume) const override {
        return inner.read_blocks(p, stamp, consume);
    }
    Status read_range(const ContentPath& p, uint64_t o, size_t c, std::vector<uint8_t>& out) const override { return inner.read_range(p, o, c, out); }
    Status stat(const ContentPath& p, FileStamp& out) const override { return inner.stat(p, out); }
    Status list(const ContentPath& d, size_t m, std::vector<DirectoryEntry>& out) const override { return inner.list(d, m, out); }
    Status write_atomic(const ContentPath& p, const std::vector<uint8_t>& b, ChangeOrigin o) override { return inner.write_atomic(p, b, o); }
    Status write_atomic_if(const ContentPath& p, const std::vector<uint8_t>& b, ChangeOrigin o,
                           const std::vector<ContentWriteExpectation>& e) override { return inner.write_atomic_if(p, b, o, e); }
    Status remove(const ContentPath& p, ChangeOrigin o) override { return inner.remove(p, o); }
    Status remove_tree(const ContentPath& p, ChangeOrigin o, const Operation& op) override { return inner.remove_tree(p, o, op); }
    Status make_directories(const ContentPath& p, ChangeOrigin o) override { return inner.make_directories(p, o); }
    size_t open_sessions() const override { return inner.open_sessions(); }
    Status volume_serial(ContentRoot r, uint32_t& out) const override { return inner.volume_serial(r, out); }
    uint64_t generation(ContentRoot r) const override { return inner.generation(r); }
    void notify_volume_reset(ContentRoot r) override { inner.notify_volume_reset(r); }
};
constexpr const char* kPlainPack = "data/screens/compiled/round-360/cnc/plain.scpk";
constexpr const char* kHomePack = "data/screens/compiled/round-360/cnc/home.scpk";

void read_ahead_serves_a_linked_pack_without_reading_it_again() {
    Fixture f;
    PackReadAhead ahead;
    f.loader->set_read_ahead(&ahead);
    f.device_compile("cnc/home.yaml");
    f.device_compile("cnc/plain.yaml");
    CHECK(!ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/home.yaml"}));
    CHECK(ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/home.yaml", "cnc/plain.yaml"}));
    CHECK(ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/plain.yaml"})); // pending
    f.store.reset_counts();
    CHECK(ahead.fill_one(f.store));   // plain (the screen itself is never read ahead)
    CHECK(!ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/plain.yaml"})); // already loaded
    CHECK(!ahead.fill_one(f.store));  // nothing else wanted
    CHECK(f.store.reads[kPlainPack] == 1 && f.store.reads[kHomePack] == 0);
    auto got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 1 && got[0].kind == LoadedContent::Kind::pack && id_of(got[0]) == "plain");
    CHECK(f.store.reads[kPlainPack] == 1);  // served from the read-ahead
    CHECK(ahead.counters().reads == 1 && ahead.counters().hits == 1);
    got = f.load("cnc/plain.yaml");  // used once: the next open reads the file
    CHECK(got.size() == 1 && id_of(got[0]) == "plain" && f.store.reads[kPlainPack] == 2);
    CHECK(ahead.counters().misses == 1);
}
void read_ahead_keeps_at_most_two_packs_and_prefers_the_last_transition() {
    Fixture f;
    PackReadAhead ahead;
    put(f.root / "data/screens/src/cnc/a.yaml", screen_yaml("a", false));
    put(f.root / "data/screens/src/cnc/b.yaml", screen_yaml("b", false));
    for (const char* s : {"cnc/a.yaml", "cnc/b.yaml", "cnc/plain.yaml"}) f.device_compile(s);
    const std::vector<std::string> links{"cnc/a.yaml", "cnc/b.yaml", "cnc/plain.yaml"};
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", links);
    f.store.reset_counts();
    while (ahead.fill_one(f.store)) {}
    CHECK(f.store.total_reads() == 2 && f.store.reads[kPlainPack] == 0);  // kMaxPacks, in link order
    ahead.want(ContentRoot::sd, "round-360", "cnc/plain.yaml", {});        // the user went home -> plain
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", links);      // and back home
    f.store.reset_counts();
    CHECK(ahead.fill_one(f.store));
    CHECK(f.store.reads[kPlainPack] == 1);  // the remembered next screen comes first
    CHECK(ahead.fill_one(f.store));  // a single return still allows exploration
    ahead.want(ContentRoot::sd, "round-360", "cnc/plain.yaml", {});
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", links);
    f.store.reset_counts();
    CHECK(ahead.fill_one(f.store));
    CHECK(!ahead.fill_one(f.store) && f.store.reads[kPlainPack] == 1);
    std::vector<uint8_t> consumed;
    CHECK(ahead.take(ContentPath{ContentRoot::sd, kPlainPack}, f.gen(), consumed) && !consumed.empty());
    // Leaving the pair immediately restores both slots. Skip duplicate and self links.
    ahead.want(ContentRoot::sd, "round-360", "cnc/a.yaml",
               {"cnc/a.yaml", "cnc/b.yaml", "cnc/b.yaml", "cnc/plain.yaml"});
    f.store.reset_counts();
    CHECK(ahead.fill_one(f.store) && ahead.fill_one(f.store) && !ahead.fill_one(f.store));
    CHECK(f.store.reads[kPlainPack] == 1 && f.store.total_reads() == 2);
}
void read_ahead_evicts_only_the_oldest_transition() {
    Fixture f;
    f.device_compile("cnc/plain.yaml");
    const std::vector<std::string> links{"cnc/home.yaml", "cnc/plain.yaml"};
    for (int steps : {30, 31}) {
        PackReadAhead ahead;
        ahead.want(ContentRoot::sd, "round-360", "origin.yaml", {});
        ahead.want(ContentRoot::sd, "round-360", "cnc/plain.yaml", {});
        for (int i = 0; i < steps; ++i)
            ahead.want(ContentRoot::sd, "round-360", std::to_string(i) + ".yaml", {});
        // Returning to origin records transition 32 or 33 respectively.
        CHECK(ahead.want(ContentRoot::sd, "round-360", "origin.yaml", links));
        f.store.reset_counts();
        CHECK(ahead.fill_one(f.store));
        CHECK(f.store.reads[kPlainPack] == (steps == 30 ? 1 : 0));
        CHECK(f.store.reads[kHomePack] == (steps == 31 ? 1 : 0));
    }
}
void read_ahead_never_serves_bytes_older_than_a_pack_write() {
    Fixture f;
    PackReadAhead ahead;
    f.files.subscribe([&ahead](const ChangeEvent& event) { ahead.on_change(event); });
    f.loader->set_read_ahead(&ahead);
    f.device_compile("cnc/plain.yaml");
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/plain.yaml"});
    CHECK(ahead.fill_one(f.store));
    // A recompile after the read (here: another source, same pack path) replaces the pack.
    put(f.root / "data/screens/src/cnc/plain.yaml", screen_yaml("plain2", false));
    set_mtime(f.root / "data/screens/src/cnc/plain.yaml", 1763605000);
    f.device_compile("cnc/plain.yaml");
    f.store.reset_counts();
    auto got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 1 && id_of(got[0]) == "plain2" && f.store.reads[kPlainPack] == 1);
    CHECK(ahead.counters().hits == 0);
    // Cleared, not re-armed: nothing is read until the next delivered screen wants its links again.
    CHECK(!ahead.fill_one(f.store));
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/plain.yaml"});
    CHECK(ahead.fill_one(f.store));
    got = f.load("cnc/plain.yaml");
    CHECK(got.size() == 1 && id_of(got[0]) == "plain2" && ahead.counters().hits == 1 && f.store.reads[kPlainPack] == 2);
}
void read_ahead_never_serves_a_pack_whose_source_was_rewritten_unnoticeably() {
    // Same size and (no RTC) the same mtime: only the write itself can tell the old pack is stale.
    Fixture f;
    PackReadAhead ahead;
    f.files.subscribe([&ahead](const ChangeEvent& event) { ahead.on_change(event); });
    f.loader->set_read_ahead(&ahead);
    f.device_compile("cnc/plain.yaml");
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/plain.yaml"});
    CHECK(ahead.fill_one(f.store));
    auto text = screen_yaml("plain", false);
    text.replace(text.find("Jog"), 3, "Gog");
    CHECK(f.files.write_atomic(src("cnc/plain.yaml"), bytes_of(text), ChangeOrigin::mtp).ok());
    set_mtime(f.root / "data/screens/src/cnc/plain.yaml", 1763600002);
    const auto got = f.load("cnc/plain.yaml");
    CHECK(ahead.counters().hits == 0);
    std::array<uint8_t, 32> digest{};
    mbedtls_sha256(reinterpret_cast<const uint8_t*>(text.data()), text.size(), digest.data(), 0);
    CHECK(!got.empty() && got.back().kind == LoadedContent::Kind::pack && got.back().header.source.sha256 == digest);
}
void unrelated_compilation_keeps_prefetched_bytes() {
    Fixture f;
    f.device_compile("cnc/plain.yaml");
    PackReadAhead ahead;
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/plain.yaml"});
    CHECK(ahead.fill_one(f.store));
    ahead.on_change({{ContentRoot::flash, ""}, ChangeKind::volume_reset, ChangeOrigin::unknown, 1});
    ahead.on_change({{ContentRoot::sd, kHomePack}, ChangeKind::written, ChangeOrigin::compiler, 0});
    std::vector<uint8_t> out;
    CHECK(ahead.take({ContentRoot::sd, kPlainPack}, f.gen(), out) && !out.empty());
}

void read_ahead_drops_a_read_raced_by_a_change() {
    Fixture f;
    PackReadAhead ahead;
    f.device_compile("cnc/plain.yaml");
    HookStore hooked(f.store);
    hooked.during_read = [&] {
        ahead.on_change(ChangeEvent{ContentPath{ContentRoot::sd, kPlainPack}, ChangeKind::written, ChangeOrigin::compiler, 0});
    };
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/plain.yaml"});
    CHECK(ahead.fill_one(hooked));
    std::vector<uint8_t> out;
    CHECK(!ahead.take(ContentPath{ContentRoot::sd, kPlainPack}, f.gen(), out));
    CHECK(ahead.counters().dropped == 1 && ahead.counters().reads == 0);
    // Wanted again, read without interference, then served once.
    hooked.during_read = nullptr;
    ahead.want(ContentRoot::sd, "round-360", "cnc/home.yaml", {"cnc/plain.yaml"});
    CHECK(ahead.fill_one(hooked));
    CHECK(ahead.take(ContentPath{ContentRoot::sd, kPlainPack}, f.gen(), out) && !out.empty());
    CHECK(!ahead.fill_one(hooked));  // still wanted, already used: not read again
    // A volume reset (or any other change) clears a read entry.
    ahead.want(ContentRoot::sd, "round-360", "cnc/other.yaml", {"cnc/plain.yaml"});
    CHECK(ahead.fill_one(hooked));
    ahead.on_change(ChangeEvent{ContentPath{ContentRoot::sd, ""}, ChangeKind::volume_reset, ChangeOrigin::unknown, 0});
    out.clear();
    CHECK(!ahead.take(ContentPath{ContentRoot::sd, kPlainPack}, f.gen(), out));
}
}  // namespace

int main() {
    checked_file_loads_with_zero_source_reads_and_zero_stats();
    unchecked_matching_stamp_loads_without_source_read();
    pc_stamps_force_one_hash_then_restamp();
    large_inputs_are_hashed_in_blocks();
    stamp_differs_hash_equal_restamps_no_compile();
    hash_differs_compiles_foreground_and_delivers_placeholder_then_screen();
    dependency_stamp_change_recompiles();
    compile_failure_delivers_error_screen();
    different_screen_at_a_checked_path_is_recompiled();
    format_changed_on_the_same_card_is_rechecked();
    foreign_target_or_abi_is_stale();
    missing_source_with_pack_is_not_found();
    builtin_root_never_stats_or_marks();
    write_reset_reopen_never_serves_old_pack();
    registry_digest_change_is_stale();
    compiler_missing_still_serves_fresh_packs();
    non_source_path_is_not_found();
    read_ahead_serves_a_linked_pack_without_reading_it_again();
    read_ahead_keeps_at_most_two_packs_and_prefers_the_last_transition();
    read_ahead_evicts_only_the_oldest_transition();
    read_ahead_never_serves_bytes_older_than_a_pack_write();
    read_ahead_never_serves_a_pack_whose_source_was_rewritten_unnoticeably();
    unrelated_compilation_keeps_prefetched_bytes();
    read_ahead_drops_a_read_raced_by_a_change();
    return finish("pack-loader");
}
