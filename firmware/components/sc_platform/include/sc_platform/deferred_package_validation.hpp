#pragma once
// Background validation of a package revision that boot recovery already
// activated.
//
// Why it exists: validating every member of the stored package (read, digest,
// decode, cross-reference) before the first screen delayed the boot by seconds.
// Recovery now activates the revision as soon as its manifest is consistent and
// hands the same member-by-member validation to this class, which advances one
// member whenever the device has been idle for a while.
//
// The validation itself is unchanged: this class drives the unmodified
// `PackageCoordinator` in its recovery mode (a second instance, so imports keep
// using the main one). Only the timing and the point where a failure takes
// effect move:
//   * Before: any failing member rejected the whole revision at boot, and
//     recovery fell back to the next stored revision.
//   * Now: the revision is shown immediately. Every content read is still
//     checked against the manifest digest, so no altered byte is ever decoded.
//     When validation fails, the revision is remembered as failed and the caller
//     refuses further content reads from it with the coordinator's error code.
//
// The class is a pure state machine. Storage, threads and time come from the
// caller, so the policy is tested on the host with the embedded demo.
//
// Invariants:
//   * At most one member read is in flight; `poll` hands out the next one only
//     when the scheduler and storage are idle and the quiet period has passed.
//   * A cancelled read (input arrived) is requeued, never treated as a failure.
//   * A failed verdict is permanent for the process lifetime and is never
//     evicted; only valid verdicts are forgotten when the table is full.
//   * Starting a new revision abandons an unfinished one (recovery moved on).
#include <smoothie_control/core.hpp>
#include <algorithm>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <variant>

namespace smoothie_control::platform {

struct DeferredValidationConfig {
    /** Idle time (no input, no screen change) required before the next member is read. */
    uint64_t quiet_period_ms = 1000;
    /** Valid verdicts kept for lookup; failed verdicts are always kept. */
    size_t max_valid_verdicts = 8;
};

/** What the scheduler knows at the start of an idle tick. */
struct ValidationView {
    uint64_t now_ms = 0;
    /** A control was admitted or the visible screen changed this turn. */
    bool activity = false;
    bool scheduler_idle = false;
    bool storage_idle = false;
};

enum class RevisionValidation { unknown, validating, valid, failed };

/** The end of one validation job, reported once through `take_conclusion`. */
struct ValidationConclusion {
    std::string revision;
    /** Empty when the revision validated. */
    std::optional<ScError> error;
};

class DeferredPackageValidator {
  public:
    explicit DeferredPackageValidator(std::unique_ptr<PackageCoordinator> coordinator,
                                      DeferredValidationConfig config = {})
        : coordinator_(std::move(coordinator)), config_(config) {}

    /**
     * Starts validating `revision`. A failure here (unsupported capability,
     * undecodable manifest) means validation cannot be deferred: the caller
     * rejects the revision immediately, exactly as before.
     */
    Result<void> begin(RequestKey key, const std::string &revision, Bytes manifest_bytes, uint64_t now_ms) {
        abandon_current();
        auto started = coordinator_->dispatch(PackageEvent{advance(now_ms), PackageRecover{key, revision, std::move(manifest_bytes), true}});
        if (!started.ok)
            return Result<void>::failure(started.error);
        job_ = Job{key, revision};
        quiet_since_ = now_ms;
        apply(std::move(started.value));
        return Result<void>::success();
    }

    /** Stops validating `revision` (its activation failed and recovery moved on); no verdict is recorded. */
    void abandon(const std::string &revision) {
        if (job_ && job_->revision == revision)
            abandon_current();
    }

    /** The next member to read, when the device is idle enough; at most one is in flight. */
    std::optional<InspectFile> poll(const ValidationView &view) {
        if (view.activity)
            quiet_since_ = view.now_ms;
        const bool quiet = view.now_ms - quiet_since_ >= config_.quiet_period_ms;
        if (!job_ || in_flight_ || queued_.empty() || !quiet || !view.scheduler_idle || !view.storage_idle)
            return std::nullopt;
        in_flight_ = queued_.front();
        queued_.pop_front();
        return in_flight_;
    }

    /** Revision whose members `poll` hands out; empty when nothing is being validated. */
    std::string active_revision() const { return job_ ? job_->revision : std::string(); }
    bool read_in_flight() const { return in_flight_.has_value(); }

    /** The in-flight read returned the member's length, digest and (for YAML) bytes. */
    void inspection_finished(uint64_t now_ms, const ContentPath &path, uint64_t byte_length, std::string sha256,
                             std::optional<Bytes> document) {
        if (!matches_in_flight(path))
            return;
        in_flight_.reset();
        dispatch(now_ms, FileInspected{job_->key, path, byte_length, std::move(sha256), std::move(document)});
    }

