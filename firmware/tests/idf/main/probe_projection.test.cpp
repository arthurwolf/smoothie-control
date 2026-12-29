// QEMU-only exercise of the production canvas geometry. Time excludes
// layout, painting, input routing, transport and panel scan-out.
#include "../../../../native/core/src/probe_preview.hpp"
#include <sc_platform/probe_preference_owner.hpp>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <unity.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

TEST_CASE("probe preferences require a fresh tool after each connection","[platform][probe]"){
    using namespace smoothie_control;
    platform::ProbePreferenceOwner owner;
    MachineSnapshot s;
    s.session_id=1;
    s.connection_state=MachineSnapshot::ConnectionState::connected;
    s.interface_profile.status="ready";
    s.interface_profile.probe=true;
    s.tool=Measurement{4.0,"",9,Measurement::Validity::known};
    TEST_ASSERT_FALSE(owner.observe(s,10).has_value());
    s.tool->observed_at=11;
    TEST_ASSERT_EQUAL_UINT32(4,owner.observe(s,11).value_or(99));
    s.connection_state=MachineSnapshot::ConnectionState::disconnected;
    TEST_ASSERT_FALSE(owner.observe(s,12).has_value());
    s.connection_state=MachineSnapshot::ConnectionState::connected;
    TEST_ASSERT_FALSE(owner.observe(s,13).has_value());
    s.tool->observed_at=14;
    TEST_ASSERT_EQUAL_UINT32(4,owner.observe(s,14).value_or(99));
    ++s.session_id;
    TEST_ASSERT_FALSE(owner.observe(s,15).has_value());
    s.tool->observed_at=17;
    TEST_ASSERT_FALSE(owner.observe(s,16).has_value());
    s.tool->value=2.5;
    TEST_ASSERT_FALSE(owner.observe(s,17).has_value());
    s.tool->value=2;
    TEST_ASSERT_EQUAL_UINT32(2,owner.observe(s,18).value_or(99));
    s.tool->validity=Measurement::Validity::stale;
    TEST_ASSERT_FALSE(owner.observe(s,19).has_value());
}

