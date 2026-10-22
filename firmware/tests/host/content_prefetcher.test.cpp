// Policy tests of the content prefetcher against a scripted platform.
#include "sc_platform/content_prefetcher.hpp"
#include "sc_platform/content_decode_budget.hpp"
#include <limits>
#include <iostream>
#include <map>
using namespace smoothie_control;
using namespace smoothie_control::platform;

static unsigned checks = 0;
#define CHECK(condition)                                                                \
    do {                                                                                \
        ++checks;                                                                       \
        if (!(condition)) {                                                             \
            std::cerr << "FAIL " << __func__ << ":" << __LINE__ << " " #condition "\n"; \
            std::exit(1);                                                               \
        }                                                                               \
    } while (false)

namespace {

/** A platform double: scripted graph and manifest, recorded actions, no real I/O. */
class FakePorts : public PrefetchPorts {
  public:
    std::vector<ContentPath> visible;
    std::map<ContentPath, std::vector<ContentPath>> graph_of_decoded;
    std::map<ContentPath, FileRecord> manifest;
    std::set<ContentPath> decoded, invalid_documents;
    bool refuse_reads = false, permit_decode = true;
    bool can_decode(size_t) override { return permit_decode; }
    std::vector<ContentPath> reads, decodes;
    unsigned cancels = 0, visible_calls = 0;

    std::vector<ContentPath> visible_targets() override {
        ++visible_calls;
        return visible;
    }
    std::vector<ContentPath> targets_of_decoded(const ContentPath &screen) override {
        auto found = graph_of_decoded.find(screen);
        return found == graph_of_decoded.end() ? std::vector<ContentPath>{} : found->second;
    }
    bool is_decoded(const ContentPath &screen) override { return decoded.count(screen) != 0; }
    std::optional<FileRecord> manifest_record(const std::string &, const ContentPath &path) override {
        auto found = manifest.find(path);
        return found == manifest.end() ? std::nullopt : std::optional<FileRecord>{found->second};
    }
    bool start_read(const std::string &, const FileRecord &record) override {
        if (refuse_reads)
            return false;
        reads.push_back(record.path);
        return true;
    }
    void cancel_read() override { ++cancels; }
    bool decode(const ContentPath &screen, const Bytes &) override {
        decodes.push_back(screen);
        if (invalid_documents.count(screen))
            return false;
        decoded.insert(screen);
        return true;
    }

    void add_file(const ContentPath &path, size_t size, const std::string &sha = "") {
        manifest[path] = FileRecord{path, size, sha.empty() ? "sha-" + path : sha, "application/yaml"};
    }
};

PrefetchedRead good_read(const FakePorts &ports, const ContentPath &path) {
    const auto &record = ports.manifest.at(path);
    return {true, record.sha256, std::make_shared<const Bytes>(record.byte_length, 1)};
}

struct Rig {
    FakePorts ports;
    ContentPrefetchConfig config;
    std::unique_ptr<ContentPrefetcher> prefetcher;
    uint64_t now = 1000;
    uint64_t scene_epoch = 0;

