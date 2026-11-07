// Background validation of a recovered package: timing policy and verdicts,
// driven with the embedded demo as the stored package.
#include "sc_platform/builtin_demo.hpp"
#include "sc_platform/deferred_package_validation.hpp"
#include <cstdlib>
#include <functional>
#include <iostream>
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

constexpr uint64_t quiet_ms = 1000;
const RequestKey first_key{1, 1}, second_key{1, 2};

PackageConfig package_config() {
    PackageConfig config;
    config.registry = &generated_component_registry();
    config.limits.max_pending_effects = 64;
    config.limits.max_package_files = 512;
    return config;
}

std::unique_ptr<PackageCoordinator> coordinator() {
    auto created = create_package_coordinator(package_config());
    CHECK(created.ok);
    return std::move(created.value);
}

Bytes demo_manifest() {
    const auto *manifest = builtin_file("package.yaml");
    CHECK(manifest);
    return Bytes(manifest->data, manifest->data + manifest->bytes);
}

ValidationView idle_at(uint64_t now_ms) {
    ValidationView view;
    view.now_ms = now_ms;
    view.scheduler_idle = true;
    view.storage_idle = true;
    return view;
}

/** A member as the storage worker would read it. */
struct StoredMember {
    ContentPath path;
    uint64_t byte_length = 0;
    std::string sha256;
    std::optional<Bytes> document;
};

StoredMember stored_member(const InspectFile &request) {
    const auto *member = builtin_file(request.path.c_str());
    CHECK(member);
    StoredMember stored{request.path, member->bytes, member->sha256, std::nullopt};
    if (request.include_document_bytes)
        stored.document = Bytes(member->data, member->data + member->bytes);
    return stored;
}

void deliver(DeferredPackageValidator &validator, uint64_t now_ms, StoredMember member) {
    validator.inspection_finished(now_ms, member.path, member.byte_length, std::move(member.sha256),
                                  std::move(member.document));
}

/** Runs idle ticks until the job ends. `alter` may change a member's reply. Returns the members read. */
size_t run_to_end(DeferredPackageValidator &validator, uint64_t &now_ms,
                  const std::function<void(StoredMember &)> &alter = {}) {
    size_t reads = 0;
    while (validator.state(validator.active_revision()) == RevisionValidation::validating) {
        now_ms += quiet_ms;
        auto request = validator.poll(idle_at(now_ms));
        CHECK(request);
        auto reply = stored_member(*request);
        if (alter)
            alter(reply);
        deliver(validator, now_ms, std::move(reply));
        ++reads;
        CHECK(reads < 1000);
    }
    return reads;
}

size_t member_count() {
    size_t count = 0;
    builtin_files(count);
    return count;
}

void a_valid_package_is_read_member_by_member_and_marked_valid() {
    DeferredPackageValidator validator(coordinator());
    uint64_t now_ms = 0;
    CHECK(validator.begin(first_key, builtin_revision(), demo_manifest(), now_ms).ok);
    CHECK(validator.state(builtin_revision()) == RevisionValidation::validating);
    CHECK(validator.active_revision() == builtin_revision());
    CHECK(run_to_end(validator, now_ms) == member_count() - 1);
    CHECK(validator.state(builtin_revision()) == RevisionValidation::valid);
    CHECK(!validator.failure(builtin_revision()));
    const auto conclusion = validator.take_conclusion();
    CHECK(conclusion && conclusion->revision == builtin_revision() && !conclusion->error);
    CHECK(!validator.take_conclusion());
    CHECK(validator.active_revision().empty());
}

void nothing_is_read_before_the_device_has_been_quiet() {
    DeferredPackageValidator validator(coordinator());
    CHECK(validator.begin(first_key, builtin_revision(), demo_manifest(), 5000).ok);
    CHECK(!validator.poll(idle_at(5000)));
    CHECK(!validator.poll(idle_at(5000 + quiet_ms - 1)));
    CHECK(validator.poll(idle_at(5000 + quiet_ms)));
}

void activity_restarts_the_quiet_period() {
    DeferredPackageValidator validator(coordinator());
    CHECK(validator.begin(first_key, builtin_revision(), demo_manifest(), 0).ok);
    auto busy = idle_at(900);
    busy.activity = true;
    CHECK(!validator.poll(busy));
    CHECK(!validator.poll(idle_at(900 + quiet_ms - 1)));
    CHECK(validator.poll(idle_at(900 + quiet_ms)));
}

void a_busy_scheduler_or_storage_blocks_the_next_read() {
    DeferredPackageValidator validator(coordinator());
    CHECK(validator.begin(first_key, builtin_revision(), demo_manifest(), 0).ok);
    auto scheduler_busy = idle_at(quiet_ms);
    scheduler_busy.scheduler_idle = false;
    CHECK(!validator.poll(scheduler_busy));
    auto storage_busy = idle_at(quiet_ms);
    storage_busy.storage_idle = false;
    CHECK(!validator.poll(storage_busy));
    CHECK(validator.poll(idle_at(quiet_ms)));
}