TEST_CASE("probe projection bounds live geometry for every routine","[platform][probe]"){
    using namespace smoothie_control;
    using namespace smoothie_control::detail;
    uint32_t peak=0;
    int64_t worst=0,total=0;
    std::array<int64_t,3*std::size(probe::catalogue)> timings{};
    unsigned frames=0;
    probe::Dimensions d;
    d.holes=24;d.grid=7;
    for(const auto& item:probe::catalogue){
        const unsigned count=probe::expected_contacts(item.routine,d);
        TEST_ASSERT_GREATER_THAN_UINT(0,count);
        Object draft{{"p_surface_map_grid",7},{"p_bolt_circle_bolts",24}};
        ProbeProgress s;
        s.routine=item.key;s.position={0,0,2};s.destination={0,0,-1};
        s.contacts.reserve(count*6);
        for(unsigned n=0;n<=count;n++){
            if(n){
                const unsigned k=n-1;
                const double x=double(k%7),y=double(k/7);
                s.contacts.insert(s.contacts.end(),{x,y,0.,0.,0.,-1.});
            }
            if(n&&n!=count&&n!=count/2)continue;
            s.verified=n==count;
            const auto before=heap_caps_get_free_size(MALLOC_CAP_8BIT);
            const auto start=esp_timer_get_time();
            const auto picture=probe_preview::observed(item,draft,s);
            const auto elapsed=esp_timer_get_time()-start;
            const auto after=heap_caps_get_free_size(MALLOC_CAP_8BIT);
            if(before>after)peak=std::max(peak,uint32_t(before-after));
            const auto& layers=std::get<Object>(picture.data);
            if(item.group=="setter"){
                TEST_ASSERT_EQUAL_UINT(0,layers.count("tip"));
                TEST_ASSERT_EQUAL_UINT(1,layers.count("faces"));
                TEST_ASSERT_GREATER_OR_EQUAL_UINT(24,std::get<Array>(layers.at("faces").data).size());
                TEST_ASSERT_GREATER_OR_EQUAL_UINT(40,std::get<Array>(layers.at("edges").data).size());
            }else{
                TEST_ASSERT_TRUE(layers.count("tip")==1);
            }
            if(item.routine==probe::Routine::surface_map&&n==49){
                TEST_ASSERT_EQUAL_UINT(49,std::get<Array>(layers.at("heights").data).size());
                TEST_ASSERT_EQUAL_UINT(84*4,std::get<Array>(layers.at("edges").data).size());
            }
            if(n)TEST_ASSERT_EQUAL_UINT(2*n,std::get<Array>(layers.at("contacts").data).size());
            auto next=s;
            next.review="Updated readback";
            next.stage="Result";
            TEST_ASSERT_TRUE(probe_preview::same_geometry(s,next));
            next.position[0]+=0.01;
            TEST_ASSERT_FALSE(probe_preview::same_geometry(s,next));
            next.position=s.position;
            next.verified=!s.verified;
            TEST_ASSERT_FALSE(probe_preview::same_geometry(s,next));
            timings.at(frames)=elapsed;
            worst=std::max(worst,elapsed);total+=elapsed;frames++;
        }
    }
    std::sort(timings.begin(),timings.begin()+frames);
    const auto p95=timings[(frames*95+99)/100-1];
    std::printf("SC_PROBE_PROJECTION frames=%u mean_us=%u worst_us=%u max_live_bytes=%u p95_us=%u\n",
                frames,unsigned(total/frames),unsigned(worst),unsigned(peak),unsigned(p95));
    // Exercise repeated construction and disposal, including cancellation
    // halfway through a pattern. Compare after destruction, not at peak.
    const auto* pattern=probe::find("bolt_circle");
    TEST_ASSERT_NOT_NULL(pattern);
    const auto once=[&](unsigned count){
        ProbeProgress s;
        s.routine=pattern->key;s.position={0,0,2};s.destination={0,0,-1};
        s.contacts.reserve(count*6);
        for(unsigned n=0;n<count;n++){
            const double x=double(n/4)*4,y=double(n%4);
            s.contacts.insert(s.contacts.end(),{x,y,0.,0.,0.,-1.});
        }
        s.verified=count==96;
        const auto frame=probe_preview::observed(*pattern,Object{{"p_bolt_circle_bolts",24}},s);
        const auto& layers=std::get<Object>(frame.data);
        return std::get<Array>(layers.at("contacts").data).size()==count*2;
    };
    TEST_ASSERT_TRUE(once(96));
    TEST_ASSERT_TRUE(once(48));
    const auto start_heap=heap_caps_get_free_size(MALLOC_CAP_8BIT);
    const auto start=esp_timer_get_time();
    for(unsigned i=0;i<100;i++)TEST_ASSERT_TRUE(once(i%2?48:96));
    const auto duration=esp_timer_get_time()-start;
    const auto end_heap=heap_caps_get_free_size(MALLOC_CAP_8BIT);
    std::printf("SC_PROBE_DISPOSAL frames=100 elapsed_us=%u heap_before=%u heap_after=%u stack_remaining=%u\n",
                unsigned(duration),unsigned(start_heap),unsigned(end_heap),unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(start_heap,end_heap);
}

TEST_CASE("probe travel retains the measured map during withdrawal","[platform][probe]"){
    using namespace smoothie_control;
    using namespace smoothie_control::detail;
    const auto* map=probe::find("surface_map");
    TEST_ASSERT_NOT_NULL(map);
    ProbeProgress state;
    state.routine=map->key;
    state.stage="Withdraw";
    state.leg_start={30,30,0};
    state.destination={30,30,10};
    state.position=state.leg_start;
    state.contacts.reserve(49*6);
    for(unsigned i=0;i<49;i++){
        const double x=5.*(i/7%2?6-i%7:i%7),y=5.*(i/7);
        state.contacts.insert(state.contacts.end(),{x,y,.001*(x-y),0.,0.,-1.});
    }
    const Object draft{{"p_surface_map_grid",7}};
    probe_preview::View view;
    Object screen;
    screen.emplace("preview",probe_preview::observed(*map,draft,state,&view));
    TEST_ASSERT_TRUE(view.scale>0);
    std::array<unsigned,100> full{},overlay{};
    const auto baseline=heap_caps_get_free_size(MALLOC_CAP_8BIT);
    for(unsigned i=0;i<full.size();i++){
        state.position[2]=.1*(i+1);
        const auto initial=esp_timer_get_time();
        const bool changed=probe_preview::update_travel(screen,view,state);
        const auto updated=esp_timer_get_time();
        const auto expected=probe_preview::observed(*map,draft,state);
        const auto projected=esp_timer_get_time();
        overlay[i]=unsigned(updated-initial);
        full[i]=unsigned(projected-updated);
        TEST_ASSERT_TRUE(changed);
        TEST_ASSERT_TRUE(screen.at("preview")==expected);
    }
    const auto after=heap_caps_get_free_size(MALLOC_CAP_8BIT);
    std::sort(overlay.begin(),overlay.end());
    std::sort(full.begin(),full.end());
    std::printf("SC_PROBE_TRAVEL frames=100 full_p95_us=%u overlay_p95_us=%u heap_before=%u heap_after=%u stack_remaining=%u\n",
                full[94],overlay[94],unsigned(baseline),unsigned(after),unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(baseline,after);
    TEST_ASSERT_TRUE(overlay[94]<full[94]);
}
