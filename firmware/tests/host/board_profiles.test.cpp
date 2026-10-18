// Execute schematic-profile selection/admission without touching hardware.
#include "sc_platform/board.hpp"
#include "sdkconfig.h"
#include <iostream>
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
int main(){auto selected=selected_profile();
#if CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH
    CHECK(selected.complete);CHECK(selected.id=="waveshare-original-touch-185");CHECK(selected.controls==smoothie_control::ControlScheme::two_button);CHECK(selected.expander_address==0x20);CHECK(selected.lcd_reset.number==1);CHECK(selected.lcd_reset.domain==PinDomain::expander);CHECK(!selected.lcd_reset.active_high);CHECK(selected.touch_reset.number==0);CHECK(selected.sd_cs.number==2);CHECK(selected.external_control_pins==std::vector<int>({12,13}));CHECK(validate_profile(selected,false).code=="board_profile_unconfirmed");CHECK(validate_profile(selected,true).ok());
#elif CONFIG_SC_BOARD_WS_185B
    CHECK(selected.id=="waveshare-touch-185b");CHECK(selected.controls==smoothie_control::ControlScheme::none);CHECK(!selected.complete);CHECK(selected.expander_address==-1);CHECK(selected.external_control_pins.empty());CHECK(validate_profile(selected,true).code=="board_profile_incomplete");
#else
    CHECK(selected.id=="unconfigured");CHECK(selected.controls==smoothie_control::ControlScheme::none);CHECK(!selected.complete);CHECK(selected.external_control_pins.empty());CHECK(validate_profile(selected,true).code=="board_profile_incomplete");
#endif
    BoardProfile profile;profile.complete=true;profile.id="test-only";profile.pins.push_back({{12},"external","one","",true});CHECK(validate_profile(profile,true).ok());
    profile.pins.push_back({{12},"different","two","",true});CHECK(validate_profile(profile,true).code=="pin_conflict");
    profile.pins[1].pin.domain=PinDomain::expander;CHECK(validate_profile(profile,true).code=="invalid_pin");
    profile.pins.resize(1);for(int invalid:{-1,22,23,24,25,49}){profile.pins[0].pin.number=invalid;CHECK(validate_profile(profile,true).code=="invalid_pin");}
    profile.pins[0].pin={8,PinDomain::expander};CHECK(validate_profile(profile,true).code=="invalid_pin");profile.pins[0].pin={7,PinDomain::expander};CHECK(validate_profile(profile,true).ok());
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_board_profiles\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
