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
// (at most kMaxConflictRetries times). A continuing conflict reports an error instead of delivering a stale screen.
// After every pack it publishes it makes sure
// compiled/FORMAT holds the firmware's line, so device-compiled packs pass the loader's stamp check. A pack that cannot be written (full card, read-only card) is still delivered with
// ok=true and nothing is marked, so the screen opens and the next open compiles again.
#include "sc_platform/checked_set.hpp"
#include "sc_platform/content_files.hpp"
#include <smoothie_control/screen_compiler.hpp>
#include <deque>
#include <functional>
#include <memory>
#include <string>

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
/** Plan Task 6.3: compiles with the screen compiler Wasm module read from `path` on `root` (data/system/ on the SD
 *  card), whose SHA-256 must equal `expected_sha256` (kScreenCompilerSha256). The module is loaded on the first job and
 *  dropped by release_if_idle() after `idle_ms` without jobs, or after a trap/timeout. A missing or different module
 *  makes every compile return one `compiler_missing` diagnostic naming the file and digest. Thread-safe. */
class WasmCompilerBackend final : public ScreenCompilerBackend {
public:
    struct Options {
        ContentStore* store = nullptr;
        ContentRoot root = ContentRoot::sd;
        std::string path;              // "data/system/screen-compiler-v1.wasm"
        std::string expected_sha256;   // lower-case hex
        /** Runs file I/O on an internal-stack worker (inline when empty), as CompileService::RunIo. */
        std::function<Status(const std::function<Status()>&)> run_io;
        /** Linear-memory cap, runtime allocator, clock and log for the module (see screen_compiler_module.hpp). */
        std::function<std::size_t()> available;
        std::function<void*(std::size_t)> allocate;
        std::function<void(void*)> release;
        std::function<std::uint64_t()> now_ms;
        std::function<void(int, const std::string&)> log;
        std::uint64_t idle_ms = 30000;
    };
    struct Stats {
        bool loaded = false;
        std::uint32_t loads = 0, jobs = 0, missing = 0, traps = 0;
        std::uint64_t last_job_ms = 0, max_job_ms = 0, load_ms = 0;
        std::uint32_t memory_pages = 0;
        std::size_t runtime_bytes = 0, peak_runtime_bytes = 0;
        std::string last_error;
    };
    explicit WasmCompilerBackend(Options options);
    ~WasmCompilerBackend() override;
    CompileResult compile(const CompileInput&) override;
    /** customize_screen_yaml through the module (plan Task 6.5); compiler_missing like compile(). */
    Result<ScreenCustomizationResult> customize(const Bytes& base, const Bytes& current, const ScreenCustomization&, const Limits&);
    /** Drops the loaded module (and its PSRAM) when no job ran for idle_ms; returns true when it did. */
    bool release_if_idle();
    Stats stats() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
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
    /** Queues work for later. False means it was refused and cannot run. */
    using Post = std::function<bool(std::function<void()> work)>;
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

    void ensure_format(ContentRoot root, uint64_t generation, const std::array<uint8_t, 32>& registry_sha256);
    void enqueue_locked(Pending pending, Pending& refused);
    static void report_dropped(Pending& refused);
    void schedule_drain();
    void drain();
    // Compiles and publishes one job; returns false when it was requeued after an edit conflict.
    bool run(Pending& pending, CompileResult& result);
};
}  // namespace smoothie_control::platform
