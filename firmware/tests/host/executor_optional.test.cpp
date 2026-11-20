#include "sc_platform/executor.hpp"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <new>

using namespace smoothie_control::platform;
static std::atomic<bool> fail_next_new{false};
void *operator new(std::size_t count) {
    if(fail_next_new.exchange(false)) {
        AllocationBoundary::notice(count,MALLOC_CAP_INTERNAL,"optional executor test");
        throw std::bad_alloc();
    }
    if(auto *p=std::malloc(count?count:1))return p;
    throw std::bad_alloc();
}
void operator delete(void *p)noexcept {std::free(p);}
void operator delete(void *p,std::size_t)noexcept {std::free(p);}
static std::mutex mutex;
static std::condition_variable changed;
static bool notification_checked=false;
static void preempt_at_notification(TaskHandle_t task) {
    // The real Executor has published work. Force a worker-context observer
    // synchronously before the RTOS notify returns, modelling immediate preemption.
    std::thread preempt([task]{executor_double::current=task;OptionalAllocationScope scope;assert(scope);});
    preempt.join();
    {std::lock_guard<std::mutex> lock(mutex);notification_checked=true;}
    changed.notify_all();
}
int main() {
    host_task scheduler;executor_double::current=&scheduler;assert(AllocationBoundary::initialize());
    Executor worker;assert(worker.start("optional-test").ok());
    auto operation=std::make_shared<Operation>(OperationId{42,1},UINT64_MAX);
    std::atomic<unsigned> calls{0};
    std::function<void()> rejected=[&]{++calls;};
    fail_next_new=true;
    assert(!worker.submit_optional(operation,std::move(rejected)));
    assert(!fail_next_new && calls==0 && worker.available() && !AllocationBoundary::is_failed());
    // A failed registry allocation must leave foreground admission usable.
    assert(worker.run_sync(std::make_shared<Operation>(OperationId{42,2},UINT64_MAX),[&]{++calls;}));
    assert(calls==1);
    executor_double::before_notify=preempt_at_notification;
    assert(worker.submit_optional(std::make_shared<Operation>(OperationId{42,3},UINT64_MAX),[&]{
        {std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[]{return notification_checked;});}
        OptionalAllocationScope scope;assert(scope);
        {std::lock_guard<std::mutex> lock(mutex);++calls;}
        changed.notify_all();
    }));
    {std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return calls==2;});}
    executor_double::before_notify=nullptr;
    worker.request_stop();assert(!worker.submit_optional(operation,[]{}));
    worker.shutdown();executor_double::join();assert(!AllocationBoundary::is_failed());
    AllocationBoundary::release();executor_double::current=nullptr;
    std::cout<<"{\"type\":\"result\",\"suite\":\"executor_optional_admission\",\"status\":\"passed\"}\n";
}