void only_one_read_is_in_flight() {
    DeferredPackageValidator validator(coordinator());
    CHECK(validator.begin(first_key, builtin_revision(), demo_manifest(), 0).ok);
    CHECK(validator.poll(idle_at(quiet_ms)));
    CHECK(validator.read_in_flight());
    CHECK(!validator.poll(idle_at(10 * quiet_ms)));
}

void a_cancelled_read_is_requested_again_and_is_not_a_failure() {
    DeferredPackageValidator validator(coordinator());
    CHECK(validator.begin(first_key, builtin_revision(), demo_manifest(), 0).ok);
    const auto first = validator.poll(idle_at(quiet_ms));
    CHECK(first);
    validator.inspection_cancelled();
    CHECK(!validator.read_in_flight());
    CHECK(validator.state(builtin_revision()) == RevisionValidation::validating);
    const auto again = validator.poll(idle_at(2 * quiet_ms));
    CHECK(again && again->path == first->path);
}

void a_member_with_a_wrong_digest_fails_the_revision_for_good() {
    DeferredPackageValidator validator(coordinator());
    uint64_t now_ms = 0;
    CHECK(validator.begin(first_key, builtin_revision(), demo_manifest(), now_ms).ok);
    run_to_end(validator, now_ms, [](StoredMember &reply) { reply.sha256 = std::string(64, '0'); });
    CHECK(validator.state(builtin_revision()) == RevisionValidation::failed);
    const auto error = validator.failure(builtin_revision());
    CHECK(error && error->code == "integrity_mismatch");
    const auto conclusion = validator.take_conclusion();
    CHECK(conclusion && conclusion->error && conclusion->error->code == "integrity_mismatch");
    CHECK(!validator.poll(idle_at(now_ms + 10 * quiet_ms)));
}

void a_read_error_fails_the_revision_with_its_code() {
    DeferredPackageValidator validator(coordinator());
    CHECK(validator.begin(first_key, builtin_revision(), demo_manifest(), 0).ok);
    CHECK(validator.poll(idle_at(quiet_ms)));
    validator.inspection_failed(quiet_ms, sc_error("storage_unavailable", "Card removed"));
    const auto error = validator.failure(builtin_revision());
    CHECK(error && error->code == "storage_unavailable");
}

void an_unreadable_manifest_cannot_be_deferred() {
    DeferredPackageValidator validator(coordinator());
    const auto begun = validator.begin(first_key, "broken", Bytes{'x'}, 0);
    CHECK(!begun.ok);
    CHECK(validator.state("broken") == RevisionValidation::unknown);
    CHECK(validator.active_revision().empty());
}

void a_new_revision_replaces_an_unfinished_one() {
    DeferredPackageValidator validator(coordinator());
    CHECK(validator.begin(first_key, "first", demo_manifest(), 0).ok);
    CHECK(validator.poll(idle_at(quiet_ms)));
    CHECK(validator.begin(second_key, "second", demo_manifest(), 2 * quiet_ms).ok);
    CHECK(validator.state("first") == RevisionValidation::unknown);
    CHECK(validator.state("second") == RevisionValidation::validating);
    CHECK(!validator.read_in_flight());
    uint64_t now_ms = 2 * quiet_ms;
    run_to_end(validator, now_ms);
    CHECK(validator.state("second") == RevisionValidation::valid);
}

void abandoning_the_active_revision_records_no_verdict() {
    DeferredPackageValidator validator(coordinator());
    CHECK(validator.begin(first_key, "first", demo_manifest(), 0).ok);
    validator.abandon("other");
    CHECK(validator.state("first") == RevisionValidation::validating);
    validator.abandon("first");
    CHECK(validator.state("first") == RevisionValidation::unknown);
    CHECK(!validator.take_conclusion());
}

void a_failure_outlives_later_valid_jobs() {
    DeferredPackageValidator validator(coordinator());
    uint64_t now_ms = 0;
    CHECK(validator.begin(first_key, "bad", demo_manifest(), now_ms).ok);
    run_to_end(validator, now_ms, [](StoredMember &reply) { reply.byte_length += 1; });
    CHECK(validator.state("bad") == RevisionValidation::failed);
    for (int round = 0; round < 12; ++round) {
        const std::string revision = "good" + std::to_string(round);
        CHECK(validator.begin(second_key, revision, demo_manifest(), now_ms).ok);
        run_to_end(validator, now_ms);
        CHECK(validator.state(revision) == RevisionValidation::valid);
    }
    CHECK(validator.state("bad") == RevisionValidation::failed);
}

} // namespace

int main() {
    a_valid_package_is_read_member_by_member_and_marked_valid();
    nothing_is_read_before_the_device_has_been_quiet();
    activity_restarts_the_quiet_period();
    a_busy_scheduler_or_storage_blocks_the_next_read();
    only_one_read_is_in_flight();
    a_cancelled_read_is_requested_again_and_is_not_a_failure();
    a_member_with_a_wrong_digest_fails_the_revision_for_good();
    a_read_error_fails_the_revision_with_its_code();
    an_unreadable_manifest_cannot_be_deferred();
    a_new_revision_replaces_an_unfinished_one();
    abandoning_the_active_revision_records_no_verdict();
    a_failure_outlives_later_valid_jobs();
    std::cout << "deferred package validation: " << checks << " checks passed\n";
    return 0;
}
