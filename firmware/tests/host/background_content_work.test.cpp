// The scheduler-side glue of background content work: one read at a time,
// input and user reads cancel it, reports of cancelled reads are dropped, and
// prefetching goes before package validation. Storage is the embedded demo and
// the worker is driven by hand, so every interleaving is deterministic.
#include "sc_platform/background_content_work.hpp"
#include "sc_platform/builtin_demo.hpp"
#include "sc_platform/validation_worker_budget.hpp"
#include <smoothie_control/core.hpp>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <set>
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

constexpr uint64_t prefetch_quiet_ms = 250, validation_quiet_ms = 1000;

/** Stands in for the runtime: scripted navigation targets, a record of decodes. */
struct FakeScreens final : ScreenPreparation {
    std::vector<ContentPath> targets;
    std::set<ContentPath> decoded;
    std::vector<ContentPath> prepared;
    std::vector<ContentPath> reachable_screens() const override { return targets; }
    bool is_screen_cached(const ContentPath &path) const override { return decoded.count(path) != 0; }
    Result<void> prepare_screen(const ContentPath &path, const Bytes &) override {
        decoded.insert(path);
        prepared.push_back(path);
        return Result<void>::success();
    }
};

Bytes demo_manifest_bytes() {
    const auto *manifest = builtin_file("package.yaml");
    CHECK(manifest);
    return Bytes(manifest->data, manifest->data + manifest->bytes);
}

struct Rig {
    PackageManifest manifest;
    FakeScreens screens;
    /** Work the storage worker has been given but not yet run. */
    std::deque<std::pair<std::shared_ptr<Operation>, std::function<void()>>> queued;
    std::vector<std::string> member_reads;
    /** Screens whose layout the platform was asked to prepare ahead of time. */
    std::vector<ContentPath> scenes;
    uint64_t now_ms = 0, scene_epoch = 0;
    bool refuse_work = false, tamper_digests = false;
    std::unique_ptr<BackgroundContentWork> work;

    explicit Rig(ContentPrefetchConfig prefetch = {}, bool use_validation_worker = true, bool worker_eligible = true) {
        auto decoded = decode_manifest(demo_manifest_bytes(), Limits{});
        CHECK(decoded.ok);
        manifest = std::move(decoded.value);
        BackgroundContentEnvironment environment;
        environment.now_ms = [this] { return now_ms; };
        environment.screens = [this]() -> ScreenPreparation * { return &screens; };
        environment.on_screen_prepared = [this](const ContentPath &path) { scenes.push_back(path); };
        environment.manifest = [this](const std::string &revision) -> const PackageManifest * {
            return revision == builtin_revision() ? &manifest : nullptr;
        };
        environment.submit_storage = [this](std::shared_ptr<Operation> operation, std::function<void()> call) {
            if (refuse_work)
                return false;
            queued.emplace_back(std::move(operation), std::move(call));
            return true;
        };
        if (use_validation_worker)
            environment.submit_validation = environment.submit_storage;
        environment.validation_worker_eligible = [worker_eligible](const std::string &) { return worker_eligible; };
        environment.read_member = [this](const std::string &, const ContentPath &path, size_t, bool include_document,
                                         FileInfo &info, const Operation *) {
            member_reads.push_back(path);
            const auto *member = builtin_file(path.c_str());
            if (!member)
                return Status::failure("not_found", "No such member");
            info.path = path;
            info.bytes = member->bytes;
            info.sha256 = tamper_digests ? std::string(64, '0') : member->sha256;
            if (include_document)
                info.document.assign(member->data, member->data + member->bytes);
            return Status{};
        };
        auto coordinator = create_package_coordinator([] {
            PackageConfig config;
            config.registry = &generated_component_registry();
            config.limits.max_pending_effects = 64;
            config.limits.max_package_files = 512;
            return config;
        }());
        CHECK(coordinator.ok);
        DeferredValidationConfig validation;
        validation.quiet_period_ms = validation_quiet_ms;
        prefetch.quiet_period_ms = prefetch_quiet_ms;
        work = std::make_unique<BackgroundContentWork>(std::move(environment), prefetch, validation,
                                                       std::move(coordinator.value));
    }

