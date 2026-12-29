#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <sys/stat.h>

// Linked only into the probe record tests. An owner switch can time out
// before the writer returns. Record the start as well as the result, so the
// last unfinished file or directory sync is visible even on early exit.
extern "C" int __real_fsync(int);

extern "C" int __wrap_fsync(int fd) {
    using Clock = std::chrono::steady_clock;
    static std::atomic<unsigned> sequence{0};
    const int initial_errno = errno;
    const unsigned id = ++sequence;
    struct stat status{};
    const char* target = ::fstat(fd, &status) != 0 ? "unknown" :
        S_ISDIR(status.st_mode) ? "directory" : "file";
    std::fprintf(stderr, "Probe sync %u %s started\n", id, target);
    const auto start = Clock::now();
    errno = initial_errno;
    const int result = __real_fsync(fd);
    const int saved_errno = errno;
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start);
    std::fprintf(stderr, "Probe sync %u %s finished in %lld ms, result=%d errno=%d\n",
                 id, target, static_cast<long long>(elapsed.count()), result, result ? saved_errno : 0);
    errno = saved_errno;
    return result;
}
