#pragma once
// Everything the device does with stored content while nobody is using it:
// reading and decoding the screens the visible screen can open next, and
// validating a package that boot recovery activated without waiting for it.
//
// This class is the single owner of background storage reads. The two policies
// it drives (`ContentPrefetcher`, `DeferredPackageValidator`) are pure state
// machines; this class connects them to the platform and enforces the rules they
// share:
//   * One background read at a time, started only when the scheduler and the
//     storage queue are idle. A user read cancels it first, so a background read
//     never delays a screen the user asked for.
//   * Input cancels the running background read. The prefetcher forgets it (it
//     is read again once the device is quiet); the validator requeues the member.
//   * On platforms with a sufficiently large validation-worker stack, validator
//     ownership transfers to the worker for one member; the scheduler uses a
//     snapshot until the worker reports completion. Other platforms retain the
//     scheduler-side validation path.
//   * Reports carry the sequence number of the read that produced them. A report
//     from a cancelled read is dropped, so a slow worker can never complete the
//     wrong read.
//   * A speculative screen decode still runs on the scheduler. Package-member
//     validation can run on a lower-priority worker so input can be sampled.
//
// Thread contract: every method except the worker lambdas runs on the scheduler.
#include "base.hpp"
#include "content_prefetcher.hpp"
#include "deferred_package_validation.hpp"
#include "storage.hpp"
#include <functional>
#include <atomic>
#include <mutex>
#include <vector>

namespace smoothie_control::platform {

/** The platform services the background work needs, as callbacks so tests can substitute them. */
struct BackgroundContentEnvironment {
    std::function<uint64_t()> now_ms;
    /** The runtime's screen-preparation view; null before the runtime exists. */
    std::function<ScreenPreparation *()> screens;
    /** Inventory of a retained package revision; null when not retained. */
    std::function<const PackageManifest *(const std::string &revision)> manifest;
    /** Queues work on the storage worker. False when the queue refuses it. */
    std::function<bool(std::shared_ptr<Operation>, std::function<void()>)> submit_storage;
    /** Optional worker with a stack large enough for recursive package validation. */
    std::function<bool(std::shared_ptr<Operation>, std::function<void()>)> submit_validation;
    /** Optional admission fence for revisions whose stack use has been qualified. */
    std::function<bool(const std::string &revision)> validation_worker_eligible;
    /** One bounded member read of a stored revision; runs on the storage worker. */
    std::function<Status(const std::string &revision, const ContentPath &path, size_t max_bytes,
                         bool include_document, FileInfo &info, const Operation *operation)>
        read_member;
    /**
     * Optional. Called on the scheduler after a neighbouring screen was decoded ahead of time, so a later
     * stage (for example building that screen's layout scene) can prepare it in the same idle turn.
     */
    std::function<void(const ContentPath &screen)> on_screen_prepared;
    /** Optional admission of speculative decode against platform memory headroom. */
    std::function<bool(size_t)> can_decode_document;
};

/** What the scheduler knows at the start of an idle tick. */
struct BackgroundView {
    uint64_t now_ms = 0;
    /** A control was admitted this turn. */
    bool input_active = false;
    /** No queued events or effects are waiting for the scheduler. */
    bool scheduler_idle = false;
    /** The storage queue is empty and its worker can accept a read. */
    bool storage_idle = false;
    /** Active package revision; empty while nothing is shown. */
    std::string revision;
    /** Identity of the visible screen instance; changes whenever a different screen is shown. */
    std::string screen;
    /** Changes whenever scenes laid out ahead of time are invalidated (the host measurement generation). */
    uint64_t scene_epoch = 0;
};

class BackgroundContentWork final : private PrefetchPorts {
  public:
    /** Operation ids of background reads live in their own session so they never collide with request ids. */
    static constexpr uint32_t background_session = 0x7ffffffd;
    static constexpr uint64_t read_deadline_ms = 30000;

    BackgroundContentWork(BackgroundContentEnvironment environment, ContentPrefetchConfig prefetch,
                          DeferredValidationConfig validation, std::unique_ptr<PackageCoordinator> coordinator)
        : environment_(std::move(environment)), prefetcher_(prefetch, *this),
          validator_(std::move(coordinator), validation) {}