    BackgroundView view(uint64_t at_ms, bool input = false) const {
        BackgroundView view;
        view.now_ms = at_ms;
        view.input_active = input;
        view.scheduler_idle = true;
        view.storage_idle = queued.empty();
        view.revision = builtin_revision();
        view.screen = "home#1";
        view.scene_epoch = scene_epoch;
        return view;
    }

    void tick(uint64_t at_ms, bool input = false) {
        now_ms = at_ms;
        work->tick(view(at_ms, input));
    }

    void run_queued() {
        while (!queued.empty()) {
            auto job = std::move(queued.front());
            queued.pop_front();
            job.second();
        }
    }

    /** Two YAML members of the demo to stand in for navigation targets. */
    std::vector<ContentPath> some_screens(size_t count) const {
        std::vector<ContentPath> paths;
        for (const auto &file : manifest.files)
            if (file.path != "package.yaml" && file.path.size() > 5 && file.path.substr(file.path.size() - 5) == ".yaml" &&
                paths.size() < count)
                paths.push_back(file.path);
        CHECK(paths.size() == count);
        return paths;
    }

    FileRecord record_of(const ContentPath &path) const {
        for (const auto &file : manifest.files)
            if (file.path == path)
                return file;
        CHECK(false);
        return {};
    }
};

/** Ticks forward (without input) until nothing is in flight or queued and a tick changes nothing. */
void settle(Rig &rig, uint64_t &at_ms, int rounds = 2000) {
    for (int round = 0; round < rounds; ++round) {
        at_ms += 1100;
        rig.tick(at_ms);
        rig.run_queued();
    }
}

void prefetched_documents_are_cached_then_decoded_one_per_tick() {
    Rig rig;
    const auto screens = rig.some_screens(2);
    rig.screens.targets = screens;
    rig.tick(0);
    CHECK(rig.queued.empty());
    rig.tick(300);
    CHECK(rig.queued.size() == 1 && rig.work->read_in_flight());
    rig.tick(301);
    CHECK(rig.queued.size() == 1);
    rig.run_queued();
    rig.tick(302);
    CHECK(rig.queued.size() == 1);
    rig.run_queued();
    rig.tick(303);
    CHECK(rig.screens.prepared.empty() || rig.screens.prepared.size() == 1);
    rig.tick(304);
    rig.tick(305);
    CHECK(rig.screens.decoded == std::set<ContentPath>(screens.begin(), screens.end()));
    const auto cached = rig.work->take_prefetched(builtin_revision(), rig.record_of(screens[0]), 1 << 20);
    CHECK(cached);
    const auto *original = builtin_file(screens[0].c_str());
    CHECK(cached->size() == original->bytes && std::equal(cached->begin(), cached->end(), original->data));
    CHECK(rig.work->prefetch_stats().reads_cached == 2);
}

void input_cancels_the_read_and_a_cancelled_worker_posts_nothing() {
    Rig rig;
    rig.screens.targets = rig.some_screens(1);
    rig.tick(0);
    rig.tick(300);
    CHECK(rig.work->read_in_flight());
    auto operation = rig.queued.front().first;
    rig.tick(310, true);
    CHECK(!rig.work->read_in_flight() && operation->cancelled());
    rig.run_queued();
    CHECK(rig.member_reads.empty());
    rig.tick(400);
    CHECK(rig.queued.empty());
    rig.tick(600);
    CHECK(rig.queued.size() == 1);
}

void a_user_read_cancels_the_background_read() {
    Rig rig;
    rig.screens.targets = rig.some_screens(1);
    rig.tick(0);
    rig.tick(300);
    CHECK(rig.work->read_in_flight());
    rig.work->make_room_for_user_read();
    CHECK(!rig.work->read_in_flight());
    CHECK(rig.queued.front().first->cancelled());
}

