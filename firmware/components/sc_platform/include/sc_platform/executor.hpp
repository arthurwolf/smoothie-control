#pragma once
#include "base.hpp"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
namespace smoothie_control::platform {
class Executor {
    struct Work {std::shared_ptr<Operation> operation;std::function<void()> call,allocation_failure;};
    static constexpr size_t kCapacity = 32;
    BoundedQueue<Work> queue_{kCapacity,0};
    std::atomic<TaskHandle_t> task_{nullptr};
    SemaphoreHandle_t stopped_=nullptr;
    std::atomic<size_t> pending_{0};
    std::atomic<bool> stopping_{false},finished_{true};
    std::mutex operations_mutex_;std::vector<std::weak_ptr<Operation>> operations_;
    static void entry(void*);
    enum class WorkerKind { task, capability_task, pthread };
    WorkerKind kind_ = WorkerKind::task;
    static void* pthread_entry(void*);
    bool submit_impl(std::shared_ptr<Operation>,std::function<void()>,std::function<void()>,bool optional);
public:
    ~Executor(){shutdown();}
    // external_stack: keep the stack in PSRAM (hardware builds with CONFIG_SC_EXTERNAL_WORKER_STACKS only). Only for workers that
    // never run flash or NVS writes: with the cache disabled during a flash write a PSRAM stack cannot be read.
    Status start(const char* name,unsigned stack=6144,unsigned priority=4,bool external_stack=false,bool as_pthread=false);
    bool submit(std::shared_ptr<Operation> operation,std::function<void()> work,std::function<void()> allocation_failure={});
    // Prebuild callable captures in a separate optional scope. This method
    // releases its registry-allocation scope before publishing to the worker.
    bool submit_optional(std::shared_ptr<Operation> operation,std::function<void()> work,std::function<void()> allocation_failure={});
    // Wait until admitted work has retired; never call from this executor itself.
    bool run_sync(std::shared_ptr<Operation> operation,std::function<void()> work);
    bool available()const{return task_&&!stopping_.load()&&pending_.load()<kCapacity;}
    void cancel(OperationId);
    void cancel_all();
    void request_stop();
    bool finished()const{return finished_.load();}
    void shutdown();
};
}
