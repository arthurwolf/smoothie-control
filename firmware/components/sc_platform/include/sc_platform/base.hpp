#pragma once
#include <smoothie_control/contracts.hpp>
#include <esp_err.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <new>
#include <stdexcept>

namespace smoothie_control::platform {
// Private adapter outcomes deliberately do not duplicate serialized contracts.
struct Status {
    std::string code;
    std::string message;
    bool ok() const { return code.empty(); }
    static Status failure(std::string c, std::string m) { return {std::move(c), std::move(m)}; }
};
inline Status idf_status(esp_err_t value, const char* operation) {
    return value == ESP_OK ? Status{} : Status::failure("platform_io_error",
        std::string(operation) + ": " + esp_err_to_name(value));
}
// A failed driver detach retains the callback owner and its dependencies. Public
// shutdown reports the error; destruction is the final ownership barrier.
template<class F> void retain_until_detached(F detach){
    try{while(!detach().ok())vTaskDelay(pdMS_TO_TICKS(20));}
    catch(const std::bad_alloc&){for(;;)vTaskDelay(pdMS_TO_TICKS(1000));}
    catch(const std::length_error&){for(;;)vTaskDelay(pdMS_TO_TICKS(1000));}
}
inline uint64_t now_ms() {
    const auto micros = esp_timer_get_time();
    return micros <= 0 ? 0 : std::min<uint64_t>(uint64_t(micros / 1000), 9007199254740991ULL);
}
template<class F> struct ScopeExit {
    F call;explicit ScopeExit(F f):call(std::move(f)){}
    ~ScopeExit()noexcept{call();}
    ScopeExit(const ScopeExit&)=delete;
};
struct OwnedFile {
    FILE* value=nullptr;
    explicit OwnedFile(FILE* f):value(f){}
    ~OwnedFile(){if(value)fclose(value);}
    OwnedFile(const OwnedFile&)=delete;
    operator FILE*()const{return value;}
    int close(){auto* file=value;value=nullptr;return file?fclose(file):0;}
};
struct DmaDelete { void operator()(uint8_t* p) const { heap_caps_free(p); } };
using DmaBuffer = std::unique_ptr<uint8_t, DmaDelete>;
inline DmaBuffer allocate_dma(size_t bytes) {
    return DmaBuffer(static_cast<uint8_t*>(heap_caps_malloc(bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)));
}
template<class T> class BoundedQueue {
    using Slot = std::optional<T>;
    struct SlotDelete {
        size_t count;
        void operator()(Slot* slots) const {
            for (size_t i = 0; i < count; ++i) slots[i].~Slot();
            heap_caps_free(slots);
        }
    };
    struct CostDelete { void operator()(size_t* costs) const { heap_caps_free(costs); } };

    mutable std::mutex mutex_;
    std::unique_ptr<Slot, SlotDelete> slots_;
    // Only the weighted scheduler mailbox needs this array. Fixed-cost
    // executors keep their original slot size and allocation count.
    std::unique_ptr<size_t[], CostDelete> costs_;
    const size_t capacity_, reserve_, byte_limit_;
    size_t bytes_ = 0, head_ = 0, count_ = 0;
    std::function<size_t(const T&)> weight_;
    std::condition_variable available_;
    bool closed_ = false;

    void insert(T&& item, size_t cost) {
        const auto index = (head_ + count_) % capacity_;
        slots_.get()[index].emplace(std::move(item));
        if (costs_) costs_[index] = cost;
        ++count_;
        bytes_ += cost;
    }

public:
    // The weight function must be pure. A producer computes it once before
    // locking, so a large frame cannot delay other producers or the consumer.
    explicit BoundedQueue(size_t capacity, size_t terminal_reserve = 8, size_t byte_limit = SIZE_MAX,
                          std::function<size_t(const T&)> weight = {},
                          uint32_t memory_caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)
        : slots_(nullptr, SlotDelete{capacity}), capacity_(capacity),
          reserve_(std::min(capacity, terminal_reserve)), byte_limit_(byte_limit), weight_(std::move(weight)) {
        if (!capacity || capacity > SIZE_MAX / sizeof(Slot)) return;
        if (weight_) {
            if (capacity > SIZE_MAX / sizeof(size_t)) return;
            costs_.reset(static_cast<size_t*>(heap_caps_malloc(capacity * sizeof(size_t), memory_caps)));
            if (!costs_) return;
        }
        auto* slots = static_cast<Slot*>(heap_caps_malloc(capacity * sizeof(Slot), memory_caps));
        if (!slots) { costs_.reset(); return; }
        for (size_t i = 0; i < capacity; ++i) new (slots + i) Slot();
        slots_.reset(slots);
    }
    bool ready() const { return bool(slots_); }
    bool push(T&& item, bool terminal = false) {
        if (!slots_) return false;
        const auto cost = weight_ ? weight_(item) : 1;
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_ || cost > byte_limit_ - bytes_ || count_ >= (terminal ? capacity_ : capacity_ - reserve_))
            return false;
        insert(std::move(item), cost);
        return true;
    }
    bool push_wait(T&& item) {
        if (!slots_ || reserve_ == capacity_) return false;
        const auto cost = weight_ ? weight_(item) : 1;
        // Reserve one quarter of a finite byte budget for other producers.
        const size_t limit = byte_limit_ == SIZE_MAX ? SIZE_MAX :
            (byte_limit_ / 4) * 3 + ((byte_limit_ % 4) * 3) / 4;
        if (cost > limit) return false;
        std::unique_lock<std::mutex> lock(mutex_);
        available_.wait(lock, [&] {
            return closed_ || (count_ < capacity_ - reserve_ && bytes_ <= limit - cost);
        });
        if (closed_) return false;
        insert(std::move(item), cost);
        return true;
    }
    // A turn that has spent its byte budget leaves the head in place.
    // Report its admission cost even when it must wait for the next turn.
    std::optional<T> pop(size_t budget = SIZE_MAX, size_t* charge = nullptr) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!count_) {
            if (charge) *charge = 0;
            return {};
        }
        const auto cost = costs_ ? costs_[head_] : 1;
        if (charge) *charge = cost;
        if (cost > budget) return {};
        auto& slot = slots_.get()[head_];
        auto item = std::move(slot);
        slot.reset();
        bytes_ -= cost;
        head_ = (head_ + 1) % capacity_;
        --count_;
        lock.unlock();
        available_.notify_all();
        return item;
    }
    size_t size() const { std::lock_guard<std::mutex> lock(mutex_); return count_; }
    void close() {
        { std::lock_guard<std::mutex> lock(mutex_); closed_ = true; }
        available_.notify_all();
    }
};
// Private C++ allocation exceptions never cross a task, C callback or host API.
// Emergency memory is released exactly once, for terminal/error and teardown
// work; a physical allocation fault latches fail-closed admission until restart.
enum class OptionalAllocationAdmission { admitted, abort_policy, unsupported, interrupt, fatal,
    missing_internal_reserve, missing_external_reserve, missing_task, same_owner, foreign_owner };
