#pragma once
#include <atomic>
#include <cstddef>

namespace smoothie_control::platform {

// Long-bar (ESP32-S3-Touch-LCD-3.49) background package validation runs on the storage worker so the input scheduler
// never stalls. The recursive validator measured about 57 KiB deep on the built-in demo, leaving only 3,356 bytes of a
// 60 KiB stack. Task stacks must be internal RAM (the worker also reads flash FAT, which runs with the cache disabled).
// A 68 KiB stack failed to allocate on hardware (largest internal block 63,488 bytes after application_initialize, boot
// stage scheduler_allocation_failed), so the stack stays at 60 KiB and the headroom is guarded instead.
constexpr size_t kValidationWorkerStackBytes = 61440;
// A finished validation that left less than this many free stack bytes withdraws worker eligibility: later validations
// return to the scheduler path instead of risking an overflow of the worker stack.
constexpr size_t kValidationWorkerMinHeadroomBytes = 2048;

class ValidationWorkerGuard {
  public:
    // Returns true while worker validation is still allowed after observing the stack high-water mark.
    bool observe(size_t free_stack_bytes) {
        size_t lowest = lowest_.load(std::memory_order_relaxed);
        while (free_stack_bytes < lowest &&
               !lowest_.compare_exchange_weak(lowest, free_stack_bytes, std::memory_order_relaxed)) {
        }
        if (free_stack_bytes < kValidationWorkerMinHeadroomBytes)
            withdrawn_.store(true, std::memory_order_relaxed);
        return allowed();
    }
    bool allowed() const { return !withdrawn_.load(std::memory_order_relaxed); }
    size_t lowest_free_bytes() const { return lowest_.load(std::memory_order_relaxed); }

  private:
    std::atomic<size_t> lowest_{static_cast<size_t>(-1)};
    std::atomic<bool> withdrawn_{false};
};

} // namespace smoothie_control::platform
