#include "sc_platform/screen_cache_delivery.hpp"
#include "sc_platform/base.hpp"
#include <cassert>
#include <stdexcept>
#include <thread>
using namespace smoothie_control;
using namespace smoothie_control::platform;

struct Screens final : ScreenPreparation {
    bool accept = false, fail_import = false, fail_export = false, fail_cache_allocation = false, fail_export_allocation = false;
    unsigned imported = 0, exported = 0;
    bool import_persistent_screen(const std::string& revision, const ContentPath& path, const Bytes& source,
                                  const std::string& engine, const Bytes& envelope) override {
        assert(revision == "revision" && path == "home.yaml" && source == Bytes({1, 2}) && engine == "engine");
        assert(envelope == Bytes({3}));
        ++imported;
        if (fail_cache_allocation) {
            auto* allocation = heap_caps_malloc(1, MALLOC_CAP_INTERNAL);
            if (!allocation) return false;
            heap_caps_free(allocation);
        }
        if (fail_import) throw std::runtime_error("import");
        return accept;
    }
    std::optional<Bytes> export_persistent_screen(const std::string&, const ContentPath&, const Bytes&,
                                                   const std::string&) override {
        ++exported;
        if (fail_export_allocation) assert(!heap_caps_malloc(1, MALLOC_CAP_INTERNAL));
        if (fail_export) throw std::runtime_error("export");
        return Bytes{4};
    }
};
void critical_failure_remains_fatal(const std::string& mode) {
    host_task owner; executor_double::current = &owner;
    assert(AllocationBoundary::initialize());
    if(mode=="publication"){
        Screens screens; Bytes source{1,2};
        auto runtime=[&]{return std::make_pair(static_cast<ScreenPreparation*>(&screens),uint64_t{1});};
        deliver_cached_screen(runtime,"revision","home.yaml",source,"engine",{},[]{},[](Bytes){
            host_fail_allocation=true;assert(!heap_caps_malloc(1,MALLOC_CAP_INTERNAL));
        });
    }else if(mode=="source-dispatch"){
        Screens screens; screens.accept=true; Bytes source{1,2};
        auto runtime=[&]{return std::make_pair(static_cast<ScreenPreparation*>(&screens),uint64_t{1});};
        host_fail_allocation=true;
        deliver_cached_screen(runtime,"revision","home.yaml",source,"engine",Bytes{3},
            []{assert(!heap_caps_malloc(1,MALLOC_CAP_INTERNAL));},[](Bytes){});
    }else{
        OptionalAllocationScope scope; assert(bool(scope)); host_fail_allocation=true;
        if(mode=="interrupt"){
            host_isr_context=true;assert(!heap_caps_malloc(1,MALLOC_CAP_INTERNAL));host_isr_context=false;
        }else{
            assert(mode=="other-task");host_task other;
            std::thread worker([&]{executor_double::current=&other;assert(!heap_caps_malloc(1,MALLOC_CAP_INTERNAL));executor_double::current=nullptr;});
            worker.join();
        }
        assert(AllocationBoundary::is_failed());
    }
    host_fail_allocation=false;assert(AllocationBoundary::is_failed());
    AllocationBoundary::release();executor_double::current=nullptr;
}
int main(int argc, char** argv) {
    if(argc==2 && std::string(argv[1])=="abort-config"){
        host_task task;executor_double::current=&task;assert(AllocationBoundary::initialize());
        {OptionalAllocationScope scope;assert(!scope);assert(scope.admission()==OptionalAllocationAdmission::abort_policy);}
        AllocationBoundary::release();executor_double::current=nullptr;return 0;
    }
    if(argc==2){critical_failure_remains_fatal(argv[1]);return 0;}
    host_task task; executor_double::current = &task;
    assert(AllocationBoundary::initialize());
    host_isr_context=true;
    {OptionalAllocationScope denied;assert(!denied&&denied.admission()==OptionalAllocationAdmission::interrupt);}
    host_isr_context=false;executor_double::current=nullptr;
    {OptionalAllocationScope denied;assert(!denied&&denied.admission()==OptionalAllocationAdmission::missing_task);}
    executor_double::current=&task;
    {
        OptionalAllocationScope owner; assert(owner);
        host_fail_allocation=true;assert(!heap_caps_malloc(1,MALLOC_CAP_INTERNAL));host_fail_allocation=false;
        assert(owner.failed());
        host_task other;
        std::thread competing([&]{
            executor_double::current=&other;
            OptionalAllocationScope denied;assert(!denied);assert(denied.admission()==OptionalAllocationAdmission::foreign_owner);
            assert(!owner.failed()); // Failure state belongs to the acquiring task.
            executor_double::current=nullptr;
        });
        competing.join();assert(owner.failed());assert(!AllocationBoundary::is_failed());
    }
    {OptionalAllocationScope reused;assert(reused && !reused.failed());}
    try {
        OptionalAllocationScope first; assert(bool(first));
        OptionalAllocationScope nested; assert(!nested);assert(nested.admission()==OptionalAllocationAdmission::same_owner);
        throw std::runtime_error("unwind");
    } catch (const std::runtime_error&) {}
    { OptionalAllocationScope after_unwind; assert(bool(after_unwind)); }
    Screens screens;
    Bytes source{1, 2};
    unsigned deliveries = 0, writes = 0;
    ScreenPreparation* current = &screens;
    uint64_t generation = 1;
    auto runtime = [&] { return std::make_pair(current, generation); };
    auto dispatch = [&] { ++deliveries; };
    auto write = [&](Bytes bytes) { assert(bytes == Bytes({4})); ++writes; };
    deliver_cached_screen(runtime, "revision", "home.yaml", source, "engine", Bytes{3}, dispatch, write);
    assert(deliveries == 1 && screens.imported == 1 && screens.exported == 1 && writes == 1);
    screens.accept = true;
    deliver_cached_screen(runtime, "revision", "home.yaml", source, "engine", Bytes{3}, dispatch, write);
    assert(deliveries == 2 && screens.imported == 2 && screens.exported == 1 && writes == 1);
    screens.fail_import = true;
    screens.fail_export = true;
    deliver_cached_screen(runtime, "revision", "home.yaml", source, "engine", Bytes{3}, dispatch, write);
    assert(deliveries == 3 && writes == 1);
    screens.fail_export = false;
    deliver_cached_screen(runtime, "revision", "home.yaml", source, "engine", {}, dispatch,
                          [&](Bytes) { throw std::runtime_error("queue"); });
    assert(deliveries == 4);
    const auto exports = screens.exported;
    deliver_cached_screen(runtime, "revision", "home.yaml", source, "engine", {}, [&] { current = nullptr; }, write);
    assert(screens.exported == exports && writes == 1);
    current = &screens;
    deliver_cached_screen(runtime, "revision", "home.yaml", source, "engine", {}, [&] { ++generation; }, write);
    assert(screens.exported == exports && writes == 1);
    screens.fail_import = false; screens.fail_cache_allocation = true;
    host_fail_allocation = true;
    deliver_cached_screen(runtime, "revision", "home.yaml", source, "engine", Bytes{3}, dispatch, write);
    host_fail_allocation = false;
    assert(deliveries == 5);
    assert(writes == 1);
    assert(!AllocationBoundary::is_failed());
    screens.fail_cache_allocation = false; screens.fail_export_allocation = true;
    host_fail_allocation = true;
    deliver_cached_screen(runtime, "revision", "home.yaml", source, "engine", {}, dispatch, write);
    host_fail_allocation = false;
    assert(deliveries == 6 && writes == 1);
    assert(!AllocationBoundary::is_failed());
    AllocationBoundary::release();
    {OptionalAllocationScope denied;assert(!denied&&denied.admission()==OptionalAllocationAdmission::missing_internal_reserve);}
    executor_double::current = nullptr;
}
