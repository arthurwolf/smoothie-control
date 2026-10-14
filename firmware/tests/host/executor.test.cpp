#include "sc_platform/executor.hpp"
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
int main(){startup_failures_can_retry();bounded_drain_and_no_restart();admission_races_stop_without_losing_work();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_executor\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
