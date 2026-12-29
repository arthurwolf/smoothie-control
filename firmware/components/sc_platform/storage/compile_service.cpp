// CompileService (plan Task 4.2): see compile_service.hpp.
#include "sc_platform/compile_service.hpp"
#include "sc_platform/pack_freshness.hpp"
#include <map>

namespace smoothie_control::platform {
namespace {
CompileResult failure(const CompileJob& job, std::string code, std::string message) {
    CompileResult result;
    result.diagnostics.push_back(CompileDiagnostic{job.source_path, 0, 0, std::move(code), std::move(message)});
    return result;
}
std::string parent_of(const std::string& relative) {
    const auto slash = relative.rfind('/');
    return slash == std::string::npos ? std::string() : relative.substr(0, slash);
}
}  // namespace

CompileService::CompileService(ContentStore& store, CheckedSet& checked, ScreenCompilerBackend& backend, Post post,
                               RunIo run_io, Limits limits)
    : store_(store), checked_(checked), backend_(backend), post_(std::move(post)), run_io_(std::move(run_io)),
      limits_(std::move(limits)) {}

void CompileService::enqueue_locked(Pending pending, Pending& refused) {
    using Priority = CompileJob::Priority;
    const auto background = [](const Pending& p) { return p.job.priority == Priority::background; };
    const auto same = std::find_if(queue_.begin(), queue_.end(), [&](const Pending& p) {
        return p.job.root == pending.job.root && p.job.source_path == pending.job.source_path && p.target == pending.target;
    });
    if (same != queue_.end()) {
        ++counters_.deduplicated;
        for (auto& callback : pending.callbacks) same->callbacks.push_back(std::move(callback));
        same->attempts = std::max(same->attempts, pending.attempts);
        if (!background(*same) || background(pending)) return;
        // A foreground retry can meet a background submission made during
        // compilation. Preserve foreground priority as well as both callbacks.
        pending = std::move(*same);
        queue_.erase(same);
        pending.job.priority = Priority::foreground;
    } else if (queue_.size() >= kMaxQueued) {
        // The worker can release the queue lock for a whole compile. Even
        // requeued work must observe the bound when submissions filled its slot.
        const auto oldest = std::find_if(queue_.begin(), queue_.end(), background);
        ++counters_.dropped;
        if (oldest == queue_.end()) {
            refused = std::move(pending);
            return;
        }
        refused = std::move(*oldest);
        queue_.erase(oldest);
    }

    // Retried work goes first within its priority. New work keeps FIFO order.
    if (pending.attempts && !background(pending)) queue_.push_front(std::move(pending));
    else if (!pending.attempts && background(pending)) queue_.push_back(std::move(pending));
    else queue_.insert(std::find_if(queue_.begin(), queue_.end(), background), std::move(pending));
}

void CompileService::report_dropped(Pending& refused) {
    if (refused.callbacks.empty()) return;
    const auto result = failure(refused.job, "compile_queue_full", "Compile queue full; job dropped");
    for (auto& callback : refused.callbacks) callback(result);
}

void CompileService::submit(CompileJob job, Callback callback) {
    auto target = target_key(job.target);
    Pending pending{std::move(job), std::move(target), {}, 0};
    if (callback) pending.callbacks.push_back(std::move(callback));
    Pending refused;
    bool post = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        enqueue_locked(std::move(pending), refused);
        if (!scheduled_ && !queue_.empty()) scheduled_ = post = true;
    }
    report_dropped(refused);
    if (post) schedule_drain();
}

size_t CompileService::queued() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
}
bool CompileService::foreground_active() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return running_foreground_ ||
           (!queue_.empty() && queue_.front().job.priority == CompileJob::Priority::foreground);
}
CompileService::Counters CompileService::counters() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return counters_;
}

void CompileService::schedule_drain() {
    if (post_([this] { drain(); })) return;
    // A refused dispatch cannot retire the scheduled flag. Detach every
    // waiter that relied on it before calling back (callbacks may submit).
    std::deque<Pending> waiting;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        scheduled_ = false;
        waiting.swap(queue_);
        counters_.dropped += waiting.size();
    }
    for (auto& pending : waiting) {
        if (pending.callbacks.empty()) continue;
        const auto result = failure(pending.job, "compiler_unavailable", "Compile worker refused work");
        for (auto& callback : pending.callbacks) callback(result);
    }
}

void CompileService::drain() {
    Pending pending;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) {
            scheduled_ = false;
            return;
        }
        pending = std::move(queue_.front());
        queue_.pop_front();
        running_foreground_ = pending.job.priority == CompileJob::Priority::foreground;
    }
    CompileResult result;
    const bool finished = run(pending, result);
    Pending refused;
    bool more;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        running_foreground_ = false;
        if (!finished) {
            ++counters_.conflicts;
            enqueue_locked(std::move(pending), refused);
        }
        more = !queue_.empty();
        if (!more) scheduled_ = false;
    }
    report_dropped(refused);
    if (finished) {
        for (auto& callback : pending.callbacks) callback(result);
    }
    if (more) schedule_drain();
}

