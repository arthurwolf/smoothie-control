// Execute schematic-profile selection/admission without touching hardware.
#include "sc_platform/board.hpp"
#include "sdkconfig.h"
#include <iostream>
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
int main(){auto selected=selected_profile();
#if CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH
    CHECK(selected.complete);CHECK(selected.id=="waveshare-original-touch-185");CHECK(selected.controls==smoothie_control::ControlScheme::two_button);CHECK(selected.navigation_button==0);CHECK(selected.select_button==6);CHECK(selected.expander_address==0x20);CHECK(selected.lcd_reset.number==1);CHECK(selected.lcd_reset.domain==PinDomain::expander);CHECK(!selected.lcd_reset.active_high);CHECK(selected.touch_reset.number==0);CHECK(selected.sd_cs.number==2);CHECK(selected.sd==Presence::present);CHECK(selected.sd_transport==SdTransport::spi);CHECK(selected.sd_clock==14);CHECK(selected.sd_mosi==17);CHECK(selected.sd_miso==16);CHECK(selected.external_control_pins==std::vector<int>({12,13}));CHECK(validate_profile(selected,false).code=="board_profile_unconfirmed");CHECK(validate_profile(selected,true).ok());
#elif CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
    CHECK(selected.complete);CHECK(selected.id=="elecrow-crowpanel-advance-50");CHECK(selected.width==800);CHECK(selected.height==480);CHECK(selected.panel==PanelKind::rgb_parallel);CHECK(selected.touch_kind==TouchKind::gt911);CHECK(selected.stc_address==0x30);CHECK(selected.touch_address==0x5d);CHECK(selected.sd==Presence::present);CHECK(selected.sd_transport==SdTransport::spi);CHECK(selected.sd_clock==5);CHECK(selected.sd_mosi==6);CHECK(selected.sd_miso==4);CHECK(validate_profile(selected,false).code=="board_profile_unconfirmed");CHECK(validate_profile(selected,true).ok());
#elif CONFIG_SC_BOARD_WS_349_BAR
#if CONFIG_SC_BAR_REVISION_2
    CHECK(selected.lcd_reset.number == -1);
    CHECK(selected.lcd_reset_alt.domain == PinDomain::expander);
    CHECK(selected.lcd_reset_alt.number == 5 && !selected.lcd_reset_alt.active_high);
    CHECK(selected.backlight == 42);
    CHECK(selected.backlight_enable.domain == PinDomain::expander);
    CHECK(selected.backlight_enable.number == 1 && selected.backlight_enable.active_high);
    for (const auto& pin : selected.pins)
        if (pin.pin.domain == PinDomain::gpio && (pin.pin.number == 8 || pin.pin.number == 21))
            CHECK(!pin.output);
#else
    CHECK(selected.lcd_reset_alt.number == -1);
    CHECK(selected.lcd_reset.number == 21 && selected.backlight == 8);
    CHECK(selected.backlight_enable.number == -1);
#endif
    CHECK(selected.complete);CHECK(selected.id=="waveshare-349-bar");CHECK(selected.width==172);CHECK(selected.height==640);CHECK(!selected.round_panel);CHECK(selected.panel==PanelKind::axs15231b);CHECK(selected.touch_kind==TouchKind::axs15231b);CHECK(selected.touch_address==0x3b);CHECK(selected.controls==smoothie_control::ControlScheme::two_button);CHECK(selected.navigation_button==0);CHECK(selected.select_button==16);CHECK(selected.lcd_cs==9);CHECK(selected.lcd_clock==10);CHECK(selected.lcd_data[0]==11);CHECK(selected.lcd_data[3]==14);CHECK(selected.sd==Presence::present);CHECK(selected.sd_transport==SdTransport::sdmmc_1bit);CHECK(selected.sd_clock==41);CHECK(selected.sd_cmd==39);CHECK(selected.sd_d0==40);CHECK(validate_profile(selected,false).code=="board_profile_unconfirmed");CHECK(validate_profile(selected,true).ok());
#elif CONFIG_SC_BOARD_WS_241_AMOLED
    CHECK(selected.complete);CHECK(selected.id=="waveshare-241-amoled");CHECK(selected.width==600);CHECK(selected.height==450);CHECK(!selected.round_panel);CHECK(selected.panel==PanelKind::rm690b0);CHECK(selected.touch_kind==TouchKind::ft6336);CHECK(selected.touch_address==0x38);CHECK(selected.touch_reset.number==3);CHECK(selected.lcd_reset.number==21);CHECK(selected.lcd_reset_alt.number==0);CHECK(selected.lcd_reset_alt.domain==PinDomain::expander);CHECK(selected.expander_address==0x20);CHECK(selected.touch_sda==selected.system_sda);CHECK(selected.touch_scl==selected.system_scl);CHECK(selected.sd==Presence::present);CHECK(selected.sd_transport==SdTransport::spi);CHECK(selected.sd_cs.number==2);CHECK(selected.sd_clock==4);CHECK(selected.sd_mosi==5);CHECK(selected.sd_miso==6);CHECK(selected.brightness_dcs&&selected.backlight==-1);CHECK(selected.controls==smoothie_control::ControlScheme::none);CHECK(selected.navigation_button==0);CHECK(validate_profile(selected,false).code=="board_profile_unconfirmed");CHECK(validate_profile(selected,true).ok());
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