inline const char* optional_admission_name(OptionalAllocationAdmission reason)noexcept{
    switch(reason){
    case OptionalAllocationAdmission::admitted:return "admitted";
    case OptionalAllocationAdmission::abort_policy:return "abort_policy";
    case OptionalAllocationAdmission::unsupported:return "unsupported";
    case OptionalAllocationAdmission::interrupt:return "interrupt";
    case OptionalAllocationAdmission::fatal:return "fatal";
    case OptionalAllocationAdmission::missing_internal_reserve:return "missing_internal_reserve";
    case OptionalAllocationAdmission::missing_external_reserve:return "missing_external_reserve";
    case OptionalAllocationAdmission::missing_task:return "missing_task";
    case OptionalAllocationAdmission::same_owner:return "same_owner";
    case OptionalAllocationAdmission::foreign_owner:return "foreign_owner";
    }
    return "unknown";
}
class AllocationBoundary {
    static std::atomic<bool> failed_;
    static std::atomic<void*> internal_,external_;
    static std::atomic<void*> optional_owner_;
    static std::atomic<bool> optional_failed_;
    friend class OptionalAllocationScope;
    static OptionalAllocationAdmission begin_optional()noexcept;
    static bool optional_failed()noexcept;
    static void end_optional()noexcept;
public:
    static void notice(size_t,uint32_t,const char*)noexcept;
    static bool initialize()noexcept;
    static void release()noexcept;
    static void failed()noexcept;
    static bool is_failed()noexcept{return failed_.load();}
};
// Only wrap optional cache work, never normal dispatch. One task may hold the
// scope; interrupts and other tasks still trip the global failure boundary.
class OptionalAllocationScope {
    OptionalAllocationAdmission admission_;
public:
    OptionalAllocationScope()noexcept:admission_(AllocationBoundary::begin_optional()){}
    ~OptionalAllocationScope(){if(bool(*this))AllocationBoundary::end_optional();}
    OptionalAllocationAdmission admission()const noexcept{return admission_;}
    OptionalAllocationScope(const OptionalAllocationScope&)=delete;
    OptionalAllocationScope& operator=(const OptionalAllocationScope&)=delete;
    explicit operator bool()const noexcept{return admission_==OptionalAllocationAdmission::admitted;}
    bool failed()const noexcept{return bool(*this)&&AllocationBoundary::optional_failed();}
};
struct Diagnostic { uint64_t at; std::string operation, code, detail; };
class Diagnostics {
    std::array<Diagnostic, 64> ring_{};
    size_t next_ = 0, count_ = 0;
    std::mutex mutex_;
public:
    void record(std::string operation, const Status& status) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::string detail=status.message.substr(0,256),lower=detail;
        for(char& byte:lower)if(byte>='A'&&byte<='Z')byte+=32;
        if(lower.find("://")!=std::string::npos||lower.find("password")!=std::string::npos||
           lower.find("authorization:")!=std::string::npos||lower.find("token=")!=std::string::npos||
           lower.find("secret=")!=std::string::npos)detail="[sensitive diagnostic detail redacted]";
        for(char& byte:detail)if(static_cast<unsigned char>(byte)<32&&byte!='\n')byte=' ';
        ring_[next_] = {now_ms(), operation.substr(0, 64), status.code.substr(0, 64),
                       std::move(detail)};
        next_ = (next_ + 1) % ring_.size(); count_ = std::min(count_ + 1, ring_.size());
    }
    std::vector<Diagnostic> snapshot() {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Diagnostic> out; out.reserve(count_);
        for (size_t i = 0; i < count_; ++i) out.push_back(ring_[(next_ + ring_.size() - count_ + i) % ring_.size()]);
        return out;
    }
};
struct OperationId {
    uint32_t session = 0, request = 0;
    bool operator==(const OperationId& b) const { return session == b.session && request == b.request; }
};
class Operation {
    std::atomic<bool> terminal_{false};std::atomic<unsigned> phase_{0};
public:
    const OperationId id;
    const uint64_t deadline;
    explicit Operation(OperationId key, uint64_t until) : id(key), deadline(until) {}
    // A durable commit has a single cancellation linearization point. Once
    // phase 2 is entered, its exact publication result must be observed.
    bool cancel(){unsigned expected=0;return phase_.compare_exchange_strong(expected,1)||expected==1;}
    bool cancelled()const{return phase_.load()==1;}
    bool committing()const{return phase_.load()==2;}
    bool begin_commit(){if(expired()){cancel();return false;}unsigned expected=0;return phase_.compare_exchange_strong(expected,2);}
    bool finish_once() { bool expected = false; return terminal_.compare_exchange_strong(expected, true); }
    bool expired() const { return now_ms() >= deadline; }
};
} // namespace smoothie_control::platform
