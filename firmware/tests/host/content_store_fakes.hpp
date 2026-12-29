#pragma once
// Shared helpers for the Phase 4 host suites (compile-service, pack-loader, background-checker): a real ContentFiles on
// a temporary directory, wrapped by a decorator that counts read/stat calls per path and injects failures.
#include "sc_platform/content_files.hpp"
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include <algorithm>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

namespace sc_test {
using namespace smoothie_control::platform;
namespace fs = std::filesystem;
inline int failures = 0;
#define CHECK(condition)                                                                  \
    do {                                                                                  \
        if (!(condition)) {                                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #condition "\n"; \
            ++sc_test::failures;                                                          \
        }                                                                                 \
    } while (0)

inline fs::path make_root(const char* name) {
    auto pattern = (fs::temp_directory_path() / (std::string(name) + "XXXXXX")).string();
    const char* made = mkdtemp(pattern.data());
    if (!made) std::abort();
    return made;
}
inline smoothie_control::Bytes bytes_of(const std::string& text) { return {text.begin(), text.end()}; }
inline void put(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}
inline std::string get(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
inline void set_mtime(const fs::path& path, int64_t seconds) {
    struct timeval times[2]{};
    times[0].tv_sec = times[1].tv_sec = time_t(seconds);
    ::utimes(path.c_str(), times);
}
inline ContentPath src(const std::string& below, ContentRoot root = ContentRoot::sd) {
    return ContentPath{root, "data/screens/src/" + below};
}

/** Counts calls per relative path and fails chosen operations; everything else goes to a real ContentFiles. */
class CountingStore final : public ContentStore {
public:
    explicit CountingStore(ContentFiles& inner) : inner_(inner) {}
    mutable std::map<std::string, int> reads, stats, lists;
    std::map<std::string, int> writes, removals;
    std::vector<std::pair<std::string, ChangeOrigin>> write_log, remove_log;
    // Failure injected for writes whose path starts with this prefix (empty = none).
    std::string fail_write_prefix;
    std::string fail_stat_path;
    Status fail_write_status = Status::failure("io_error", "No space left on device (injected)");
    mutable uint32_t serial = 0x5C000001u;

    int total_reads() const { int n = 0; for (auto& [p, c] : reads) n += c; return n; }
    int total_stats() const { int n = 0; for (auto& [p, c] : stats) n += c; return n; }
    int reads_under(const std::string& prefix) const {
        int n = 0;
        for (auto& [p, c] : reads)
            if (p.rfind(prefix, 0) == 0) n += c;
        return n;
    }
    int stats_under(const std::string& prefix) const {
        int n = 0;
        for (auto& [p, c] : stats)
            if (p.rfind(prefix, 0) == 0) n += c;
        return n;
    }
    void reset_counts() { stat_log.clear(); largest_range = 0; reads.clear(); stats.clear(); lists.clear(); writes.clear(); removals.clear(); write_log.clear(); remove_log.clear(); }

    Status read(const ContentPath& path, size_t limit, std::vector<uint8_t>& out) const override {
        ++reads[path.relative];
        return inner_.read(path, limit, out);
    }
    Status read_blocks(const ContentPath& path, const FileStamp& stamp,
                       const std::function<void(const uint8_t*, size_t)>& consume) const override {
        ++reads[path.relative];
        return inner_.read_blocks(path, stamp, [&](const uint8_t* data, size_t count) {
            largest_range = std::max(largest_range, count);
            consume(data, count);
        });
    }
    mutable size_t largest_range = 0;
    Status read_range(const ContentPath& path, uint64_t offset, size_t count, std::vector<uint8_t>& out) const override {
        ++reads[path.relative];
        largest_range = std::max(largest_range, count);
        return inner_.read_range(path, offset, count, out);
    }
    mutable std::vector<std::string> stat_log;
    Status stat(const ContentPath& path, FileStamp& out) const override {
        ++stats[path.relative];
        stat_log.push_back(path.relative);
        if (!fail_stat_path.empty() && path.relative == fail_stat_path)
            return Status::failure("content_io_error", "Injected metadata read failure");
        return inner_.stat(path, out);
    }
    Status list(const ContentPath& directory, size_t max_entries, std::vector<DirectoryEntry>& out) const override {
        ++lists[directory.relative];
        return inner_.list(directory, max_entries, out);
    }
    Status write_atomic(const ContentPath& path, const std::vector<uint8_t>& bytes, ChangeOrigin origin) override {
        if (auto s = injected(path); !s.ok()) return s;
        ++writes[path.relative];
        write_log.emplace_back(path.relative, origin);
        return inner_.write_atomic(path, bytes, origin);
    }
    Status write_atomic_if(const ContentPath& path, const std::vector<uint8_t>& bytes, ChangeOrigin origin,
                           const std::vector<ContentWriteExpectation>& expected) override {
        if (auto s = injected(path); !s.ok()) return s;
        ++writes[path.relative];
        write_log.emplace_back(path.relative, origin);
        return inner_.write_atomic_if(path, bytes, origin, expected);
    }
    Status remove(const ContentPath& path, ChangeOrigin origin) override {
        ++removals[path.relative];
        remove_log.emplace_back(path.relative, origin);
        return inner_.remove(path, origin);
    }
    Status remove_tree(const ContentPath& path, ChangeOrigin origin, const Operation& operation) override {
        ++removals[path.relative];
        remove_log.emplace_back(path.relative, origin);
        return inner_.remove_tree(path, origin, operation);
    }
    Status make_directories(const ContentPath& path, ChangeOrigin origin) override { return inner_.make_directories(path, origin); }
    size_t open_sessions() const override { return inner_.open_sessions(); }
    Status volume_serial(ContentRoot, uint32_t& out) const override {
        out = serial;
        return {};
    }
    uint64_t generation(ContentRoot root) const override { return inner_.generation(root); }
    void notify_volume_reset(ContentRoot root) override { inner_.notify_volume_reset(root); }

private:
    ContentFiles& inner_;
    Status injected(const ContentPath& path) const {
        if (!fail_write_prefix.empty() && path.relative.rfind(fail_write_prefix, 0) == 0) return fail_write_status;
        return {};
    }
};

/** Collects work posted to the "compile worker"; tests run it explicitly. */
struct ManualWorker {
    std::deque<std::function<void()>> posted;
    bool accepting = true;
    std::function<bool(std::function<void()>)> poster() {
        return [this](std::function<void()> work) {
            if (!accepting) return false;
            posted.push_back(std::move(work));
            return true;
        };
    }
    // Runs posted work (including work posted while running) until none is left.
    size_t run_all() {
        size_t ran = 0;
        while (!posted.empty()) {
            auto work = std::move(posted.front());
            posted.pop_front();
            work();
            ++ran;
        }
        return ran;
    }
    bool run_one() {
        if (posted.empty()) return false;
        auto work = std::move(posted.front());
        posted.pop_front();
        work();
        return true;
    }
};
inline Status run_inline(const std::function<Status()>& io) { return io(); }

inline int finish(const char* suite) {
    if (failures) {
        std::cerr << failures << " " << suite << " check(s) failed\n";
        return 1;
    }
    std::cout << "{\"type\":\"result\",\"suite\":\"" << suite << "\",\"status\":\"passed\"}\n";
    return 0;
}
}  // namespace sc_test
