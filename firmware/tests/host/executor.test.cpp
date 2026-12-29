#include "sc_platform/executor.hpp"
#include "sc_platform/executor_backlog.hpp"
#include <freertos/idf_additions.h>
#include <chrono>
#include <string_view>
#include <deque>
#include <iostream>
#include <thread>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
void capability_task_is_deleted_once_by_owner() {
    Executor worker;
    const auto before = executor_double::capability_deletions;
    executor_double::fail_task = true;
    CHECK(!worker.start("external", 8192, 4, true).ok());
    executor_double::fail_task = false;
    CHECK(worker.start("external", 8192, 4, true).ok());
    worker.shutdown();
    worker.shutdown();
    CHECK(executor_double::capability_deletions == before + 1);
    CHECK(executor_double::last_deleted == executor_double::tasks.front().get());
    executor_double::join();
}
void stop_notifies_the_worker_only_once() {
    Executor executor;
    CHECK(executor.start("test-only").ok());
    static unsigned notifications = 0;
    executor_double::before_notify = [](TaskHandle_t) { ++notifications; };
    executor.request_stop();
    executor_double::tasks.front()->thread.join();  // retired, keep the test handle for diagnostics
    executor.request_stop();
    executor.shutdown();
    executor_double::before_notify = nullptr;
    executor_double::join();
    CHECK(notifications == 1);
    CHECK(executor.finished());
}
void bounded_drain_and_no_restart(){
    Executor executor;CHECK(executor.start("test-only").ok());
    CHECK(!executor.submit(nullptr,[]{}));
    std::mutex mutex;std::condition_variable changed;bool started=false,release=false;std::atomic<unsigned> calls=0;
    std::vector<std::shared_ptr<Operation>> operations;
    for(unsigned i=0;i<32;++i)operations.push_back(std::make_shared<Operation>(OperationId{1,i+1},UINT64_MAX));
    CHECK(executor.submit(operations[0],[&]{std::unique_lock<std::mutex> lock(mutex);started=true;changed.notify_all();changed.wait(lock,[&]{return release;});++calls;}));
    {std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return started;});}
    for(unsigned i=1;i<32;++i)CHECK(executor.submit(operations[i],[&]{++calls;}));
    CHECK(!executor.submit(std::make_shared<Operation>(OperationId{1,33},UINT64_MAX),[]{}));
    Executor::Work waiting{std::make_shared<Operation>(OperationId{1,34}, UINT64_MAX), [] {}, [] {}};
    CHECK(!executor.try_submit(waiting));
    CHECK(waiting.operation && waiting.call && waiting.allocation_failure);
    executor.request_stop();CHECK(!executor.available());
    CHECK(!executor.submit(operations[0],[]{}));
    for(const auto& op:operations)CHECK(op->cancelled());
    {std::lock_guard<std::mutex> lock(mutex);release=true;changed.notify_all();}
    executor.shutdown();CHECK(calls==32);CHECK(executor.finished());
    CHECK(executor.start("test-only").code=="executor_stopped");executor.shutdown();executor_double::join();
}
void startup_failures_can_retry(){
    Executor executor;executor_double::fail_semaphore=true;CHECK(!executor.start("test-only").ok());CHECK(executor.finished());
    executor_double::fail_semaphore=false;executor_double::fail_task=true;CHECK(!executor.start("test-only").ok());CHECK(executor.finished());
    executor_double::fail_task=false;CHECK(executor.start("test-only").ok());executor.shutdown();executor_double::join();
}
void admission_races_stop_without_losing_work(){
    for(unsigned attempt=0;attempt<100;++attempt){
        Executor executor;CHECK(executor.start("test-only").ok());std::atomic<bool> go=false;std::atomic<unsigned> accepted=0,calls=0;
        std::thread producer([&]{while(!go.load())std::this_thread::yield();for(unsigned i=0;i<20;++i){auto op=std::make_shared<Operation>(OperationId{2,i+1},UINT64_MAX);if(executor.submit(op,[&]{++calls;}))++accepted;}});
        go=true;executor.request_stop();producer.join();executor.shutdown();CHECK(calls==accepted);executor_double::join();
    }
}
void synchronous_handoff_completes_or_rejects_without_stranding_caller(){
    Executor executor;CHECK(executor.start("test-only").ok());
    auto operation=std::make_shared<Operation>(OperationId{8,1},UINT64_MAX);
    std::atomic<int> value=0;
    CHECK(executor.run_sync(operation,[&]{value=7;}));CHECK(value==7);
    auto cancelled=std::make_shared<Operation>(OperationId{8,3},UINT64_MAX);CHECK(cancelled->cancel());
    const bool ran_cancelled=executor.run_sync(cancelled,[&]{value=8;});
    if(ran_cancelled){executor.shutdown();executor_double::join();CHECK(!ran_cancelled);return;}
    CHECK(!ran_cancelled);CHECK(value==7);
    bool nested_result=true;
    CHECK(executor.run_sync(std::make_shared<Operation>(OperationId{8,4},UINT64_MAX),[&]{
        nested_result=executor.run_sync(std::make_shared<Operation>(OperationId{8,5},UINT64_MAX),[&]{value=10;});
    }));
    CHECK(!nested_result);CHECK(value==7);
    executor.request_stop();
    CHECK(!executor.run_sync(std::make_shared<Operation>(OperationId{8,2},UINT64_MAX),[&]{value=9;}));
    CHECK(value==7);executor.shutdown();executor_double::join();
}
void synchronous_handoff_rejects_full_queue_and_wakes_on_shutdown(){
    Executor executor;CHECK(executor.start("test-only").ok());
    std::mutex mutex;std::condition_variable changed;bool started=false,release=false;
    auto active=std::make_shared<Operation>(OperationId{9,1},UINT64_MAX);
    const bool admitted=executor.submit(active,[&]{std::unique_lock<std::mutex> lock(mutex);started=true;changed.notify_all();changed.wait(lock,[&]{return release;});});
    CHECK(admitted);{std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return started;});}
    bool queued=true;std::vector<std::shared_ptr<Operation>> operations;
    for(unsigned i=0;i<31;++i){auto op=std::make_shared<Operation>(OperationId{10,i+1},UINT64_MAX);operations.push_back(op);queued=executor.submit(op,[]{})&&queued;}
    std::atomic<bool> executed=false;
    const bool full_accepted=executor.run_sync(std::make_shared<Operation>(OperationId{11,1},UINT64_MAX),[&]{executed=true;});
    executor.request_stop();
    {std::lock_guard<std::mutex> lock(mutex);release=true;changed.notify_all();}
    executor.shutdown();executor_double::join();
    CHECK(queued);CHECK(!full_accepted);CHECK(!executed);CHECK(executor.finished());
}
void synchronous_handoff_shutdown_race_never_runs_cancelled_work(){
    for(unsigned attempt=0;attempt<20;++attempt){
        Executor executor;CHECK(executor.start("test-only").ok());
        std::mutex mutex;std::condition_variable changed;bool started=false,release=false;
        auto active=std::make_shared<Operation>(OperationId{13,1},UINT64_MAX);
        const bool admitted=executor.submit(active,[&]{std::unique_lock<std::mutex> lock(mutex);started=true;changed.notify_all();changed.wait(lock,[&]{return release;});});
        CHECK(admitted);{std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return started;});}
        auto pending=std::make_shared<Operation>(OperationId{13,2},UINT64_MAX);
        std::atomic<bool> calling=false,executed=false,result=true;
        std::thread caller([&]{calling=true;result=executor.run_sync(pending,[&]{executed=true;});});
        while(!calling.load())std::this_thread::yield();
        pending->cancel();executor.request_stop();
        {std::lock_guard<std::mutex> lock(mutex);release=true;changed.notify_all();}
        caller.join();executor.shutdown();executor_double::join();
        CHECK(!result);CHECK(!executed);CHECK(executor.finished());
    }
}
void synchronous_handoff_discards_result_cancelled_during_work(){
    Executor executor;CHECK(executor.start("test-only").ok());
    std::mutex mutex;std::condition_variable changed;bool started=false,release=false;
    auto operation=std::make_shared<Operation>(OperationId{14,1},UINT64_MAX);
    bool result=true;
    std::thread caller([&]{result=executor.run_sync(operation,[&]{std::unique_lock<std::mutex> lock(mutex);started=true;changed.notify_all();changed.wait(lock,[&]{return release;});});});
    {std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return started;});}
    operation->cancel();
    {std::lock_guard<std::mutex> lock(mutex);release=true;changed.notify_all();}
    caller.join();executor.shutdown();executor_double::join();CHECK(!result);
}
void synchronous_handoff_reports_allocation_failure(){
    Executor executor;CHECK(executor.start("test-only").ok());
    auto operation=std::make_shared<Operation>(OperationId{12,1},UINT64_MAX);
    const bool success=executor.run_sync(operation,[]{throw std::bad_alloc();});
    executor.shutdown();executor_double::join();
    CHECK(!success);CHECK(operation->cancelled());CHECK(AllocationBoundary::is_failed());
}
void deferred_storage_owns_captures_until_admitted() {
    Executor executor;
    CHECK(executor.start("backlog").ok());
    ExecutorBacklog backlog(2);
    auto first = std::make_shared<Operation>(OperationId{30, 1}, UINT64_MAX);
    auto second = std::make_shared<Operation>(OperationId{30, 2}, UINT64_MAX);
    auto payload = std::make_shared<int>(17);
    std::atomic<unsigned> calls{0};
    std::atomic<bool> observed{false};
    CHECK(backlog.push({first, [payload, &calls, &observed] {
        observed = payload.use_count() == 2 && *payload == 17;
        ++calls;
    }, {}}));
    CHECK(backlog.push({second, [&] { ++calls; }, {}}));
    CHECK(!backlog.push({second, [] {}, {}}));
    CHECK(backlog.size() == 2);
    backlog.admit(executor, 1);
    CHECK(backlog.size() == 1);
    backlog.cancel(second->id);
    CHECK(second->cancelled());
    CHECK(!first->cancelled());
    backlog.close();
    CHECK(!backlog.push({first, [] {}, {}}));
    backlog.admit(executor, 8);
    CHECK(backlog.empty());
    executor.shutdown();
    executor_double::join();
    CHECK(calls == 2 && observed);
    CHECK(payload.use_count() == 1);
}

