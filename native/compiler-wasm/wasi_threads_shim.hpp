#pragma once
// Force-included (-include) by native/compiler-wasm/build.sh only. The wasm32-wasip1 libc++ of wasi-sdk is built
// without threads, so <mutex> declares no std::mutex; the module is single-threaded (one compile job at a time, no
// shared memory), so the registry cache lock in native/core/src/registry_binary.hpp can be a no-op there.
#include <mutex>
#if (defined(_LIBCPP_HAS_THREADS) && !_LIBCPP_HAS_THREADS) || defined(_LIBCPP_HAS_NO_THREADS)
namespace std {
class mutex {
public:
    constexpr mutex() noexcept = default;
    mutex(const mutex&) = delete;
    mutex& operator=(const mutex&) = delete;
    void lock() noexcept {}
    bool try_lock() noexcept { return true; }
    void unlock() noexcept {}
};
}  // namespace std
#endif