    // ---- Content reads requested by the user's navigation ----

    /** Bytes of `record` read ahead of time, verified against the manifest again; null on a miss. */
    std::shared_ptr<const Bytes> take_prefetched(const std::string &revision, const FileRecord &record,
                                                 size_t max_bytes) {
        return prefetcher_.take(revision, record, max_bytes);
    }

    /** Call before submitting a real storage read, so it never queues behind background work. */
    void make_room_for_user_read() { cancel_read(); }

    // ---- Deferred validation of a recovered revision ----

    /** See `DeferredPackageValidator::begin`; a failure means the caller must validate at once. */
    Result<void> defer_validation(RequestKey key, const std::string &revision, Bytes manifest_bytes) {
        make_room_for_user_read();
        if (validation_processing_)
            return Result<void>::failure(sc_error("busy", "Background validation is completing"));
        return validator_.begin(key, revision, std::move(manifest_bytes), environment_.now_ms());
    }
    void abandon_validation(const std::string &revision) {
        make_room_for_user_read();
        if (validation_processing_) {
            if (revision == validation_revision_)
                abandoned_revision_ = revision;
            return;
        }
        validator_.abandon(revision);
    }
    /** The error that rejected `revision` in the background; empty while it is valid or unfinished. */
    std::optional<ScError> validation_failure(const std::string &revision) const {
        if (validation_processing_) {
            auto found = verdict_snapshot_.find(revision);
            return found == verdict_snapshot_.end() ? std::nullopt : found->second;
        }
        return validator_.failure(revision);
    }
    RevisionValidation validation_state(const std::string &revision) const {
        if (validation_processing_) {
            if (revision == validation_revision_ && revision != abandoned_revision_)
                return RevisionValidation::validating;
            auto found = verdict_snapshot_.find(revision);
            return found == verdict_snapshot_.end() ? RevisionValidation::unknown
                 : found->second ? RevisionValidation::failed : RevisionValidation::valid;
        }
        return validator_.state(revision);
    }
    std::optional<ValidationConclusion> take_validation_conclusion() {
        return validation_processing_ ? std::nullopt : validator_.take_conclusion();
    }

    // ---- The idle hook ----

    void tick(const BackgroundView &view) {
        const bool screen_changed = view.screen != last_screen_ || view.revision != last_revision_;
        last_screen_ = view.screen;
        last_revision_ = view.revision;
        validation_activity_ = validation_activity_ || view.input_active || screen_changed;
        if (validation_processing_) {
            if (!validation_done_.load(std::memory_order_acquire))
                return;
            validation_processing_ = false;
            if (!abandoned_revision_.empty()) {
                validator_.abandon_after_worker(abandoned_revision_, verdict_snapshot_);
                abandoned_revision_.clear();
            }
        }
        if (view.input_active)
            cancel_read();
        if (pending_validation_) {
            queue_validation();
            return;
        }
        if (drain_report(view.now_ms))
            return;
        if (read_)
            return;
        PrefetchView prefetch_view;
        prefetch_view.now_ms = view.now_ms;
        prefetch_view.input_active = view.input_active;
        prefetch_view.scheduler_idle = view.scheduler_idle;
        prefetch_view.storage_idle = view.storage_idle;
        prefetch_view.revision = view.revision;
        prefetch_view.screen = view.screen;
        prefetch_view.scene_epoch = view.scene_epoch;
        if (prefetcher_.tick(prefetch_view) || read_)
            return;
        ValidationView validation_view;
        validation_view.now_ms = view.now_ms;
        validation_view.activity = validation_activity_;
        validation_activity_ = false;
        validation_view.scheduler_idle = view.scheduler_idle;
        validation_view.storage_idle = view.storage_idle;
        if (auto request = validator_.poll(validation_view))
            start_validation_read(*request);
    }

    ContentPrefetchStats prefetch_stats() const { return prefetcher_.stats(); }
    bool read_in_flight() const { return read_.has_value(); }