void deferred_storage_handles_parallel_publishers() {
    Executor executor;
    CHECK(executor.start("producers").ok());
    ExecutorBacklog backlog(256);
    std::atomic<unsigned> calls{0}, accepted{0};
    auto publish = [&](unsigned session) {
        for (unsigned i = 0; i < 128; ++i) {
            auto operation = std::make_shared<Operation>(OperationId{session, i}, UINT64_MAX);
            if (backlog.push({operation, [&] { ++calls; }, {}})) ++accepted;
        }
    };
    std::thread compiler(publish, 31);
    publish(32);
    backlog.admit(executor, 8);
    compiler.join();
    CHECK(accepted == 256);
    while (!backlog.empty()) {
        backlog.admit(executor, 8);
        std::this_thread::yield();
    }
    executor.shutdown();
    executor_double::join();
    CHECK(calls == accepted);
}

void completed_handles_do_not_consume_slots() {
    Executor executor;
    CHECK(executor.start("retire").ok());
    unsigned calls = 0;
    std::vector<std::shared_ptr<Operation>> retained;
    for (unsigned i = 1; i <= 96; ++i) {
        retained.push_back(std::make_shared<Operation>(OperationId{22, i}, UINT64_MAX));
        CHECK(executor.run_sync(retained.back(), [&] { ++calls; }));
    }
    // A further job ensures the 96th callback has retired before cancellation.
    auto next = std::make_shared<Operation>(OperationId{22, 97}, UINT64_MAX);
    Executor::Work pending{next, [&] { ++calls; }, [] {}};
    CHECK(executor.try_submit(pending));
    CHECK(!pending.operation);
    CHECK(executor.run_sync(next, [&] { ++calls; }));
    executor.cancel_all();
    executor.shutdown();
    executor_double::join();
    CHECK(calls == 98);
    for (const auto& operation : retained) CHECK(!operation->cancelled());
}
// Keep the previous 100 ms idle window as a regression case for workers
// parked until submission or stop. The long run remains opt-in.
void idle_shutdown_stress(unsigned rounds) {
    using namespace std::chrono;
    for (unsigned round = 0; round < rounds; ++round) {
        Executor executor;
        CHECK(executor.start("idle-race").ok());
        std::atomic<unsigned> calls{0};
        unsigned accepted = 0;
        const auto wake = steady_clock::now() + milliseconds(100);
        std::thread producer([&] {
            std::this_thread::sleep_until(wake + microseconds(int(round % 41) * 50 - 1000));
            for (unsigned i = 1; i <= 32; ++i) {
                auto operation = std::make_shared<Operation>(OperationId{round + 1, i}, UINT64_MAX);
                if (executor.submit(operation, [&] { ++calls; })) ++accepted;
            }
        });
        std::this_thread::sleep_until(wake + microseconds(int(round % 17) * 100 - 800));
        executor.cancel_all();
        executor.request_stop();
        producer.join();
        executor.shutdown();
        executor_double::join();
        CHECK(calls == accepted);
        CHECK(executor.finished());
        CHECK(!executor.available());
        if ((round + 1) % 500 == 0)
            std::cout << R"({"type":"progress","rounds":)" << round + 1 << "}" << std::endl;
    }
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--idle-stress") idle_shutdown_stress(18000);
    else if (argc != 1) return 64;
    capability_task_is_deleted_once_by_owner();
    stop_notifies_the_worker_only_once();
    CHECK(executor_double::capability_deletions == 1);
    synchronous_handoff_completes_or_rejects_without_stranding_caller();
    deferred_storage_owns_captures_until_admitted();
    deferred_storage_handles_parallel_publishers();
    completed_handles_do_not_consume_slots();
    startup_failures_can_retry();
    bounded_drain_and_no_restart();
    admission_races_stop_without_losing_work();
    synchronous_handoff_rejects_full_queue_and_wakes_on_shutdown();
    synchronous_handoff_shutdown_race_never_runs_cancelled_work();
    synchronous_handoff_discards_result_cancelled_during_work();
    synchronous_handoff_reports_allocation_failure();
    std::cout << R"({"type":"result","suite":"firmware_executor","checks":)" << checks << R"(,"status":"passed"})" << std::endl;
}
