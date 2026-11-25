// CompileService (plan Task 4.2): see compile_service.hpp.
#include "sc_platform/compile_service.hpp"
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

void CompileService::insert_locked(Pending pending) {
    if (pending.job.priority == CompileJob::Priority::foreground) {
        // After the last queued foreground job, before every background job.
        auto at = std::find_if(queue_.begin(), queue_.end(),
                               [](const Pending& p) { return p.job.priority == CompileJob::Priority::background; });
        queue_.insert(at, std::move(pending));
    } else {
        queue_.push_back(std::move(pending));
    }
}

void CompileService::submit(CompileJob job, Callback callback) {
    std::vector<Callback> refused;
    CompileJob refused_job;
    bool post = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto target = target_key(job.target);
        auto same = std::find_if(queue_.begin(), queue_.end(), [&](const Pending& p) {
            return p.job.root == job.root && p.job.source_path == job.source_path && p.target == target;
        });
        if (same != queue_.end()) {
            ++counters_.deduplicated;
            if (callback) same->callbacks.push_back(std::move(callback));
            if (job.priority == CompileJob::Priority::foreground && same->job.priority == CompileJob::Priority::background) {
                Pending upgraded = std::move(*same);
                queue_.erase(same);
                upgraded.job.priority = CompileJob::Priority::foreground;
                insert_locked(std::move(upgraded));
            }
        } else {
            bool accept = true;
            if (queue_.size() >= kMaxQueued) {
                // The oldest background job is the first background entry (FIFO behind the foreground ones).
                auto oldest = std::find_if(queue_.begin(), queue_.end(),
                                           [](const Pending& p) { return p.job.priority == CompileJob::Priority::background; });
                ++counters_.dropped;
                if (oldest != queue_.end()) {
                    refused_job = oldest->job;
                    refused = std::move(oldest->callbacks);
                    queue_.erase(oldest);
                } else {
                    // 32 foreground jobs waiting: refuse the new one.
                    accept = false;
                    refused_job = job;
                    if (callback) refused.push_back(std::move(callback));
                }
            }
            if (accept) {
                Pending pending{std::move(job), target, {}, 0};
                if (callback) pending.callbacks.push_back(std::move(callback));
                insert_locked(std::move(pending));
            }
        }
        if (!scheduled_ && !queue_.empty()) scheduled_ = post = true;
    }
    if (!refused.empty()) {
        const auto result = failure(refused_job, "compile_queue_full", "Compile queue full; job dropped");
        for (auto& cb : refused) cb(result);
    }
    if (post) post_([this] { drain(); });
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
    std::vector<Callback> callbacks;
    bool more = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        running_foreground_ = false;
        if (finished) {
            callbacks = std::move(pending.callbacks);
        } else {
            // Requeued after an edit conflict: merge into an equal job submitted meanwhile, or go first in its priority.
            ++counters_.conflicts;
            auto same = std::find_if(queue_.begin(), queue_.end(), [&](const Pending& p) {
                return p.job.root == pending.job.root && p.job.source_path == pending.job.source_path && p.target == pending.target;
            });
            if (same != queue_.end()) {
                for (auto& cb : pending.callbacks) same->callbacks.push_back(std::move(cb));
                same->attempts = std::max(same->attempts, pending.attempts);
            } else {
                auto at = pending.job.priority == CompileJob::Priority::foreground
                              ? queue_.begin()
                              : std::find_if(queue_.begin(), queue_.end(), [](const Pending& p) {
                                    return p.job.priority == CompileJob::Priority::background;
                                });
                queue_.insert(at, std::move(pending));
            }
        }
        more = !queue_.empty();
        if (!more) scheduled_ = false;
    }
    for (auto& cb : callbacks)
        if (cb) cb(result);
    if (more) post_([this] { drain(); });
}

void CompileService::ensure_format(ContentRoot root, const std::array<uint8_t, 32>& registry_sha256) {
    // A card compiled only on the device has no compiled/FORMAT; without it the loader's stamp check (§3.6 step 4)
    // never passes. Pack headers still carry ABI, target and registry, so writing the line here is safe.
    // One small read per published pack, no cache: FORMAT rewritten over USB must be repaired by the next compile.
    const std::string line = compiled_format_line(registry_sha256);
    const ContentPath format{root, std::string(content_layout::kCompiledPrefix) + "FORMAT"};
    const Status status = run_io_([&]() -> Status {
        Bytes current;
        if (store_.read(format, 256, current).ok()) {
            std::string text(current.begin(), current.end());
            while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' ')) text.pop_back();
            if (text == line) return {};
        }
        const std::string content = line + "\n";
        return store_.write_atomic(format, Bytes(content.begin(), content.end()), ChangeOrigin::compiler);
    });
    (void)status;  // a failed FORMAT write only costs stamp hits (every open hashes) until the next compile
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
    CompileInput input;
    input.source_path = job.source_path;
    input.target = job.target;
    input.limits = limits_;
    input.read = [&](std::string_view below_src) -> std::optional<SourceFile> {
        const std::string key(below_src);
        // Repeated requests answer from the first read, so the publish expectation matches what was compiled.
        if (auto known = seen.find(key); known != seen.end()) {
            if (!known->second.bytes) return std::nullopt;
            return SourceFile{key, *known->second.bytes, known->second.stamp};
        }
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
            return std::nullopt;
        }
        const SourceStamp source_stamp{stamp.size, stamp.mtime};
        auto at = seen.emplace(key, Seen{std::move(bytes), source_stamp}).first;
        return SourceFile{key, *at->second.bytes, source_stamp};
    };
    result = backend_.compile(input);
    if (!result.ok) {
        std::lock_guard<std::mutex> lock(mutex_);
        ++counters_.failed;
        return true;
    }
    const ContentPath pack{job.root, content_layout::pack_relative(pending.target, job.source_path)};
    std::vector<ContentWriteExpectation> expected;
    for (const auto& [below, file] : seen)
        expected.push_back(ContentWriteExpectation{ContentPath{job.root, std::string(content_layout::kSourcePrefix) + below},
                                                   file.bytes ? &*file.bytes : nullptr});
    const Status written = run_io_([&]() -> Status {
        if (auto s = store_.make_directories(ContentPath{job.root, parent_of(pack.relative)}, ChangeOrigin::compiler); !s.ok())
            return s;
        return store_.write_atomic_if(pack, result.pack, ChangeOrigin::compiler, expected);
    });
    if (written.code == "edit_conflict" && pending.attempts < kMaxConflictRetries) {
        ++pending.attempts;
        return false;
    }
    if (written.ok()) {
        ensure_format(job.root, result.header.registry_sha256);
        std::vector<uint64_t> dependency_keys;
        for (const auto& dependency : result.header.dependencies)
            dependency_keys.push_back(CheckedSet::key(job.root, dependency.path));
        checked_.mark(job.root, generation, CheckedSet::key(job.root, job.source_path), dependency_keys, &ticket);
    }
    // A pack that could not be published (full or read-only card, conflicts beyond the retries) is still a valid
    // compile of what was read: deliver it, mark nothing, and the next open compiles again.
    std::lock_guard<std::mutex> lock(mutex_);
    ++counters_.ok;
    if (!written.ok()) ++counters_.write_failures;
    return true;
}
}  // namespace smoothie_control::platform