    Rig() {
        ports.visible = {"a.yaml", "b.yaml"};
        ports.add_file("a.yaml", 100);
        ports.add_file("b.yaml", 200);
        ports.add_file("c.yaml", 300);
    }
    void start() { prefetcher = std::make_unique<ContentPrefetcher>(config, ports); }
    PrefetchView view(bool input = false) const {
        PrefetchView value;
        value.now_ms = now;
        value.input_active = input;
        value.scheduler_idle = true;
        value.storage_idle = true;
        value.revision = "rev";
        value.screen = "home.yaml";
        value.scene_epoch = scene_epoch;
        return value;
    }
    void tick(uint64_t advance = 0, bool input = false) {
        now += advance;
        prefetcher->tick(view(input));
    }
    /** Observes the screen, waits out the quiet period, then ticks once. */
    void quiet_tick() {
        tick();
        tick(config.quiet_period_ms);
    }
    void finish(const ContentPath &path) { prefetcher->read_finished("rev", path, good_read(ports, path)); }
};

void nothing_starts_before_the_quiet_period_has_elapsed() {
    Rig rig;
    rig.start();
    rig.tick();
    rig.tick(rig.config.quiet_period_ms - 1);
    CHECK(rig.ports.reads.empty());
    rig.tick(1);
    CHECK(rig.ports.reads == std::vector<ContentPath>{"a.yaml"});
}

void a_busy_scheduler_or_missing_screen_prevents_any_action() {
    Rig rig;
    rig.start();
    rig.tick();
    auto busy = rig.view();
    busy.now_ms += 1000;
    busy.scheduler_idle = false;
    rig.prefetcher->tick(busy);
    auto nothing_visible = rig.view();
    nothing_visible.now_ms += 1000;
    nothing_visible.screen.clear();
    rig.prefetcher->tick(nothing_visible);
    CHECK(rig.ports.reads.empty());
}

void at_most_one_read_is_outstanding_and_targets_are_read_in_order() {
    Rig rig;
    rig.start();
    rig.quiet_tick();
    rig.tick(10);
    CHECK(rig.ports.reads.size() == 1 && rig.prefetcher->read_outstanding());
    rig.finish("a.yaml");
    rig.tick(10);
    CHECK(rig.ports.reads == (std::vector<ContentPath>{"a.yaml", "b.yaml"}));
}

void input_cancels_the_outstanding_read_and_the_target_is_read_again_when_quiet() {
    Rig rig;
    rig.start();
    rig.quiet_tick();
    CHECK(rig.prefetcher->read_outstanding());
    rig.tick(5, true);
    CHECK(!rig.prefetcher->read_outstanding() && rig.ports.cancels == 1);
    rig.tick(rig.config.quiet_period_ms - 1);
    CHECK(rig.ports.reads.size() == 1);
    rig.tick(1);
    CHECK(rig.ports.reads == (std::vector<ContentPath>{"a.yaml", "a.yaml"}));
}

void a_completion_after_cancellation_is_ignored() {
    Rig rig;
    rig.start();
    rig.quiet_tick();
    rig.prefetcher->cancel_outstanding();
    rig.finish("a.yaml");
    CHECK(rig.prefetcher->stats().reads_cached == 0 && rig.prefetcher->stats().cache_entries == 0);
}

void a_busy_storage_queue_postpones_reads_without_giving_up() {
    Rig rig;
    rig.start();
    rig.tick();
    auto busy = rig.view();
    busy.now_ms += 1000;
    busy.storage_idle = false;
    rig.prefetcher->tick(busy);
    CHECK(rig.ports.reads.empty());
    rig.tick(1000);
    CHECK(rig.ports.reads == std::vector<ContentPath>{"a.yaml"});
}

void a_worker_that_refuses_a_read_is_asked_again_later() {
    Rig rig;
    rig.start();
    rig.ports.refuse_reads = true;
    rig.quiet_tick();
    rig.ports.refuse_reads = false;
    rig.tick(10);
    CHECK(rig.ports.reads == std::vector<ContentPath>{"a.yaml"});
}

void a_target_that_is_already_cached_is_not_read_again() {
    Rig rig;
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    rig.tick(10);
    rig.finish("b.yaml");
    rig.tick(10);
    rig.tick(10);
    CHECK(rig.ports.reads == (std::vector<ContentPath>{"a.yaml", "b.yaml"}));
    // Revisiting the screen finds both documents still cached.
    auto elsewhere = rig.view();
    elsewhere.screen = "other.yaml";
    rig.prefetcher->tick(elsewhere);
    rig.tick(10);
    rig.tick(rig.config.quiet_period_ms);
    CHECK(rig.ports.reads.size() == 2);
}

void a_target_missing_from_the_manifest_is_remembered_and_never_asked_again() {
    Rig rig;
    rig.ports.visible = {"ghost.yaml", "a.yaml"};
    rig.start();
    rig.quiet_tick();
    CHECK(rig.ports.reads == std::vector<ContentPath>{"a.yaml"});
    rig.finish("a.yaml");
    for (int i = 0; i < 5; ++i)
        rig.tick(10);
    CHECK(rig.ports.reads.size() == 1);
}

void a_failed_read_is_not_retried_for_the_same_revision() {
    Rig rig;
    rig.start();
    rig.quiet_tick();
    rig.prefetcher->read_finished("rev", "a.yaml", PrefetchedRead{});
    rig.tick(10);
    rig.finish("b.yaml");
    for (int i = 0; i < 5; ++i)
        rig.tick(10);
    CHECK(rig.ports.reads == (std::vector<ContentPath>{"a.yaml", "b.yaml"}));
    CHECK(rig.prefetcher->stats().reads_failed == 1);
}

void a_cached_target_is_decoded_ahead_one_screen_per_tick() {
    Rig rig;
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    rig.tick(10); // starts the read of b.yaml
    CHECK(rig.ports.decodes.empty());
    rig.tick(10); // b.yaml is still outstanding, so the idle tick decodes a.yaml
    CHECK(rig.ports.decodes == std::vector<ContentPath>{"a.yaml"});
    rig.tick(10);
    CHECK(rig.ports.decodes.size() == 1);
    rig.finish("b.yaml");
    rig.tick(10);
    CHECK(rig.ports.decodes == (std::vector<ContentPath>{"a.yaml", "b.yaml"}));
}

void low_memory_preserves_bytes_without_speculative_decode() {
    CHECK(!speculative_decode_fits(1,1024*1024,65536));
    CHECK(speculative_decode_fits(100,1024*1024+6400,65536));
    CHECK(!speculative_decode_fits(101,1024*1024+6400,65536));
    CHECK(!speculative_decode_fits(std::numeric_limits<size_t>::max(),std::numeric_limits<size_t>::max(),std::numeric_limits<size_t>::max()));
    CHECK(!speculative_decode_fits(100,8*1024*1024,65535));
    CHECK(!speculative_decode_fits(20000,8*1024*1024,65536));
    Rig rig;
    rig.ports.permit_decode = false;
    rig.start();rig.quiet_tick();rig.finish("a.yaml");rig.tick(10);rig.tick(10);
    CHECK(rig.ports.decodes.empty());
    const auto cached=rig.prefetcher->take("rev",rig.ports.manifest.at("a.yaml"),1000);
    CHECK(cached && cached->size()==100);
}

void decoding_ahead_can_be_disabled_and_skips_oversized_documents() {
    Rig rig;
    rig.config.decode_ahead_max_bytes = 150;
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    rig.tick(10);
    rig.finish("b.yaml"); // 200 bytes: above the decode limit
    rig.tick(10);
    rig.tick(10);
    CHECK(rig.ports.decodes == std::vector<ContentPath>{"a.yaml"});
    Rig disabled;
    disabled.config.decode_ahead = false;
    disabled.start();
    disabled.quiet_tick();
    disabled.finish("a.yaml");
    disabled.tick(10);
    disabled.tick(10);
    CHECK(disabled.ports.decodes.empty());
}

void an_invalid_document_is_not_decoded_twice() {
    Rig rig;
    rig.ports.invalid_documents = {"a.yaml"};
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
    CHECK(rig.ports.decodes == std::vector<ContentPath>{"a.yaml"});
    CHECK(rig.prefetcher->stats().decode_failures == 1);
}

void a_screen_that_is_already_decoded_is_only_asked_for_its_layout() {
    Rig rig;
    rig.ports.decoded = {"a.yaml"};
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
    CHECK(rig.ports.decodes == std::vector<ContentPath>{"a.yaml"}); // once, to prepare its scene
    CHECK(rig.prefetcher->stats().decodes == 0 && rig.prefetcher->stats().scene_refreshes == 1);
}

void depth_one_never_asks_for_the_targets_of_decoded_screens() {
    Rig rig;
    rig.ports.graph_of_decoded["a.yaml"] = {"c.yaml"};
    rig.config.depth = 1;
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    rig.tick(10);
    rig.finish("b.yaml");
    for (int i = 0; i < 6; ++i)
        rig.tick(10);
    CHECK(std::find(rig.ports.reads.begin(), rig.ports.reads.end(), "c.yaml") == rig.ports.reads.end());
}

void depth_two_reads_the_targets_of_a_decoded_target() {
    Rig rig;
    rig.ports.graph_of_decoded["a.yaml"] = {"c.yaml", "home.yaml"};
    rig.config.depth = 2;
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    rig.tick(10);
    rig.finish("b.yaml");
    for (int i = 0; i < 6; ++i) {
        rig.tick(10);
        if (rig.prefetcher->read_outstanding() && rig.ports.reads.back() == "c.yaml")
            rig.finish("c.yaml");
    }
    CHECK(std::count(rig.ports.reads.begin(), rig.ports.reads.end(), "c.yaml") == 1);
    CHECK(std::count(rig.ports.reads.begin(), rig.ports.reads.end(), "home.yaml") == 0); // never the visible screen
}

void the_depth_setting_is_clamped_to_the_supported_range() {
    ContentPrefetchConfig config;
    config.depth = 0;
    CHECK(config.effective_depth() == 1);
    config.depth = 9;
    CHECK(config.effective_depth() == ContentPrefetchConfig::max_depth);
}

void take_serves_only_documents_matching_the_manifest_record() {
    Rig rig;
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    const auto &record = rig.ports.manifest.at("a.yaml");
    CHECK(rig.prefetcher->take("rev", record, 1000));
    auto altered = record;
    altered.sha256 = "different";
    CHECK(!rig.prefetcher->take("rev", altered, 1000));
    altered = record;
    altered.byte_length = 99;
    CHECK(!rig.prefetcher->take("rev", altered, 1000));
    CHECK(!rig.prefetcher->take("rev", record, 50)); // larger than the caller allows
    CHECK(!rig.prefetcher->take("other-revision", record, 1000));
    CHECK(rig.prefetcher->stats().hits == 1 && rig.prefetcher->stats().misses == 4);
}

void a_revision_change_drops_cached_documents_and_the_negative_cache() {
    Rig rig;
    rig.ports.visible = {"ghost.yaml"};
    rig.start();
    rig.quiet_tick();
    auto next = rig.view();
    next.revision = "rev-2";
    rig.prefetcher->tick(next);
    CHECK(rig.prefetcher->stats().cache_entries == 0);
    rig.ports.visible = {"a.yaml"};
    next.now_ms += rig.config.quiet_period_ms;
    rig.prefetcher->tick(next);
    CHECK(rig.ports.reads == std::vector<ContentPath>{"a.yaml"});
}

void a_completion_for_an_old_revision_is_ignored() {
    Rig rig;
    rig.start();
    rig.quiet_tick();
    auto next = rig.view();
    next.revision = "rev-2";
    rig.prefetcher->tick(next);
    rig.finish("a.yaml");
    CHECK(rig.prefetcher->stats().cache_entries == 0);
}

void a_disabled_prefetcher_does_nothing() {
    Rig rig;
    rig.config.cache_bytes = 0;
    rig.start();
    rig.quiet_tick();
    rig.tick(1000);
    CHECK(rig.ports.reads.empty() && rig.ports.visible_calls == 0);
}

void a_settled_screen_is_not_analysed_on_every_tick() {
    Rig rig;
    rig.ports.visible = {"a.yaml"};
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
    const auto calls = rig.ports.visible_calls;
    for (int i = 0; i < 20; ++i)
        rig.tick(10);
    CHECK(rig.ports.visible_calls == calls);
}

void input_makes_a_settled_screen_eligible_again() {
    Rig rig;
    rig.ports.visible = {"a.yaml"};
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
    const auto calls = rig.ports.visible_calls;
    rig.tick(10, true);
    rig.tick(rig.config.quiet_period_ms);
    CHECK(rig.ports.visible_calls > calls);
}

void a_budget_smaller_than_the_targets_does_not_cause_a_read_loop() {
    Rig rig;
    rig.config.cache_bytes = 250; // fits one of the two targets at a time
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    rig.tick(10);
    rig.finish("b.yaml");
    for (int i = 0; i < 20; ++i)
        rig.tick(10);
    CHECK(rig.ports.reads == (std::vector<ContentPath>{"a.yaml", "b.yaml"}));
}

/** A rig whose only target is decoded ahead and then idle; returns once the screen is settled. */
void settle_with_one_decoded_target(Rig &rig) {
    rig.ports.visible = {"a.yaml"};
    rig.start();
    rig.quiet_tick();
    rig.finish("a.yaml");
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
}

void a_scene_epoch_change_prepares_a_decoded_target_again_once_per_epoch() {
    Rig rig;
    settle_with_one_decoded_target(rig);
    CHECK(rig.ports.decodes == std::vector<ContentPath>{"a.yaml"});
    CHECK(rig.prefetcher->stats().scene_refreshes == 0);
    rig.scene_epoch = 1;
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
    CHECK(rig.ports.decodes == (std::vector<ContentPath>{"a.yaml", "a.yaml"}));
    CHECK(rig.prefetcher->stats().scene_refreshes == 1);
    CHECK(rig.prefetcher->stats().decodes == 1);
    rig.scene_epoch = 2;
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
    CHECK(rig.ports.decodes.size() == 3);
    CHECK(rig.prefetcher->stats().scene_refreshes == 2);
}

void a_target_that_left_the_core_cache_is_not_decoded_again_for_its_scene() {
    Rig rig;
    settle_with_one_decoded_target(rig);
    rig.ports.decoded.clear();
    rig.scene_epoch = 1;
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
    CHECK(rig.ports.decodes == std::vector<ContentPath>{"a.yaml"});
}

void a_target_whose_bytes_are_not_cached_yet_is_asked_after_its_read() {
    Rig rig;
    rig.ports.decoded = {"a.yaml"};
    rig.ports.visible = {"a.yaml"};
    rig.start();
    rig.quiet_tick();
    for (int i = 0; i < 4; ++i)
        rig.tick(10); // the read of a.yaml is still outstanding
    CHECK(rig.ports.decodes.empty());
    rig.finish("a.yaml");
    for (int i = 0; i < 4; ++i)
        rig.tick(10);
    CHECK(rig.ports.decodes == std::vector<ContentPath>{"a.yaml"});
}

void returning_to_a_screen_asks_for_the_layout_of_its_decoded_targets_again() {
    Rig rig;
    settle_with_one_decoded_target(rig);
    auto away = rig.view();
    away.screen = "other.yaml";
    rig.now += 10;
    away.now_ms = rig.now;
    rig.prefetcher->tick(away);
    auto back = rig.view();
    back.screen = "home.yaml";
    rig.now += 10;
    back.now_ms = rig.now;
    rig.prefetcher->tick(back);
    for (int i = 0; i < 4; ++i) {
        rig.now += rig.config.quiet_period_ms;
        back.now_ms = rig.now;
        rig.prefetcher->tick(back);
    }
    CHECK(rig.prefetcher->stats().scene_refreshes == 1);
}

} // namespace