    /** The in-flight read failed for a reason that proves the member is bad. */
    void inspection_failed(uint64_t now_ms, ScError error) {
        if (!in_flight_)
            return;
        auto failed = InspectionFailed{job_->key, in_flight_->path, std::move(error)};
        in_flight_.reset();
        dispatch(now_ms, std::move(failed));
    }

    /** The in-flight read was cancelled for input; it is read again later. */
    void inspection_cancelled() {
        if (!in_flight_)
            return;
        queued_.push_front(*in_flight_);
        in_flight_.reset();
    }

    RevisionValidation state(const std::string &revision) const {
        if (job_ && job_->revision == revision)
            return RevisionValidation::validating;
        auto found = verdicts_.find(revision);
        if (found == verdicts_.end())
            return RevisionValidation::unknown;
        return found->second ? RevisionValidation::failed : RevisionValidation::valid;
    }

    /** The error that rejected `revision`; empty unless its validation failed. */
    std::optional<ScError> failure(const std::string &revision) const {
        auto found = verdicts_.find(revision);
        return found == verdicts_.end() ? std::nullopt : found->second;
    }

    /** Immutable scheduler-side view while the coordinator is owned by a worker. */
    std::map<std::string, std::optional<ScError>> verdict_snapshot() const { return verdicts_; }

    /** Discard a worker result for an abandoned job, retaining any prior verdict. */
    void abandon_after_worker(const std::string &revision,
                              const std::map<std::string, std::optional<ScError>> &before) {
        abandon(revision);
        if (conclusion_ && conclusion_->revision == revision) {
            conclusion_.reset();
            const auto prior = before.find(revision);
            if (prior == before.end())
                verdicts_.erase(revision);
            else
                verdicts_[revision] = prior->second;
        }
    }

    /** The newest job end, once; the caller logs it and records the demo validation receipt. */
    std::optional<ValidationConclusion> take_conclusion() {
        auto conclusion = std::move(conclusion_);
        conclusion_.reset();
        return conclusion;
    }

  private:
    struct Job {
        RequestKey key;
        std::string revision;
    };

    /** The coordinator rejects events whose time goes backwards. */
    uint64_t advance(uint64_t now_ms) {
        last_time_ms_ = std::max(last_time_ms_, now_ms);
        return last_time_ms_;
    }

    bool matches_in_flight(const ContentPath &path) const { return in_flight_ && in_flight_->path == path; }

    void dispatch(uint64_t now_ms, std::variant<FileInspected, InspectionFailed> data) {
        if (!job_)
            return;
        auto result = std::visit(
            [&](auto &&payload) { return coordinator_->dispatch(PackageEvent{advance(now_ms), std::move(payload)}); },
            std::move(data));
        if (!result.ok) {
            conclude(result.error);
            return;
        }
        apply(std::move(result.value));
    }

    void apply(std::vector<PackageEffect> effects) {
        for (auto &effect : effects) {
            if (auto *inspect = std::get_if<InspectFile>(&effect))
                queued_.push_back(*inspect);
            else if (auto *completed = std::get_if<ActivationCompleted>(&effect))
                conclude(completed->result.ok ? std::nullopt : std::optional<ScError>{completed->result.error});
            // A recovery never publishes, and stale-completion diagnostics carry no verdict.
        }
    }

    void conclude(std::optional<ScError> error) {
        if (!job_)
            return;
        remember(job_->revision, error);
        conclusion_ = ValidationConclusion{job_->revision, std::move(error)};
        job_.reset();
        queued_.clear();
        in_flight_.reset();
    }

    void remember(const std::string &revision, const std::optional<ScError> &error) {
        verdicts_[revision] = error;
        if (error)
            return;
        // Drop surplus valid verdicts only; a failure must stay refused.
        size_t valid = std::count_if(verdicts_.begin(), verdicts_.end(), [](const auto &v) { return !v.second; });
        for (auto verdict = verdicts_.begin(); valid > config_.max_valid_verdicts && verdict != verdicts_.end();)
            if (!verdict->second && verdict->first != revision) {
                verdict = verdicts_.erase(verdict);
                --valid;
            } else {
                ++verdict;
            }
    }

    void abandon_current() {
        if (!job_)
            return;
        // The abort makes the coordinator drop its candidate; its reply carries no verdict.
        coordinator_->dispatch(PackageEvent{advance(last_time_ms_), PackageAbort{job_->key}});
        job_.reset();
        queued_.clear();
        in_flight_.reset();
    }

    std::unique_ptr<PackageCoordinator> coordinator_;
    DeferredValidationConfig config_;
    std::optional<Job> job_;
    std::deque<InspectFile> queued_;
    std::optional<InspectFile> in_flight_;
    /** Revision to failure (empty for valid). */
    std::map<std::string, std::optional<ScError>> verdicts_;
    std::optional<ValidationConclusion> conclusion_;
    uint64_t quiet_since_ = 0, last_time_ms_ = 0;
};

} // namespace smoothie_control::platform
