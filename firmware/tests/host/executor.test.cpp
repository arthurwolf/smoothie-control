#include "sc_platform/executor.hpp"
#include <deque>
#include <iostream>
#include <thread>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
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
int main(){synchronous_handoff_completes_or_rejects_without_stranding_caller();startup_failures_can_retry();bounded_drain_and_no_restart();admission_races_stop_without_losing_work();synchronous_handoff_rejects_full_queue_and_wakes_on_shutdown();synchronous_handoff_shutdown_race_never_runs_cancelled_work();synchronous_handoff_discards_result_cancelled_during_work();synchronous_handoff_reports_allocation_failure();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_executor\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
