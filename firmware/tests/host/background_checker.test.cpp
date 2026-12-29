// Host tests for BackgroundChecker (plan Task 4.5, §3.7): idle-time quick and deep passes, sweeping, card swaps.
#include "sc_platform/background_checker.hpp"
#include "content_store_fakes.hpp"

using namespace sc_test;
using smoothie_control::Bytes;
using smoothie_control::Viewport;
namespace {
using Step = BackgroundChecker::Step;
Viewport round360() {
    Viewport v;
    v.shape = Viewport::Shape::round;
    v.width = v.height = 360;
    return v;
}
std::string screen_yaml(const std::string& id, bool with_frame = false, size_t padding = 0) {
    std::string text = "schema_version: \"0.1\"\nid: \"" + id + "\"\n" + (with_frame ? "frame: \"frame.yaml\"\n" : "") +
                       "root:\n  kind: \"container\"\n  id: \"" + id + "-root\"\n  children:\n"
                       "    - {kind: \"button\", id: \"jog\", text: \"Jog\"}\n";
    for (size_t i = 0; i < padding / 100; ++i) text += "# " + std::string(97, 'x') + "\n";
    return text;
}
const char* kFrame =
    "schema_version: \"0.1\"\nid: \"frame\"\nroot:\n  kind: \"container\"\n  id: \"frame-root\"\n  children:\n"
    "    - {kind: \"container\", id: \"outlet\", outlet: true}\n";

struct Fixture {
    fs::path root = make_root("background-checker");
    ContentFiles files{root.string(), ""};
    CountingStore store{files};
    CheckedSet checked;
    NativeCompilerBackend backend;
    ManualWorker worker;
    CompileService service{store, checked, backend, worker.poster(), run_inline};
    BackgroundChecker checker{store, checked, service, round360(), smoothie_control::generated_registry_sha256_bytes()};
    std::vector<ContentPath> reloads;
    uint64_t now = 0;
    Fixture() {
        files.subscribe([this](const ChangeEvent& event) {
            checked.invalidate(event);
            checker.on_change(event);
        });
        checker.set_reload_listener([this](const ContentPath& path) { reloads.push_back(path); });
        int64_t mtime = 1763600000;
        auto add = [&](const std::string& below, const std::string& text) {
            put(root / "data/screens/src" / below, text);
            set_mtime(root / "data/screens/src" / below, mtime++);
        };
        add("cnc/package.yaml", "schema_version: \"0.1\"\npackage_id: p\npackage_version: \"1\"\nentry_screen: home.yaml\n");
        add("cnc/frame.yaml", kFrame);
        add("cnc/home.yaml", screen_yaml("home", true));
        add("cnc/a.yaml", screen_yaml("a"));
        add("cnc/b.yaml", screen_yaml("b"));
        add("cnc/plain.yaml", screen_yaml("plain"));
        add("cnc/sub/c.yaml", screen_yaml("c"));
        checker.set_interface(ContentRoot::sd, "cnc", "cnc/home.yaml", std::nullopt);
    }
    ~Fixture() { fs::remove_all(root); }
    uint64_t gen() const { return files.generation(ContentRoot::sd); }
    uint64_t key(const std::string& below) const { return CheckedSet::key(ContentRoot::sd, below); }
    void compile_all() {
        for (const char* path : {"cnc/frame.yaml", "cnc/home.yaml", "cnc/a.yaml", "cnc/b.yaml", "cnc/plain.yaml", "cnc/sub/c.yaml"})
            service.submit(CompileJob{ContentRoot::sd, path, round360(), CompileJob::Priority::background}, {});
        worker.run_all();
    }
    // Polls 50 ms apart until the checker reports idle (or `limit` polls); returns the number of worked slices.
    int pump(int limit = 2000) {
        int worked = 0;
        for (int i = 0; i < limit; ++i) {
            now += 50;
            const auto step = checker.poll(now);
            if (step == Step::idle) return worked;
            if (step == Step::worked) ++worked;
        }
        return worked;
    }
    // Brings the checker to rest: quick and first deep rotation done, background compiles run.
    void settle() {
        for (int i = 0; i < 4; ++i) {
            pump();
            worker.run_all();
        }
    }
    int io() const { return store.total_reads() + store.total_stats() + int(store.lists.size()); }
};
smoothie_control::PackHeader header_with(std::vector<std::string> dependencies, std::vector<std::string> links) {
    smoothie_control::PackHeader header;
    for (auto& dependency : dependencies) header.dependencies.push_back(smoothie_control::PackDependency{std::move(dependency), {}});
    header.links = std::move(links);
    return header;
}

void does_nothing_within_quiet_period_after_input() {
    Fixture f;
    f.checker.on_input();
    CHECK(f.checker.poll(0) == Step::waiting_quiet);
    CHECK(f.checker.poll(500) == Step::waiting_quiet);
    CHECK(f.checker.poll(999) == Step::waiting_quiet);
    CHECK(f.io() == 0);
    CHECK(f.checker.poll(1000) == Step::worked);
    // Slices are at least 50 ms apart.
    CHECK(f.checker.poll(1010) == Step::waiting_quiet);
    CHECK(f.checker.poll(1050) == Step::worked);
}
void queue_order_focus_deps_then_links_then_entry_then_rest() {
    Fixture f;
    f.compile_all();
    f.checked.clear(ContentRoot::sd);
    f.store.reset_counts();
    f.checker.set_focus(src("cnc/b.yaml"), header_with({"cnc/frame.yaml"}, {"cnc/plain.yaml"}));
    f.pump();
    std::vector<std::string> first_seen;
    for (const auto& path : f.store.stat_log)
        // package.yaml is stat'ed as a dependency of every screen, never queued as a file of its own.
        if (content_layout::starts_with(path, "data/screens/src/") && path != "data/screens/src/cnc/package.yaml" &&
            std::find(first_seen.begin(), first_seen.end(), path) == first_seen.end())
            first_seen.push_back(path);
    const std::vector<std::string> expected{"data/screens/src/cnc/b.yaml", "data/screens/src/cnc/frame.yaml",
                                            "data/screens/src/cnc/plain.yaml", "data/screens/src/cnc/home.yaml",
                                            "data/screens/src/cnc/a.yaml", "data/screens/src/cnc/sub/c.yaml"};
    CHECK(first_seen.size() >= expected.size());
    CHECK(std::vector<std::string>(first_seen.begin(), first_seen.begin() + std::min(first_seen.size(), expected.size())) == expected);
    // Metadata is never compiled or hashed as a file of its own.
    CHECK(f.store.reads["data/screens/src/cnc/package.yaml"] == 0);
    // Equal device stamps: every screen marked without a restamp or a recompile (the deep pass hashes afterwards).
    CHECK(f.checker.counters().quick_checks == 6);
    CHECK(f.checker.counters().restamps == 0);
    CHECK(f.service.counters().ok == 6);
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/sub/c.yaml")));
    CHECK(f.checker.counters().checked == 6);
}
void slice_reads_at_most_16_KiB() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/big.yaml", screen_yaml("big", false, 40000));
    f.compile_all();
    f.service.submit(CompileJob{ContentRoot::sd, "cnc/big.yaml", round360(), CompileJob::Priority::background}, {});
    f.worker.run_all();
    CHECK(fs::exists(f.root / "data/screens/compiled/round-360/cnc/big.scpk"));
    f.checked.clear(ContentRoot::sd);
    set_mtime(f.root / "data/screens/src/cnc/big.yaml", 1763700000);  // touched: hash needed
    f.store.reset_counts();
    int max_reads_per_poll = 0;
    for (int i = 0; i < 400; ++i) {
        const int before = f.store.reads_under("data/screens/src/");
        f.now += 50;
        if (f.checker.poll(f.now) == Step::idle) break;
        max_reads_per_poll = std::max(max_reads_per_poll, f.store.reads_under("data/screens/src/") - before);
    }
    CHECK(f.store.largest_range <= 16384);
    CHECK(f.store.reads["data/screens/src/cnc/big.yaml"] >= 3);  // ~40 KB in 16 KiB slices
    CHECK(max_reads_per_poll <= 1);
    CHECK(f.checker.counters().restamps >= 1);
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/big.yaml")));
}
void quick_pass_compiles_missing_pack_in_background() {
    Fixture f;
    f.pump();
    CHECK(f.service.queued() >= 5);
    CHECK(!f.service.foreground_active());
    f.worker.run_all();
    CHECK(fs::exists(f.root / "data/screens/compiled/round-360/cnc/home.scpk"));
    CHECK(fs::exists(f.root / "data/screens/compiled/round-360/cnc/sub/c.scpk"));
    CHECK(f.checker.counters().compiles_ok >= 6);
    CHECK(f.checker.counters().compiles_failed == 0);
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/home.yaml")));
}
void deep_pass_detects_same_stamp_change() {
    Fixture f;
    f.compile_all();
    f.settle();
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/plain.yaml")));
    // Same size, same mtime, other bytes, written behind the device's back.
    auto text = screen_yaml("plain");
    text.replace(text.find("Jog"), 3, "Gog");
    put(f.root / "data/screens/src/cnc/plain.yaml", text);
    set_mtime(f.root / "data/screens/src/cnc/plain.yaml", 1763600005);
    const auto mismatches_before = f.checker.counters().deep_mismatches;
    f.now += 600000;
    f.pump();
    CHECK(f.checker.counters().deep_mismatches == mismatches_before + 1);
    CHECK(!f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/plain.yaml")));
    CHECK(f.service.queued() == 1);
    CHECK(f.reloads.size() == 1 && f.reloads[0].relative == "data/screens/src/cnc/plain.yaml");
    f.worker.run_all();
    const auto pack = get(f.root / "data/screens/compiled/round-360/cnc/plain.scpk");
    const auto header = smoothie_control::read_pack_header(reinterpret_cast<const uint8_t*>(pack.data()), pack.size(), {});
    CHECK(header.ok);
    std::array<uint8_t, 32> digest{};
    mbedtls_sha256(reinterpret_cast<const uint8_t*>(text.data()), text.size(), digest.data(), 0);
    CHECK(header.ok && header.value.source.sha256 == digest);
}
void deep_pass_bounds_a_source_that_grew_after_compilation() {
    Fixture f;
    f.compile_all();
    f.settle();
    const auto before = f.checker.counters().deep_mismatches;
    put(f.root / "data/screens/src/cnc/plain.yaml", std::string(smoothie_control::Limits{}.max_document_bytes + 1, 'x'));
    f.store.reset_counts();
    f.now += 600000;
    f.pump();
    CHECK(f.store.reads["data/screens/src/cnc/plain.yaml"] == 17);
    CHECK(f.service.queued() == 1);
    CHECK(f.checker.counters().deep_mismatches == before);
    CHECK(f.reloads.empty());
}
void deep_rotation_respects_period() {
    Fixture f;
    f.compile_all();
    f.settle();
    const auto deep = f.checker.counters().deep_checks;
    CHECK(deep == 6);  // every screen hashed once
    f.store.reset_counts();
    f.now += 300000;
    CHECK(f.checker.poll(f.now) == Step::idle);
    f.now += 290000;  // the first deep rotation started a second or two before settle() ended
    CHECK(f.checker.poll(f.now) == Step::idle);
    CHECK(f.io() == 0);
    f.now += 130000;
    CHECK(f.checker.poll(f.now) == Step::worked);
    f.pump();
    CHECK(f.checker.counters().deep_checks == 2 * deep);
}
void requested_deep_rotation_starts_at_once() {
    // "Recheck all screens": the checked set is cleared and a deep rotation runs now, not at the next period.
    Fixture f;
    f.compile_all();
    f.settle();
    const auto deep = f.checker.counters().deep_checks;
    f.now += 1000;
    CHECK(f.checker.poll(f.now) == Step::idle);
    f.checked.clear(ContentRoot::sd);
    f.checker.request_deep_rotation();
    f.pump();
    CHECK(f.checker.counters().deep_checks == 2 * deep);
    // A deep pass verifies and repairs packs; it does not refill the checked set (the next open's stamp check does).
    CHECK(!f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/a.yaml")));
    // The request is consumed: the next poll is idle again.
    f.now += 1000;
    CHECK(f.checker.poll(f.now) == Step::idle);
}
void unchanged_focus_and_unrelated_writes_do_no_io() {
    Fixture f;
    f.compile_all();
    const auto focus = header_with({"cnc/frame.yaml"}, {"cnc/plain.yaml"});
    f.checker.set_focus(src("cnc/home.yaml"), focus);
    f.settle();
    f.store.reset_counts();
    f.checker.on_change({{ContentRoot::sd, "jobs/test.gcode"}, ChangeKind::written, ChangeOrigin::mtp, f.gen()});
    f.checker.set_focus(src("cnc/home.yaml"), focus);
    CHECK(f.checker.poll(f.now += 50) == Step::idle);
    CHECK(f.io() == 0);
    f.checker.set_focus(src("cnc/home.yaml"), header_with({}, {"cnc/a.yaml"}));
    CHECK(f.checker.poll(f.now += 50) == Step::worked);
    f.checker.set_interface(ContentRoot::builtin, {}, {}, std::nullopt);
    CHECK(f.checker.poll(f.now += 50) == Step::idle);
    CHECK(f.checked.open_tickets() == 0);
}
void volume_serial_change_resets() {
    Fixture f;
    f.compile_all();
    f.settle();
    CHECK(f.checked.size() == 6);
    const auto generation = f.gen();
    f.store.serial = 0x12345678u;
    f.now += 700000;
    CHECK(f.checker.poll(f.now) == Step::worked);
    CHECK(f.gen() == generation + 1);
    CHECK(f.checked.size() == 0);
    // The next rotation re-checks the new card (stamps match: marked again).
    f.pump();
    CHECK(f.checked.size() == 6);
}
void orphan_pack_and_tmp_removed() {
    Fixture f;
    f.compile_all();
    put(f.root / "data/screens/compiled/round-360/cnc/unreadable.scpk", "keep");
    f.store.fail_stat_path = "data/screens/src/cnc/unreadable.yaml";
    put(f.root / "data/screens/compiled/round-360/cnc/gone.scpk", "orphan");
    put(f.root / "data/screens/src/cnc/.x.sc-tmp-1", "partial");
    put(f.root / "data/screens/src/.trash-cnc-1/home.yaml", "old");
    const std::vector<std::string> keep = {
        "cnc/part.sc-tmp-notes.txt", "cnc/.x.sc-tmp-1.txt", "cnc/.trash-cnc-1/user",
        ".trash-cnc-backup/home.yaml", ".trash-absent-1/home.yaml", ".trash-cnc-2"
    };
    for (const auto& path : keep) put(f.root / "data/screens/src" / path, "retain");
    f.pump();
    CHECK(!fs::exists(f.root / "data/screens/compiled/round-360/cnc/gone.scpk"));
    CHECK(!fs::exists(f.root / "data/screens/src/cnc/.x.sc-tmp-1"));
    CHECK(!fs::exists(f.root / "data/screens/src/.trash-cnc-1"));
    CHECK(fs::exists(f.root / "data/screens/compiled/round-360/cnc/home.scpk"));
    for (const auto& path : keep) CHECK(fs::exists(f.root / "data/screens/src" / path));
    CHECK(fs::exists(f.root / "data/screens/compiled/round-360/cnc/unreadable.scpk"));
    CHECK(f.checker.counters().orphans_removed == 3);
    for (const auto& [path, origin] : f.store.remove_log) CHECK(origin == ChangeOrigin::sweeper);
    CHECK(f.store.remove_log.size() == 3);
}
void input_aborts_slice_and_restarts_file() {
    Fixture f;
    put(f.root / "data/screens/src/cnc/big.yaml", screen_yaml("big", false, 40000));
    f.compile_all();
    f.service.submit(CompileJob{ContentRoot::sd, "cnc/big.yaml", round360(), CompileJob::Priority::background}, {});
    f.worker.run_all();
    f.checked.clear(ContentRoot::sd);
    set_mtime(f.root / "data/screens/src/cnc/big.yaml", 1763700000);
    f.checker.set_focus(src("cnc/big.yaml"), {});
    f.store.reset_counts();
    // Run until the first 16 KiB slice of big.yaml has been read.
    for (int i = 0; i < 50 && f.store.reads["data/screens/src/cnc/big.yaml"] == 0; ++i) f.checker.poll(f.now += 50);
    CHECK(f.store.reads["data/screens/src/cnc/big.yaml"] == 1);
    CHECK(f.store.stats["data/screens/src/cnc/big.yaml"] == 1);
    f.checker.on_input();
    CHECK(f.checker.poll(f.now += 50) == Step::waiting_quiet);
    CHECK(f.checker.poll(f.now += 500) == Step::waiting_quiet);
    f.now += 1000;
    // Until the quick pass has restamped and marked it (the deep rotation that follows would read it again).
    for (int i = 0; i < 400 && !f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/big.yaml")); ++i) f.checker.poll(f.now += 50);
    CHECK(f.store.stats["data/screens/src/cnc/big.yaml"] == 2);  // restarted from its stat
    CHECK(f.store.reads["data/screens/src/cnc/big.yaml"] == 1 + 3);  // and re-read from offset 0
    CHECK(f.checked.contains(ContentRoot::sd, f.gen(), f.key("cnc/big.yaml")));
    CHECK(f.checker.counters().restamps == 1);
}
void foreground_compile_pauses_checker() {
    Fixture f;
    f.service.submit(CompileJob{ContentRoot::sd, "cnc/home.yaml", round360(), CompileJob::Priority::foreground}, {});
    CHECK(f.checker.poll(f.now += 50) == Step::waiting_quiet);
    CHECK(f.io() == 0);
    f.worker.run_all();
    CHECK(f.checker.poll(f.now += 50) == Step::worked);
}
}  // namespace

int main() {
    does_nothing_within_quiet_period_after_input();
    queue_order_focus_deps_then_links_then_entry_then_rest();
    slice_reads_at_most_16_KiB();
    quick_pass_compiles_missing_pack_in_background();
    deep_pass_detects_same_stamp_change();
    deep_pass_bounds_a_source_that_grew_after_compilation();
    deep_rotation_respects_period();
    requested_deep_rotation_starts_at_once();
    unchanged_focus_and_unrelated_writes_do_no_io();
    volume_serial_change_resets();
    orphan_pack_and_tmp_removed();
    input_aborts_slice_and_restarts_file();
    foreground_compile_pauses_checker();
    return finish("background-checker");
}
