#pragma once
#include "base.hpp"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
namespace smoothie_control::platform {
class Executor {
    struct Work {std::shared_ptr<Operation> operation;std::function<void()> call,allocation_failure;};
    BoundedQueue<Work> queue_{32,0};
    TaskHandle_t task_=nullptr;SemaphoreHandle_t stopped_=nullptr;
    std::atomic<size_t> pending_{0};
    std::atomic<bool> stopping_{false},finished_{true};
    std::mutex operations_mutex_;std::vector<std::weak_ptr<Operation>> operations_;
    static void entry(void*);
public:
    ~Executor(){shutdown();}
    Status start(const char* name,unsigned stack=6144,unsigned priority=4);
    bool submit(std::shared_ptr<Operation> operation,std::function<void()> work,std::function<void()> allocation_failure={});
    bool available()const{return task_&&!stopping_.load()&&pending_.load()<32;}
    void cancel(OperationId);
    void cancel_all();
    void request_stop();
    bool finished()const{return finished_.load();}
    void shutdown();
};
}