  private:
    enum class ReadKind { prefetch, validation };

    /** The one background read in flight. */
    struct Read {
        std::shared_ptr<Operation> operation;
        uint64_t sequence = 0;
        ReadKind kind = ReadKind::prefetch;
        std::string revision;
        ContentPath path;
    };

    /** A finished read, posted by the storage worker. */
    struct Report {
        uint64_t sequence = 0;
        Status status;
        FileInfo info;
    };

    struct ValidationWork {
        Read read;
        Report report;
        uint64_t now_ms;
    };

    // ---- PrefetchPorts, answered from the runtime and the manifests ----

    std::vector<ContentPath> visible_targets() override {
        auto *screens = environment_.screens();
        return screens ? screens->reachable_screens() : std::vector<ContentPath>{};
    }
    std::vector<ContentPath> targets_of_decoded(const ContentPath &screen) override {
        auto *screens = environment_.screens();
        return screens ? screens->reachable_screens_of_cached(screen) : std::vector<ContentPath>{};
    }
    bool is_decoded(const ContentPath &screen) override {
        auto *screens = environment_.screens();
        return screens && screens->is_screen_cached(screen);
    }
    std::optional<FileRecord> manifest_record(const std::string &revision, const ContentPath &path) override {
        const auto *manifest = environment_.manifest(revision);
        if (!manifest)
            return std::nullopt;
        for (const auto &file : manifest->files)
            if (file.path == path)
                return file;
        return std::nullopt;
    }
    bool start_read(const std::string &revision, const FileRecord &record) override {
        auto operation = begin_read(ReadKind::prefetch, revision, record.path);
        const auto sequence = read_->sequence;
        const bool queued = environment_.submit_storage(operation, [this, operation, sequence, revision, record] {
            if (operation->cancelled())
                return;
            Report report;
            report.sequence = sequence;
            report.status = environment_.read_member(revision, record.path, record.byte_length, true, report.info,
                                                     operation.get());
            if (report.status.ok() && (report.info.bytes != record.byte_length || report.info.sha256 != record.sha256))
                report.status = Status::failure("content_digest_mismatch", "Prefetched content differs from manifest");
            post(std::move(report));
        });
        if (!queued)
            read_.reset();
        return queued;
    }
    void cancel_read() override {
        if (pending_validation_) {
            pending_validation_.reset();
            validator_.inspection_cancelled();
        }
        if (!read_)
            return;
        read_->operation->cancel();
        const auto kind = read_->kind;
        read_.reset();
        if (kind == ReadKind::prefetch)
            prefetcher_.cancel_outstanding();
        else
            validator_.inspection_cancelled();
    }
    bool can_decode(size_t bytes) override {
        return !environment_.can_decode_document || environment_.can_decode_document(bytes);
    }
    bool decode(const ContentPath &screen, const Bytes &bytes) override {
        auto *screens = environment_.screens();
        if (!screens || !screens->prepare_screen(screen, bytes).ok)
            return false;
        // Decoding consumed headroom; layout preparation is a separate
        // speculative allocation and must be admitted against the new heap.
        if (environment_.on_screen_prepared && can_decode(bytes.size()))
            environment_.on_screen_prepared(screen);
        return true;
    }

    // ---- Reads and their reports ----

    std::shared_ptr<Operation> begin_read(ReadKind kind, const std::string &revision, const ContentPath &path) {
        const auto sequence = ++next_sequence_;
        auto operation = std::make_shared<Operation>(OperationId{background_session, static_cast<uint32_t>(sequence)},
                                                     environment_.now_ms() + read_deadline_ms);
        read_ = Read{operation, sequence, kind, revision, path};
        return operation;
    }

    void start_validation_read(const InspectFile &request) {
        const auto revision = validator_.active_revision();
        auto operation = begin_read(ReadKind::validation, revision, request.path);
        const auto sequence = read_->sequence;
        const bool queued = environment_.submit_storage(operation, [this, operation, sequence, revision, request] {
            if (operation->cancelled())
                return;
            Report report;
            report.sequence = sequence;
            report.status = environment_.read_member(revision, request.path, request.max_bytes,
                                                     request.include_document_bytes, report.info, operation.get());
            post(std::move(report));
        });
        if (!queued) {
            read_.reset();
            validator_.inspection_cancelled();
        }
    }

