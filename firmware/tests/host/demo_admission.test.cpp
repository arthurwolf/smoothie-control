// Full authored package admission with an explicit live C++ allocation budget.
// The counter measures requested container bytes, not SDK/driver heap overhead.
#include <atomic>
#include <cstdlib>
#include <new>
#include <cstddef>
static std::atomic<size_t> live_bytes{0},peak_bytes{0};
struct alignas(std::max_align_t) AllocationHeader {size_t bytes;};
void* operator new(size_t bytes){
    auto* header=static_cast<AllocationHeader*>(std::malloc(sizeof(AllocationHeader)+bytes));
    if(!header)throw std::bad_alloc();header->bytes=bytes;
    const auto now=live_bytes.fetch_add(bytes)+bytes;auto peak=peak_bytes.load();
    while(peak<now&&!peak_bytes.compare_exchange_weak(peak,now)){}
    return header+1;
}
void operator delete(void* memory)noexcept{if(memory){auto* header=static_cast<AllocationHeader*>(memory)-1;live_bytes.fetch_sub(header->bytes);std::free(header);}}
void operator delete(void* memory,size_t)noexcept{::operator delete(memory);}
void* operator new[](size_t bytes){return ::operator new(bytes);}
void operator delete[](void* memory)noexcept{::operator delete(memory);}
void operator delete[](void* memory,size_t)noexcept{::operator delete(memory);}
#include <smoothie_control/core.hpp>
#include "internal.hpp"
#include "sc_platform/builtin_demo.hpp"
#include <deque>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
#define CHECK(c) do{if(!(c)){std::cerr<<"FAIL "<<__LINE__<<" " #c "\n";return 1;}}while(false)
int main(){
    const auto baseline=live_bytes.load();peak_bytes.store(baseline);
    size_t inspections=0;
    // Real authored YAML exercises the classification path under the same
    // allocation counter as complete package admission. Syntax diagnostics and
    // decoded-screen provenance remain covered by canonical conformance cases.
    const auto* home=builtin_file("home.yaml");CHECK(home);
    Bytes home_bytes(home->data,home->data+home->bytes);
    const auto parse_baseline=live_bytes.load();size_t plain_peak=0,located_peak=0;
    peak_bytes.store(parse_baseline);
    {auto parsed=read_restricted_yaml(home_bytes,Limits{},"home.yaml");CHECK(parsed.ok);plain_peak=peak_bytes.load()-parse_baseline;}
    CHECK(live_bytes.load()==parse_baseline);peak_bytes.store(parse_baseline);
    {auto parsed=detail::read_yaml_document(home_bytes,Limits{},"home.yaml");CHECK(parsed.ok);CHECK(!parsed.value.locations.empty());located_peak=peak_bytes.load()-parse_baseline;}
    CHECK(live_bytes.load()==parse_baseline);CHECK(plain_peak<located_peak);
    std::cout<<"YAML classification peak "<<plain_peak<<" bytes; provenance parse peak "<<located_peak<<" bytes\n";
    home_bytes.clear();home_bytes.shrink_to_fit();peak_bytes.store(baseline);
    {
    PackageConfig config;config.registry=&generated_component_registry();config.limits.max_pending_effects=64;config.limits.max_package_files=512;
    auto service=create_package_coordinator(config);CHECK(service.ok);
    const auto* manifest=builtin_file("package.yaml");CHECK(manifest);
    const RequestKey key{1,1};uint64_t at=1;bool activated=false;
    auto effects=service.value->dispatch({at++,PackageRecover{key,builtin_revision(),Bytes(manifest->data,manifest->data+manifest->bytes),true}});CHECK(effects.ok);
    std::deque<PackageEffect> pending;
    auto append=[&](std::vector<PackageEffect> batch){for(auto& effect:batch)pending.push_back(std::move(effect));};
    append(std::move(effects.value));
    while(!pending.empty()){
        auto effect=std::move(pending.front());pending.pop_front();
        if(auto* inspect=std::get_if<InspectFile>(&effect)){
            const auto* member=builtin_file(inspect->path.c_str());CHECK(member);++inspections;
            std::optional<Bytes> document;
            if(inspect->include_document_bytes)document=Bytes(member->data,member->data+member->bytes);
            auto next=service.value->dispatch({at++,FileInspected{key,inspect->path,member->bytes,member->sha256,std::move(document)}});CHECK(next.ok);append(std::move(next.value));
        }else if(auto* complete=std::get_if<ActivationCompleted>(&effect)){
            if(!complete->result.ok)std::cerr<<complete->result.error.code<<": "<<complete->result.error.message<<"\n";
            CHECK(complete->result.ok);CHECK(!activated);activated=true;
        }else CHECK(!std::holds_alternative<Publish>(effect));
        CHECK(peak_bytes.load()-baseline<8*1024*1024);
    }
    size_t members=0;builtin_files(members);CHECK(activated);CHECK(inspections==members-1);
    service.value->dispose();service.value.reset();
    }
    CHECK(live_bytes.load()==baseline);
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_demo_admission\",\"files\":"<<inspections<<",\"peak_cpp_bytes\":"<<peak_bytes.load()-baseline<<",\"status\":\"passed\"}\n";
}
