// These tests execute production primitives. Only time, capability allocation
// and task delay are substituted; they do not claim ESP-IDF or device coverage.
#include "sc_platform/base.hpp"
#include <future>
#include <iostream>
#include <thread>
#include <limits>
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)

void queue_reserves_terminal_capacity_and_bytes(){
    BoundedQueue<std::string> queue(4,1,12,[](const auto& item){return item.size();});
    CHECK(queue.ready());CHECK(queue.push("aaaa"));CHECK(queue.push("bbbb"));CHECK(queue.push("cc"));
    CHECK(!queue.push("d"));CHECK(!queue.push("xxx",true));CHECK(queue.push("dd",true));
    CHECK(!queue.push("e",true));CHECK(queue.size()==4);
    CHECK(*queue.pop()=="aaaa");CHECK(*queue.pop()=="bbbb");CHECK(*queue.pop()=="cc");CHECK(*queue.pop()=="dd");CHECK(!queue.pop());
    CHECK(queue.push("new"));CHECK(*queue.pop()=="new");
}
void queue_releases_moved_resources_and_wakes_producers(){
    auto count=host_live_allocations.load();
    {BoundedQueue<std::unique_ptr<int>> queue(3,1);
     auto value=std::make_unique<int>(42);CHECK(queue.push(std::move(value)));CHECK(!value);
     auto result=queue.pop();CHECK(result&&**result==42);queue.close();CHECK(!queue.push(std::make_unique<int>(9)));}
    CHECK(host_live_allocations.load()==count);
    BoundedQueue<int> queue(2,1);CHECK(queue.push(1));
    std::promise<void> entered;auto producer=std::async(std::launch::async,[&]{entered.set_value();return queue.push_wait(2);});
    entered.get_future().wait();CHECK(*queue.pop()==1);CHECK(producer.get());CHECK(*queue.pop()==2);
    CHECK(queue.push(3));
    auto stopped=std::async(std::launch::async,[&]{return queue.push_wait(4);});queue.close();CHECK(!stopped.get());CHECK(*queue.pop()==3);
    BoundedQueue<std::string> bytes(8,1,8,[](const auto& item){return item.size();});CHECK(!bytes.push_wait("1234567"));
}
void queue_allocation_failure_and_empty_capacity_are_explicit(){
    host_fail_allocation=true;{BoundedQueue<int> queue(4,1);CHECK(!queue.ready());CHECK(!queue.push(1));CHECK(!queue.push_wait(1));CHECK(!queue.pop());}host_fail_allocation=false;
    BoundedQueue<int> empty(0);CHECK(!empty.ready());CHECK(!empty.push(1));
}
void operation_cancel_commit_and_terminal_are_exclusive(){
    host_time_us=1000000;
    Operation cancelled({7,9},2000);CHECK(cancelled.cancel());CHECK(cancelled.cancel());CHECK(!cancelled.begin_commit());CHECK(cancelled.cancelled());
    Operation committed({7,10},2000);CHECK(committed.begin_commit());CHECK(!committed.cancel());CHECK(!committed.begin_commit());CHECK(committed.committing());CHECK(committed.finish_once());CHECK(!committed.finish_once());
    Operation expired({8,10},1000);CHECK(expired.expired());CHECK(!expired.begin_commit());CHECK(expired.cancelled());
    for(unsigned iteration=0;iteration<200;++iteration){Operation operation({9,iteration},2000);bool cancel=false,commit=false;
        std::atomic<bool> start{false};std::thread first([&]{while(!start.load()){}cancel=operation.cancel();});
        std::thread second([&]{while(!start.load()){}commit=operation.begin_commit();});start=true;first.join();second.join();
        CHECK(cancel!=commit);CHECK(operation.cancelled()!=operation.committing());}
}
void clock_clamps_and_diagnostics_preserve_bounded_recent_order(){
    host_time_us=-1;CHECK(now_ms()==0);host_time_us=1234567;CHECK(now_ms()==1234);
    host_time_us=std::numeric_limits<int64_t>::max();CHECK(now_ms()==9007199254740991ULL);
    Diagnostics diagnostics;for(unsigned i=0;i<70;++i)diagnostics.record("operation",{std::to_string(i),"safe"});
    auto entries=diagnostics.snapshot();CHECK(entries.size()==64);CHECK(entries.front().code=="6");CHECK(entries.back().code=="69");
    for(const auto* secret:{"https://user:pass@example.test","Password private","AUTHORIZATION: Bearer private","token=private","secret=private"}){
        diagnostics.record("network",{"io_error",secret});CHECK(diagnostics.snapshot().back().detail.find("private")==std::string::npos);}
    diagnostics.record(std::string(100,'x'),{std::string(100,'x'),std::string(400,'a')});auto last=diagnostics.snapshot().back();CHECK(last.operation.size()==64);CHECK(last.code.size()==64);CHECK(last.detail.size()==256);
}
void allocation_fault_latches_and_releases_reserves_once(){
    CHECK(host_live_allocations.load()==0);CHECK(AllocationBoundary::initialize());CHECK(host_live_allocations.load()==2);
    host_fail_allocation=true;CHECK(!heap_caps_malloc(1,MALLOC_CAP_INTERNAL));CHECK(AllocationBoundary::is_failed());
    AllocationBoundary::failed();CHECK(host_live_allocations.load()==0);AllocationBoundary::release();CHECK(host_live_allocations.load()==0);CHECK(!AllocationBoundary::initialize());host_fail_allocation=false;
}
int main(){queue_reserves_terminal_capacity_and_bytes();queue_releases_moved_resources_and_wakes_producers();queue_allocation_failure_and_empty_capacity_are_explicit();operation_cancel_commit_and_terminal_are_exclusive();clock_clamps_and_diagnostics_preserve_bounded_recent_order();allocation_fault_latches_and_releases_reserves_once();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_host_primitives\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
