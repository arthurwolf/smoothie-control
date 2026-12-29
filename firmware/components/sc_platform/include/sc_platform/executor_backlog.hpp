#pragma once

#include "executor.hpp"

namespace smoothie_control::platform {

// A single scheduler admits and cancels work. Both it and the compiler
// worker may enqueue the next step of a screen edit.
class ExecutorBacklog {
public:
    explicit ExecutorBacklog(size_t capacity) : capacity_(capacity) {}

    bool push(Executor::Work work) {
        if (!work.operation || !work.call) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_ || pending_.size() >= capacity_) return false;
        pending_.push_back(std::move(work));
        return true;
    }

    void admit(Executor& worker, size_t budget) {
        std::lock_guard<std::mutex> lock(mutex_);
        while (budget-- && !pending_.empty() && worker.try_submit(pending_.front()))
            pending_.pop_front();
    }

    void cancel(OperationId id) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& item : pending_)
            if (item.operation->id == id) item.operation->cancel();
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        for (auto& item : pending_) item.operation->cancel();
        if (AllocationBoundary::is_failed()) pending_.clear();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return pending_.size();
    }
    bool empty() const { return size() == 0; }

private:
    mutable std::mutex mutex_;
    const size_t capacity_;
    std::deque<Executor::Work> pending_;
    bool closed_ = false;
};

} // namespace smoothie_control::platform
