#include "sc_platform/boot_trace.hpp"
#include "nvs.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace smoothie_control::platform {
void boot_trace_selection_stage(const char*) noexcept __attribute__((weak));
const char* boot_trace_previous_selection() noexcept __attribute__((weak));
}
using namespace smoothie_control::platform;
#define CHECK(x) do { if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" " #x "\n";std::exit(1);} } while(false)
int main(int argc,char** argv){
    if(argc==2){
        const std::string mode=argv[1];
        trace_nvs_double::fail_open=mode=="open";
        trace_nvs_double::fail_commit=mode=="commit";
        CHECK(trace_nvs_double::fail_open || trace_nvs_double::fail_commit);
        boot_trace_catalogue_stage("settings_enter",3,0);
        CHECK(boot_trace_catalogue_write_failed());
        return 0;
    }
    // The selection trace must survive reboot and must not overwrite catalogue diagnostics.
    CHECK(boot_trace_selection_stage != nullptr);
    CHECK(boot_trace_previous_selection != nullptr);
    trace_nvs_double::values["select_stage"]="prior selection";
    trace_nvs_double::values["cat_stage"]="previous marker";
    boot_trace_stage("app_main");
    CHECK(trace_nvs_double::catalogue_sets==1);
    CHECK(std::string(boot_trace_previous_catalogue())=="previous marker");
    CHECK(std::string(boot_trace_previous_selection())=="prior selection");
    boot_trace_selection_stage("manifest_read_done");
    CHECK(trace_nvs_double::values["select_stage"].find("manifest_read_done")==0);
    CHECK(std::string(boot_trace_previous_catalogue())=="previous marker");
    CHECK(trace_nvs_double::values["cat_stage"].find("not_entered")==0);
    boot_trace_catalogue_stage("settings_enter",3,0x12345678);
    CHECK(trace_nvs_double::values["cat_stage"].find("settings_enter candidate=3 id=12345678")==0);
    trace_nvs_double::fail_set=true;
    boot_trace_catalogue_stage("settings_exit",3,0x12345678);
    CHECK(boot_trace_catalogue_write_failed());
    trace_nvs_double::fail_set=false;
    for(int i=0;i<40;++i)boot_trace_catalogue_stage("entry_enter",3,0x12345678);
    CHECK(trace_nvs_double::values["cat_stage"].find("trace_limit")==0);
    CHECK(trace_nvs_double::catalogue_sets==32);
    const auto commits=trace_nvs_double::commits;
    boot_trace_catalogue_stage("late",3,0);
    CHECK(trace_nvs_double::commits==commits);
    CHECK(trace_nvs_double::catalogue_sets==32);
    for(int i=0;i<40;++i)boot_trace_selection_stage("later_selection");
    CHECK(trace_nvs_double::values["select_stage"].find("trace_limit")==0);
    const auto selection_commits=trace_nvs_double::commits;
    boot_trace_selection_stage("too_late");
    CHECK(trace_nvs_double::commits==selection_commits);
    std::cout<<"{\"type\":\"result\",\"suite\":\"boot_trace\",\"status\":\"passed\"}\n";
}