void a_refused_submission_leaves_nothing_in_flight() {
    Rig rig;
    rig.screens.targets = rig.some_screens(1);
    rig.refuse_work = true;
    rig.tick(0);
    rig.tick(300);
    CHECK(!rig.work->read_in_flight() && rig.queued.empty());
    rig.refuse_work = false;
    rig.tick(301);
    CHECK(rig.work->read_in_flight());
}

void a_revision_without_a_manifest_reads_nothing() {
    Rig rig;
    rig.screens.targets = rig.some_screens(1);
    auto view = rig.view(0);
    view.revision = "unknown";
    rig.work->tick(view);
    view.now_ms = 1000;
    rig.work->tick(view);
    CHECK(rig.queued.empty());
}

void a_deferred_validation_reads_every_member_and_ends_valid() {
    Rig rig;
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    CHECK(rig.work->validation_state(builtin_revision()) == RevisionValidation::validating);
    rig.tick(500);
    CHECK(rig.queued.empty());
    uint64_t at_ms = 500;
    settle(rig, at_ms);
    CHECK(rig.work->validation_state(builtin_revision()) == RevisionValidation::valid);
    size_t members = 0;
    builtin_files(members);
    CHECK(rig.member_reads.size() == members - 1);
    const auto conclusion = rig.work->take_validation_conclusion();
    CHECK(conclusion && !conclusion->error);
}

void validation_still_completes_without_a_dedicated_worker() {
    Rig rig({}, false);
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    uint64_t at_ms = 0;
    settle(rig, at_ms);
    CHECK(rig.work->validation_state(builtin_revision()) == RevisionValidation::valid);
}

void an_unqualified_revision_stays_off_the_validation_worker() {
    Rig rig({}, true, false);
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    rig.tick(0);
    rig.tick(1000);
    rig.run_queued();
    rig.tick(1001);
    CHECK(rig.queued.empty());
    uint64_t at_ms = 1001;
    settle(rig, at_ms);
    CHECK(rig.work->validation_state(builtin_revision()) == RevisionValidation::valid);
}

void a_tampered_member_fails_the_revision() {
    Rig rig;
    rig.tamper_digests = true;
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    uint64_t at_ms = 0;
    settle(rig, at_ms, 50);
    const auto error = rig.work->validation_failure(builtin_revision());
    CHECK(error && error->code == "integrity_mismatch");
}

void a_cancelled_validation_read_is_repeated() {
    Rig rig;
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    rig.tick(0);
    rig.tick(1000);
    CHECK(rig.queued.size() == 1);
    rig.work->make_room_for_user_read();
    rig.run_queued();
    CHECK(rig.member_reads.empty());
    rig.tick(2100);
    rig.run_queued();
    rig.tick(2200);
    CHECK(rig.member_reads.size() == 1);
    CHECK(rig.work->validation_state(builtin_revision()) == RevisionValidation::validating);
}

void input_is_not_held_up_by_package_member_validation() {
    Rig rig;
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    rig.tick(0);
    rig.tick(1000);
    rig.run_queued(); // Finish the read, leaving its validation to be scheduled.
    rig.tick(1001);
    CHECK(rig.queued.size() == 1); // The expensive parse must run off the input scheduler.
    rig.tick(1002, true);
    CHECK(rig.work->validation_state(builtin_revision()) == RevisionValidation::validating);
    rig.run_queued();
    uint64_t at_ms = 1002;
    settle(rig, at_ms);
    CHECK(rig.work->validation_state(builtin_revision()) == RevisionValidation::valid);
}

void an_abandoned_validation_does_not_publish_a_late_failure() {
    Rig rig;
    rig.tamper_digests = true;
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    rig.tick(0);
    rig.tick(1000);
    rig.run_queued();
    rig.tick(1001);
    CHECK(rig.queued.size() == 1);
    rig.work->abandon_validation(builtin_revision());
    rig.run_queued();
    rig.tick(1002);
    CHECK(rig.work->validation_state(builtin_revision()) == RevisionValidation::unknown);
    CHECK(!rig.work->validation_failure(builtin_revision()));
    CHECK(!rig.work->take_validation_conclusion());
}

