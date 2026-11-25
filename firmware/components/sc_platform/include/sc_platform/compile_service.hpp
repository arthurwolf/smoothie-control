#pragma once
// CompileService: compiles screen sources into packs on one worker (plan
// docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.8, Task 4.2).
//
// One bounded queue of 32 jobs, deduplicated by (root, source path, target). Foreground jobs run before every queued
// background job; a running job is never interrupted. When the queue is full the oldest background job is dropped
// (its callbacks receive the diagnostic `compile_queue_full`); a full queue of foreground jobs refuses the new job.
//
// A job reads its source and dependencies through the ContentStore (on the internal-stack I/O runner: SD and SPI-flash
// FAT access never runs on a PSRAM stack), compiles them on the compile worker, then publishes the pack with
// write_atomic_if expecting exactly the bytes it compiled. Ordering on success: pack written, then CheckedSet::mark, then
// every callback. A source edited during the compile makes the publish fail with edit_conflict and the job runs again
// (at most kMaxConflictRetries times). After every pack it publishes it makes sure
// compiled/FORMAT holds the firmware's line, so device-compiled packs pass the loader's stamp check. A pack that cannot be written (full card, read-only card) is still delivered with
// ok=true and nothing is marked, so the screen opens and the next open compiles again.
#include "sc_platform/checked_set.hpp"
#include "sc_platform/content_files.hpp"
#include <smoothie_control/screen_compiler.hpp>
#include <deque>

namespace smoothie_control::platform {
/** Compiles one source; NativeCompilerBackend (firmware) or, later, the WAMR-hosted compiler module. A backend that
 *  cannot compile at all returns a diagnostic with code `compiler_missing`. */
class ScreenCompilerBackend {
public:
    virtual ~ScreenCompilerBackend() = default;
    virtual CompileResult compile(const CompileInput&) = 0;
};
/** compile_source with the generated component registry and its SCRG digest filled in when the input has none. */
class NativeCompilerBackend final : public ScreenCompilerBackend {
public:
    CompileResult compile(const CompileInput&) override;
};

struct CompileJob {
    enum class Priority : uint8_t { foreground, background };
    ContentRoot root = ContentRoot::sd;
    std::string source_path;  // below data/screens/src/, for example "cnc/home.yaml"
    Viewport target;
    Priority priority = Priority::background;
};

class CompileService {
public:
    using Callback = std::function<void(const CompileResult&)>;
    /** Queues `work` on the compile worker (never runs it inline from submit()). */
    using Post = std::function<void(std::function<void()> work)>;
    /** Runs `io` synchronously on a worker with an internal-RAM stack and returns its status (inline on hosts). */
    using RunIo = std::function<Status(const std::function<Status()>& io)>;
    static constexpr size_t kMaxQueued = 32;
    static constexpr unsigned kMaxConflictRetries = 3;
    struct Counters {
        uint32_t ok = 0, failed = 0, deduplicated = 0, dropped = 0, conflicts = 0, write_failures = 0;
    };

    CompileService(ContentStore& store, CheckedSet& checked, ScreenCompilerBackend& backend, Post post, RunIo run_io,
                   Limits limits = {});
    CompileService(const CompileService&) = delete;
    CompileService& operator=(const CompileService&) = delete;

    void submit(CompileJob job, Callback callback);
    /** Jobs waiting, not counting the one running. */
    size_t queued() const;
    /** A foreground job is queued or running (the background checker stays idle meanwhile). */
    bool foreground_active() const;
    Counters counters() const;

private:
    struct Pending {
        CompileJob job;
        std::string target;  // target_key(job.target)
        std::vector<Callback> callbacks;
        unsigned attempts = 0;
    };
    ContentStore& store_;
    CheckedSet& checked_;
    ScreenCompilerBackend& backend_;
    Post post_;
    RunIo run_io_;
    Limits limits_;
    mutable std::mutex mutex_;
    std::deque<Pending> queue_;  // foreground jobs first, FIFO within a priority
    bool scheduled_ = false;      // a drain is posted or running
    bool running_foreground_ = false;
    Counters counters_;

    void ensure_format(ContentRoot root, const std::array<uint8_t, 32>& registry_sha256);
    void insert_locked(Pending pending);
    void drain();
    // Compiles and publishes one job; returns false when it was requeued after an edit conflict.
    bool run(Pending& pending, CompileResult& result);
};
}  // namespace smoothie_control::platform
