#include "sc_platform/debug_maintenance.hpp"
#include <cassert>
using namespace smoothie_control::platform;
int main(){
    auto check=[](bool valid,bool active){const auto result=read_debug_maintenance();assert(result.valid==valid);assert(result.active==active);assert(nvs_double::sets==0&&nvs_double::commits==0);};
    nvs_double::open_error=ESP_FAIL;check(false,false);assert(nvs_double::closes==0);
    nvs_double::open_error=ESP_ERR_NVS_NOT_FOUND;check(true,false);assert(nvs_double::closes==0);
    nvs_double::open_error=ESP_OK;check(true,false);
    nvs_double::records["1:maintenance"]={0};check(true,false);
    nvs_double::records["1:maintenance"]={1};check(true,true);
    nvs_double::records["1:maintenance"]={2};check(false,false);
    nvs_double::records["1:maintenance"]={255};check(false,false);
    nvs_double::records["1:maintenance"]={0,1};check(false,false);
    nvs_double::get_u8_error=ESP_FAIL;check(false,false);
    assert(nvs_double::closes==7);
}