    void post(Report report) {
        std::lock_guard<std::mutex> lock(mailbox_mutex_);
        if (mailbox_.size() == mailbox_capacity)
            mailbox_.erase(mailbox_.begin());
        mailbox_.push_back(std::move(report));
    }

    /** The report of the read in flight, if it has arrived; reports of cancelled reads are dropped. */
    std::optional<Report> take_report() {
        std::lock_guard<std::mutex> lock(mailbox_mutex_);
        std::optional<Report> found;
        for (auto &report : mailbox_)
            if (read_ && report.sequence == read_->sequence)
                found = std::move(report);
        mailbox_.clear();
        return found;
    }

    /** Applies the finished read. True when it was a heavy step that used this turn. */
    bool drain_report(uint64_t now_ms) {
        if (!read_)
            return false;
        auto report = take_report();
        if (!report)
            return false;
        const auto finished = std::move(*read_);
        read_.reset();
        if (finished.kind == ReadKind::prefetch) {
            finish_prefetch(finished, std::move(*report));
            return false;
        }
        if (report->status.code == "cancelled") {
            validator_.inspection_cancelled();
            return false;
        }
        if (!environment_.submit_validation ||
            (environment_.validation_worker_eligible && !environment_.validation_worker_eligible(finished.revision))) {
            finish_validation(finished, std::move(*report), now_ms);
            return true;
        }
        pending_validation_ = std::make_shared<ValidationWork>(ValidationWork{finished, std::move(*report), now_ms});
        queue_validation();
        return true;
    }

    void finish_prefetch(const Read &finished, Report report) {
        PrefetchedRead read;
        read.ok = report.status.ok();
        read.sha256 = std::move(report.info.sha256);
        read.bytes = std::make_shared<const Bytes>(std::move(report.info.document));
        prefetcher_.read_finished(finished.revision, finished.path, std::move(read));
    }

    void queue_validation() {
        auto work = pending_validation_;
        verdict_snapshot_ = validator_.verdict_snapshot();
        validation_revision_ = validator_.active_revision();
        validation_done_.store(false, std::memory_order_relaxed);
        validation_processing_ = true;
        auto operation = std::make_shared<Operation>(OperationId{background_session, static_cast<uint32_t>(++next_sequence_)},
                                                     environment_.now_ms() + read_deadline_ms);
        const bool queued = environment_.submit_validation(operation, [this, work] {
            finish_validation(work->read, std::move(work->report), work->now_ms);
            validation_done_.store(true, std::memory_order_release);
        });
        if (queued)
            pending_validation_.reset();
        else
            validation_processing_ = false;
    }

    void finish_validation(const Read &finished, Report report, uint64_t now_ms) {
        if (!report.status.ok()) {
            validator_.inspection_failed(now_ms, sc_error(report.status.code, report.status.message));
            return;
        }
        std::optional<Bytes> document;
        if (!report.info.document.empty())
            document = std::move(report.info.document);
        validator_.inspection_finished(now_ms, finished.path, report.info.bytes, std::move(report.info.sha256),
                                       std::move(document));
    }

    static constexpr size_t mailbox_capacity = 4;

    BackgroundContentEnvironment environment_;
    ContentPrefetcher prefetcher_;
    DeferredPackageValidator validator_;
    std::shared_ptr<ValidationWork> pending_validation_;
    std::map<std::string, std::optional<ScError>> verdict_snapshot_;
    std::string validation_revision_, abandoned_revision_;
    std::atomic<bool> validation_done_{false};
    bool validation_processing_ = false, validation_activity_ = false;
    std::optional<Read> read_;
    uint64_t next_sequence_ = 0;
    std::string last_screen_, last_revision_;
    std::mutex mailbox_mutex_;
    std::vector<Report> mailbox_;
};

} // namespace smoothie_control::platform