void CompileService::ensure_format(ContentRoot root, uint64_t generation, const std::array<uint8_t, 32>& registry_sha256) {
    // Already on the storage worker. Share positive checks with both readers.
    // A write invalidates the cache, so the next check reads the saved line.
    const std::string line = compiled_format_line(registry_sha256);
    checked_.verify_format(root, generation, line, [&] {
        const ContentPath format{root, std::string(content_layout::kCompiledPrefix) + "FORMAT"};
        Bytes current;
        const auto read = store_.read(format, 256, current);
        if (read.ok() && pack_freshness::format_line_matches(current, line)) return true;
        if (!read.ok() && read.code != "content_not_found" && read.code != "content_too_large") return false;
        if (generation != store_.generation(root)) return false;
        Bytes content(line.begin(), line.end());
        content.push_back('\n');
        // An oversized generated marker is malformed, not user content.
        if (read.code == "content_too_large")
            (void)store_.write_atomic(format, content, ChangeOrigin::compiler);
        else
            (void)store_.write_atomic_if(format, content, ChangeOrigin::compiler, {{format, read.ok() ? &current : nullptr}});
        return false;
    });
}

bool CompileService::run(Pending& pending, CompileResult& result) {
    const auto& job = pending.job;
    if (job.root == ContentRoot::builtin) {
        result = failure(job, "content_root_read_only", "Built-in content is compiled at firmware build time");
        std::lock_guard<std::mutex> lock(mutex_);
        ++counters_.failed;
        return true;
    }
    // Opened before the first read: a change to the source or a dependency from now on refuses the mark below.
    auto ticket = checked_.open_ticket(job.root);
    const auto generation = store_.generation(job.root);
    // Every file the compiler asked for, below src/: its bytes and stamp, or no bytes when it did not exist.
    struct Seen { std::optional<Bytes> bytes; SourceStamp stamp; };
    std::map<std::string, Seen, std::less<>> seen;
    Status read_error;
    CompileInput input;
    input.source_path = job.source_path;
    input.target = job.target;
    input.limits = limits_;
    input.read = [&](std::string_view below_src) -> std::optional<SourceFile> {
        if (!read_error.ok()) return std::nullopt;
        // Repeated requests answer from the first read, so the publish expectation matches what was compiled.
        if (auto known = seen.find(below_src); known != seen.end()) {
            if (!known->second.bytes) return std::nullopt;
            return SourceFile{known->first, *known->second.bytes, known->second.stamp};
        }
        const std::string key(below_src);
        const ContentPath path{job.root, std::string(content_layout::kSourcePrefix) + key};
        FileStamp stamp;
        Bytes bytes;
        const Status status = run_io_([&]() -> Status {
            if (auto s = store_.stat(path, stamp); !s.ok()) return s;
            return store_.read(path, limits_.max_document_bytes, bytes);
        });
        if (!status.ok()) {
            // Only a confirmed absence becomes an expectation; another failure just fails the compile.
            if (status.code == "content_not_found") seen.emplace(key, Seen{std::nullopt, {}});
            else read_error = status;
            return std::nullopt;
        }
        const SourceStamp source_stamp{stamp.size, stamp.mtime};
        auto at = seen.emplace(key, Seen{std::move(bytes), source_stamp}).first;
        return SourceFile{key, *at->second.bytes, source_stamp};
    };
    result = backend_.compile(input);
    // An optional dependency may be absent, but an I/O failure must not
    // silently compile a different screen without that dependency.
    if (!read_error.ok()) result = failure(job, read_error.code, read_error.message);
    if (!result.ok) {
        std::lock_guard<std::mutex> lock(mutex_);
        ++counters_.failed;
        return true;
    }
    const ContentPath pack{job.root, content_layout::pack_relative(pending.target, job.source_path)};
    std::vector<ContentWriteExpectation> expected;
    expected.reserve(seen.size());
    for (const auto& [below, file] : seen)
        expected.push_back(ContentWriteExpectation{ContentPath{job.root, std::string(content_layout::kSourcePrefix) + below},
                                                   file.bytes ? &*file.bytes : nullptr});
    const Status written = run_io_([&]() -> Status {
        if (generation != store_.generation(job.root))
            return Status::failure("content_volume_changed", "Storage changed while compiling");
        if (auto s = store_.make_directories(ContentPath{job.root, parent_of(pack.relative)}, ChangeOrigin::compiler); !s.ok())
            return s;
        auto published = store_.write_atomic_if(pack, result.pack, ChangeOrigin::compiler, expected);
        if (published.ok() && generation == store_.generation(job.root))
            ensure_format(job.root, generation, result.header.registry_sha256);
        return published;
    });
    const bool changed = written.code == "content_volume_changed" || generation != store_.generation(job.root);
    if (!changed && written.code == "edit_conflict" && pending.attempts < kMaxConflictRetries) {
        ++pending.attempts;
        return false;
    }
    if (changed || written.code == "edit_conflict") {
        result = failure(job, changed ? "content_volume_changed" : "edit_conflict",
                         changed ? "Storage changed while compiling" : "Source is still changing");
        std::lock_guard<std::mutex> lock(mutex_);
        ++counters_.failed;
        if (!changed) ++counters_.conflicts;
        return true;
    }
    if (written.ok()) {
        const auto dependency_keys = pack_freshness::dependency_keys(job.root, result.header);
        checked_.mark(job.root, generation, CheckedSet::key(job.root, job.source_path), dependency_keys, &ticket);
    }
    // A pack that could not be published (full or read-only card) is still a valid
    // compile of what was read: deliver it, mark nothing, and the next open compiles again.
    std::lock_guard<std::mutex> lock(mutex_);
    ++counters_.ok;
    if (!written.ok()) ++counters_.write_failures;
    return true;
}
}  // namespace smoothie_control::platform