void prefetching_goes_before_validation() {
    Rig rig;
    rig.screens.targets = rig.some_screens(1);
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    rig.tick(0);
    rig.tick(1000);
    CHECK(rig.queued.size() == 1);
    CHECK(rig.work->prefetch_stats().reads_started == 1);
    rig.run_queued();
    CHECK(rig.member_reads.size() == 1 && rig.member_reads[0] == rig.screens.targets[0]);
}

void only_one_background_read_runs_at_a_time() {
    Rig rig;
    rig.screens.targets = rig.some_screens(2);
    CHECK(rig.work->defer_validation({1, 1}, builtin_revision(), demo_manifest_bytes()).ok);
    rig.tick(0);
    for (uint64_t at_ms = 1000; at_ms < 1100; ++at_ms) {
        rig.tick(at_ms);
        CHECK(rig.queued.size() <= 1);
    }
}

void a_scene_epoch_change_prepares_the_decoded_neighbours_layout_again() {
    Rig rig;
    rig.screens.targets = rig.some_screens(2);
    uint64_t at_ms = 0;
    settle(rig, at_ms, 40);
    CHECK(rig.scenes.size() == 2);
    settle(rig, at_ms, 40);
    CHECK(rig.scenes.size() == 2); // nothing changed, nothing is prepared again
    rig.scene_epoch = 1;
    settle(rig, at_ms, 40);
    CHECK(rig.scenes.size() == 4);
    CHECK(rig.work->prefetch_stats().scene_refreshes == 2);
}

} // namespace

static void validation_worker_stack_headroom_is_guarded() {
    static_assert(kValidationWorkerStackBytes % 4 == 0, "FreeRTOS stack depth is in words");
    // Regression: 60 KiB left only 3,356 bytes free on the built-in demo.
    static_assert(kValidationWorkerStackBytes - 61440 + 3356 >= kValidationWorkerMinHeadroomBytes,
                  "the measured worst case must keep the required headroom");
    // Regression: a 69,632-byte stack could not be allocated at boot (largest internal block was 63,488 bytes).
    static_assert(kValidationWorkerStackBytes <= 61440, "the worker stack must fit the largest free internal block");
    ValidationWorkerGuard guard;
    if (!guard.allowed() || guard.lowest_free_bytes() != size_t(-1)) std::abort();
    if (!guard.observe(11000) || guard.lowest_free_bytes() != 11000) std::abort();
    if (!guard.observe(20000) || guard.lowest_free_bytes() != 11000) std::abort();
    if (guard.observe(kValidationWorkerMinHeadroomBytes - 1) || guard.allowed()) std::abort();
    if (guard.observe(30000)) std::abort(); // withdrawal is permanent
}

int main() {
    validation_worker_stack_headroom_is_guarded();
    prefetched_documents_are_cached_then_decoded_one_per_tick();
    input_cancels_the_read_and_a_cancelled_worker_posts_nothing();
    a_user_read_cancels_the_background_read();
    a_refused_submission_leaves_nothing_in_flight();
    a_revision_without_a_manifest_reads_nothing();
    a_deferred_validation_reads_every_member_and_ends_valid();
    validation_still_completes_without_a_dedicated_worker();
    an_unqualified_revision_stays_off_the_validation_worker();
    a_tampered_member_fails_the_revision();
    a_cancelled_validation_read_is_repeated();
    input_is_not_held_up_by_package_member_validation();
    an_abandoned_validation_does_not_publish_a_late_failure();
    prefetching_goes_before_validation();
    only_one_background_read_runs_at_a_time();
    a_scene_epoch_change_prepares_the_decoded_neighbours_layout_again();
    std::cout << "background content work: " << checks << " checks passed\n";
    return 0;
}