int main() {
    nothing_starts_before_the_quiet_period_has_elapsed();
    a_busy_scheduler_or_missing_screen_prevents_any_action();
    at_most_one_read_is_outstanding_and_targets_are_read_in_order();
    input_cancels_the_outstanding_read_and_the_target_is_read_again_when_quiet();
    a_completion_after_cancellation_is_ignored();
    a_busy_storage_queue_postpones_reads_without_giving_up();
    a_worker_that_refuses_a_read_is_asked_again_later();
    a_target_that_is_already_cached_is_not_read_again();
    a_target_missing_from_the_manifest_is_remembered_and_never_asked_again();
    a_failed_read_is_not_retried_for_the_same_revision();
    a_cached_target_is_decoded_ahead_one_screen_per_tick();
    low_memory_preserves_bytes_without_speculative_decode();
    decoding_ahead_can_be_disabled_and_skips_oversized_documents();
    an_invalid_document_is_not_decoded_twice();
    a_screen_that_is_already_decoded_is_only_asked_for_its_layout();
    depth_one_never_asks_for_the_targets_of_decoded_screens();
    depth_two_reads_the_targets_of_a_decoded_target();
    the_depth_setting_is_clamped_to_the_supported_range();
    take_serves_only_documents_matching_the_manifest_record();
    a_revision_change_drops_cached_documents_and_the_negative_cache();
    a_completion_for_an_old_revision_is_ignored();
    a_disabled_prefetcher_does_nothing();
    a_settled_screen_is_not_analysed_on_every_tick();
    input_makes_a_settled_screen_eligible_again();
    a_budget_smaller_than_the_targets_does_not_cause_a_read_loop();
    a_scene_epoch_change_prepares_a_decoded_target_again_once_per_epoch();
    a_target_that_left_the_core_cache_is_not_decoded_again_for_its_scene();
    a_target_whose_bytes_are_not_cached_yet_is_asked_after_its_read();
    returning_to_a_screen_asks_for_the_layout_of_its_decoded_targets_again();
    std::cout << "content prefetcher: " << checks << " checks passed\n";
    return 0;
}
