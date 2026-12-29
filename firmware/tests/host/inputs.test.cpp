#include "sc_platform/configuration.hpp"
// Execute actual normalization/session fences with explicit peripheral doubles.
// Custom attachment profiles below are test fixtures, not wiring evidence.
#include "sc_platform/input.hpp"
#include <iostream>
#include <fstream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {Status Board::set_pin(Pin,bool){return {};}Status Board::initialize(bool){ready_=true;touch_bus_=reinterpret_cast<void*>(1);return {};}Status Board::shutdown(){ready_=false;touch_bus_=nullptr;return {};}}
namespace smoothie_control::platform {Status Board::pmic_read(uint8_t,uint8_t& value){value=0;return {};}Status Board::pmic_write(uint8_t,uint8_t){return {};}Status Board::pmic_set_bits(uint8_t,uint8_t,bool){return {};}}
static BoardProfile fixture(){BoardProfile p;p.id="test-only-attachment";p.external_control_pins={6,7,12,13};p.touch=Presence::present;p.touch_sda=1;p.touch_scl=3;p.touch_irq=4;p.touch_address=0x15;return p;}
static void poll(Inputs& input,uint64_t at){host_time_us=at*1000;input.poll(at);}
static void touch(unsigned fingers,unsigned x,unsigned y){input_double::touch={uint8_t(fingers),uint8_t(x>>8),uint8_t(x),uint8_t(y>>8),uint8_t(y)};}
void axs_idle_filler_arms_and_releases_touch(){
    auto profile=fixture();profile.touch_kind=TouchKind::axs15231b;profile.touch_irq=-1;profile.width=172;profile.height=640;profile.round_panel=false;
    Board board(profile);CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto e){events.push_back(e);return true;});
    input_double::axs_report.fill(0xdb);CHECK(input.initialize_touch().ok());input.set_session(1);poll(input,10);CHECK(events.empty());
    input_double::axs_report.fill(0);input_double::axs_report[1]=1;input_double::axs_report[3]=80;input_double::axs_report[5]=100;
    poll(input,20);CHECK(events.size()==1);CHECK(events.back().kind==InputEvent::Kind::pointer_down);CHECK(events.back().x==100);CHECK(events.back().y==559);
    input_double::axs_report[2]=0xc0;input_double::axs_report[3]=0;poll(input,30);
    CHECK(events.size()==1);
    input_double::axs_report.fill(0xdb);poll(input,40);CHECK(events.size()==2);CHECK(events.back().kind==InputEvent::Kind::pointer_up);
    CHECK(events.back().x==100 && events.back().y==559);
    input_double::axs_report.fill(0);input_double::axs_report[1]=1;input_double::axs_report[3]=80;input_double::axs_report[5]=100;poll(input,50);CHECK(events.size()==3);CHECK(events.back().kind==InputEvent::Kind::pointer_down);
    input_double::axs_report[1]=2;input_double::axs_report[2]=0x40;poll(input,60);
    CHECK(events.size()==4 && events.back().kind==InputEvent::Kind::pointer_cancel);
    const auto report = input.button_diagnostics();
    CHECK(report.find(",20,t,-1,1,0") != std::string::npos);
    CHECK(report.find(",30,r,-1,0,7") != std::string::npos);
    CHECK(report.find(",40,t,-1,0,0") != std::string::npos);
    CHECK(report.find(",60,c,-1,0,0") != std::string::npos);
    input_double::axs_report.fill(0xdb);
    poll(input,70);
    input_double::axs_report = {0,1,0,214,0,86,0,0};
    poll(input,80);
    CHECK(events.size()==5 && events.back().kind==InputEvent::Kind::pointer_down);
    input_double::axs_report = {0xdb,0xdb,0xdb,0xdb,0xdb,0xdb,0,0};
    poll(input,155);
    CHECK(events.size()==5);
    input_double::axs_report.fill(0xdb);
    poll(input,165);
    CHECK(events.size()==6 && events.back().kind==InputEvent::Kind::pointer_up);
    CHECK(events.back().x==86 && events.back().y==425);
    CHECK(input.shutdown().ok());
}
void touch_release_session_cancel_and_backpressure(){
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;bool accepting=true;Inputs input(board,[&](auto e){events.push_back(e);return accepting;});CHECK(input.initialize_touch().ok());input.set_session(1);
    touch(1,180,180);poll(input,10);CHECK(events.empty());touch(0,0,0);poll(input,20);touch(1,180,180);poll(input,30);CHECK(events.size()==1);CHECK(events.back().kind==InputEvent::Kind::pointer_down);CHECK(events.back().timestamp==30);
    touch(1,190,180);poll(input,40);CHECK(events.back().kind==InputEvent::Kind::pointer_move);CHECK(events.back().x==190);
    input.set_session(2);CHECK(events.back().kind==InputEvent::Kind::pointer_cancel);const auto before=events.size();poll(input,50);CHECK(events.size()==before);touch(0,0,0);poll(input,60);touch(1,180,180);poll(input,70);CHECK(events.back().kind==InputEvent::Kind::pointer_down);
    input_double::touch_error=ESP_FAIL;poll(input,80);CHECK(events.back().kind==InputEvent::Kind::pointer_cancel);input_double::touch_error=ESP_OK;
    touch(0,0,0);poll(input,90);touch(1,0,0);poll(input,100);CHECK(events.back().kind==InputEvent::Kind::pointer_cancel);touch(1,180,180);accepting=false;const auto dropped=events.size();poll(input,110);CHECK(events.size()==dropped+2);CHECK(events.back().kind==InputEvent::Kind::pointer_cancel);accepting=true;
    input_double::detach_error=ESP_FAIL;CHECK(!input.shutdown().ok());input_double::detach_error=ESP_OK;CHECK(input.shutdown().ok());
}
void buttons_debounce_repeat_and_owner_fences(){
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto e){events.push_back(e);return true;});ButtonConfig config;config.gpio=12;config.repeat_ms=100;CHECK(input.add_button(config).ok());CHECK(input.add_button(config).code=="pin_conflict");input.set_session(1);
    input_double::levels[12]=0;poll(input,0);poll(input,100);CHECK(events.empty());input_double::levels[12]=1;poll(input,101);poll(input,126);CHECK(events.size()==1);CHECK(events.back().kind==InputEvent::Kind::key);CHECK(!events.back().pressed);
    input_double::levels[12]=0;poll(input,127);poll(input,140);CHECK(events.size()==1);poll(input,152);CHECK(events.size()==3);CHECK(events.back().kind==InputEvent::Kind::activate);CHECK(!events.back().repeat);
    poll(input,501);CHECK(events.size()==3);poll(input,502);CHECK(events.size()==4);CHECK(events.back().repeat);poll(input,2000);CHECK(events.size()==5);
    input.focus_changed();poll(input,2500);CHECK(events.size()==5);input.set_session(2);poll(input,2600);poll(input,3000);CHECK(events.size()==5);
    input_double::reset_error=ESP_FAIL;CHECK(!input.shutdown().ok());input_double::reset_error=ESP_OK;CHECK(input.shutdown().ok());CHECK(input.add_button(config).ok());CHECK(input.shutdown().ok());
}
void encoder_full_detents_and_impossible_transition(){
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto e){events.push_back(e);return true;});input_double::levels[12]=input_double::levels[13]=0;EncoderConfig encoder;encoder.a=12;encoder.b=13;CHECK(input.add_encoder(encoder).ok());input.set_session(1);
    auto state=[&](unsigned value,uint64_t at){input_double::levels[12]=value>>1;input_double::levels[13]=value&1;poll(input,at);};
    state(3,1);state(0,2);CHECK(events.empty());state(2,3);state(3,4);state(1,5);CHECK(events.empty());state(0,6);CHECK(events.size()==1);CHECK(events.back().kind==InputEvent::Kind::focus_next);CHECK(events.back().delta==1);
    state(1,7);state(3,8);state(2,9);state(0,10);CHECK(events.size()==2);CHECK(events.back().kind==InputEvent::Kind::focus_previous);state(2,11);input.set_session(2);state(3,12);state(1,13);state(0,14);CHECK(events.size()==2);CHECK(input.shutdown().ok());
}
void joystick_neutral_rearm_deadzone_and_adc2_gate(){
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto e){events.push_back(e);return true;});JoystickConfig joystick;joystick.x_gpio=6;joystick.y_gpio=7;CHECK(input.add_joystick(joystick).ok());input.set_session(1);
    input_double::analog[6]=4095;input_double::analog[7]=0;poll(input,50);CHECK(events.empty());input_double::analog[6]=input_double::analog[7]=2048;poll(input,100);CHECK(events.size()==1);CHECK(events.back().x==0&&events.back().y==0);
    input_double::analog[6]=4095;input_double::analog[7]=0;poll(input,150);CHECK(events.back().x==1&&events.back().y==-1);input_double::adc_error=ESP_FAIL;poll(input,200);CHECK(events.size()==2);input_double::adc_error=ESP_OK;input.set_session(2);poll(input,250);CHECK(events.size()==2);input_double::analog[6]=input_double::analog[7]=2048;poll(input,300);CHECK(events.size()==3);CHECK(input.shutdown().ok());
    JoystickConfig unavailable;unavailable.x_gpio=12;unavailable.y_gpio=13;CHECK(input.add_joystick(unavailable).code=="input_unavailable");
}
void onboard_navigation_tap_hold_and_session_fences(){
    auto profile=fixture();profile.navigation_button=0;profile.pins.push_back({{0},"boot_strap_button","board","",false});
    Board board(profile);CHECK(board.initialize(true).ok());std::vector<InputEvent> events;
    Inputs input(board,[&](auto event){events.push_back(event);return true;});CHECK(input.initialize_onboard_navigation().ok());
    ButtonConfig external;external.gpio=0;CHECK(input.add_button(external).code=="pin_conflict");
    input.set_session(1);input_double::levels[0]=1;poll(input,0);
    auto press=[&](uint64_t at){input_double::levels[0]=0;poll(input,at);poll(input,at+25);};
    auto release=[&](uint64_t at){input_double::levels[0]=1;poll(input,at);poll(input,at+25);};
    press(100);release(200);CHECK(events.back().kind==InputEvent::Kind::focus_next);
    input.focus_changed(); // Core changes focus in response to the completed tap.
    press(300);release(1100);CHECK(events.back().kind==InputEvent::Kind::activate);
    press(1200);release(3000);CHECK(events.back().kind==InputEvent::Kind::back);
    press(3100);input.set_session(2);poll(input,3200);const auto before=events.size();release(4000);
    CHECK(events.size()==before+1);CHECK(events.back().kind==InputEvent::Kind::key);
    press(4100);release(4200);CHECK(events.back().kind==InputEvent::Kind::focus_next);
    input.focus_changed();const auto before_next=events.size();
    press(4300);release(4400);CHECK(events.size()==before_next+3);CHECK(events.back().kind==InputEvent::Kind::focus_next);
    press(4500);input.focus_changed();const auto held=events.size();release(5300);CHECK(events.size()==held+1);CHECK(events.back().kind==InputEvent::Kind::key);
    press(5400);release(6200);CHECK(events.back().kind==InputEvent::Kind::activate);
    CHECK(input.shutdown().ok());
}
void touch_initialization_protocol_and_failures(){
    Board board(fixture());CHECK(board.initialize(true).ok());Inputs input(board,[](auto){return true;});
    CHECK(input.initialize_touch().ok());CHECK(input_double::last_write[0]==0xfe);CHECK(input_double::last_write[1]==1);CHECK(input.shutdown().ok());
    input_double::identity_error=ESP_FAIL;CHECK(!input.initialize_touch().ok());CHECK(input.shutdown().ok());input_double::identity_error=ESP_OK;
    input_double::fail_fast=true;const auto reads=input_double::identity_reads;
    CHECK(input.initialize_touch().ok());CHECK(input_double::speed==100000);CHECK(input_double::identity_reads==reads+2);
    CHECK(input.shutdown().ok());input_double::fail_fast=false;
    input_double::write_error=ESP_FAIL;CHECK(!input.initialize_touch().ok());CHECK(input.shutdown().ok());input_double::write_error=ESP_OK;
}
void onboard_power_key_navigation(){
    auto profile=fixture();profile.navigation_button=0;profile.select_button=6;
    profile.pins.push_back({{0},"boot_strap_button","board","",false});profile.pins.push_back({{6},"battery_key","board","",false});
    Board board(profile);CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto event){events.push_back(event);return true;});
    CHECK(input.initialize_onboard_navigation().ok());ButtonConfig external;external.gpio=6;CHECK(input.add_button(external).code=="pin_conflict");
    input_double::levels[0]=input_double::levels[6]=1;input.set_session(1);poll(input,0);
    input_double::levels[6]=0;poll(input,100);poll(input,125);input_double::levels[6]=1;poll(input,200);poll(input,225);CHECK(events.back().kind==InputEvent::Kind::activate);
    input_double::levels[6]=0;poll(input,300);poll(input,325);input_double::levels[6]=1;poll(input,2000);poll(input,2025);CHECK(events.back().kind==InputEvent::Kind::back);
    CHECK(input.shutdown().ok());
}
void two_button_chord_is_back_and_single_taps_stay_next_and_click(){
    auto profile=fixture();profile.navigation_button=0;profile.select_button=6;profile.controls=ControlScheme::two_button;
    profile.pins.push_back({{0},"boot_strap_button","board","",false});profile.pins.push_back({{6},"battery_key","board","",false});
    Board board(profile);CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto event){events.push_back(event);return true;});
    CHECK(input.initialize_onboard_navigation().ok());CHECK(input.derive_controls()==ControlScheme::two_button);input.controls(input.derive_controls());
    auto actions=[&]{std::vector<InputEvent::Kind> out;for(const auto& e:events)if(e.kind!=InputEvent::Kind::key)out.push_back(e.kind);return out;};
    input_double::levels[0]=input_double::levels[6]=1;input.set_session(1);poll(input,0);
    // Chord: Next (BOOT) down, then Click (PWR) down while Next is held => exactly one back, on the second press.
    input_double::levels[0]=0;poll(input,100);poll(input,125);CHECK(actions().empty());
    input_double::levels[6]=0;poll(input,150);poll(input,175);CHECK(actions().size()==1&&actions()[0]==InputEvent::Kind::back);CHECK(events.back().source==InputEvent::Source::button);
    // Both stay silent until every chord button is released: no focus_next, no activate, no second back, even after a long hold.
    input_double::levels[0]=1;poll(input,300);poll(input,325);CHECK(actions().size()==1);
    poll(input,2000);CHECK(actions().size()==1);
    input_double::levels[6]=1;poll(input,2100);poll(input,2125);CHECK(actions().size()==1);
    // The chord is over: single taps are the ordinary Next and Click again (action on release).
    input_double::levels[0]=0;poll(input,2200);poll(input,2225);CHECK(actions().size()==1);input_double::levels[0]=1;poll(input,2300);poll(input,2325);
    CHECK(actions().size()==2&&actions()[1]==InputEvent::Kind::focus_next);
    input_double::levels[6]=0;poll(input,2400);poll(input,2425);input_double::levels[6]=1;poll(input,2500);poll(input,2525);
    CHECK(actions().size()==3&&actions()[2]==InputEvent::Kind::activate);
    // Same chord pressed in the other order (Click first) is one back as well; releasing in either order stays silent.
    input_double::levels[6]=0;poll(input,3000);poll(input,3025);input_double::levels[0]=0;poll(input,3050);poll(input,3075);CHECK(actions().size()==4&&actions()[3]==InputEvent::Kind::back);
    input_double::levels[6]=1;poll(input,3200);poll(input,3225);input_double::levels[0]=1;poll(input,3300);poll(input,3325);CHECK(actions().size()==4);
    // A session change in the middle of a chord fences everything: nothing fires on release and the next tap works.
    input_double::levels[0]=0;poll(input,4000);poll(input,4025);input_double::levels[6]=0;poll(input,4050);poll(input,4075);CHECK(actions().size()==5);
    input.set_session(2);poll(input,4100);input_double::levels[0]=input_double::levels[6]=1;poll(input,4200);poll(input,4225);poll(input,4300);CHECK(actions().size()==5);
    input_double::levels[0]=0;poll(input,5000);poll(input,5025);input_double::levels[0]=1;poll(input,5100);poll(input,5125);CHECK(actions().size()==6&&actions()[5]==InputEvent::Kind::focus_next);
    // Without the scheme the two buttons never chord: both held keeps the legacy per-button gestures.
    input.controls(ControlScheme::none);events.clear();
    input_double::levels[0]=0;poll(input,6000);poll(input,6025);input_double::levels[6]=0;poll(input,6050);poll(input,6075);CHECK(actions().empty());
    input_double::levels[0]=1;poll(input,6200);poll(input,6225);input_double::levels[6]=1;poll(input,6300);poll(input,6325);CHECK(actions().size()==2&&actions()[0]==InputEvent::Kind::focus_next&&actions()[1]==InputEvent::Kind::activate);
    CHECK(input.shutdown().ok());
}
void derived_control_scheme_follows_attached_hardware(){
    {Board board(fixture());CHECK(board.initialize(true).ok());Inputs input(board,[](auto){return true;});CHECK(input.derive_controls()==ControlScheme::none);CHECK(input.controls()==ControlScheme::none);}
    {auto profile=fixture();profile.controls=ControlScheme::two_button; // declared, but no navigation buttons registered: no chord possible
     Board board(profile);CHECK(board.initialize(true).ok());Inputs input(board,[](auto){return true;});CHECK(input.derive_controls()==ControlScheme::none);}
    {Board board(fixture());CHECK(board.initialize(true).ok());Inputs input(board,[](auto){return true;});EncoderConfig focus;focus.a=12;focus.b=13;CHECK(input.add_encoder(focus).ok());CHECK(input.derive_controls()==ControlScheme::encoder);}
    {Board board(fixture());CHECK(board.initialize(true).ok());Inputs input(board,[](auto){return true;});EncoderConfig adjust;adjust.a=12;adjust.b=13;adjust.adjust_mode=true;CHECK(input.add_encoder(adjust).ok());CHECK(input.derive_controls()==ControlScheme::none);} // adjust turns do not move focus
    {Board board(fixture());CHECK(board.initialize(true).ok());Inputs input(board,[](auto){return true;});ButtonConfig up;up.gpio=12;up.action=InputEvent::Kind::focus_move;CHECK(input.add_button(up).ok());CHECK(input.derive_controls()==ControlScheme::cross);}
    {Board board(fixture());CHECK(board.initialize(true).ok());Inputs input(board,[](auto){return true;});JoystickConfig joystick;joystick.x_gpio=6;joystick.y_gpio=7;CHECK(input.add_joystick(joystick).ok());CHECK(input.derive_controls()==ControlScheme::cross);}
}
void encoder_rotation_and_push_are_focus_and_activate_in_the_encoder_scheme(){
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto e){events.push_back(e);return true;});
    EncoderConfig encoder;encoder.a=12;encoder.b=13;CHECK(input.add_encoder(encoder).ok());ButtonConfig push;push.gpio=6;push.action=InputEvent::Kind::activate;CHECK(input.add_button(push).ok());
    input_double::levels[12]=input_double::levels[13]=0;input_double::levels[6]=1;
    input.controls(input.derive_controls());CHECK(input.controls()==ControlScheme::encoder);input.set_session(1);
    // One full clockwise detent (10 -> 11 -> 01 -> 00) is focus_next from the encoder; counter-clockwise is focus_previous.
    auto detent=[&](bool clockwise,uint64_t at){const int cw[4][2]={{1,0},{1,1},{0,1},{0,0}};const int ccw[4][2]={{0,1},{1,1},{1,0},{0,0}};
        for(int i=0;i<4;++i){input_double::levels[12]=(clockwise?cw:ccw)[i][0];input_double::levels[13]=(clockwise?cw:ccw)[i][1];poll(input,at+i);}};
    poll(input,0);
    detent(true,10);CHECK(events.size()==1&&events[0].kind==InputEvent::Kind::focus_next&&events[0].source==InputEvent::Source::encoder);
    detent(false,20);CHECK(events.size()==2&&events[1].kind==InputEvent::Kind::focus_previous&&events[1].source==InputEvent::Source::encoder);
    input_double::levels[6]=0;poll(input,100);poll(input,130);CHECK(events.back().kind==InputEvent::Kind::activate&&events.back().source==InputEvent::Source::button);
    CHECK(input.shutdown().ok());
}
void directional_buttons_and_stick_are_focus_move_in_the_cross_scheme(){
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto e){events.push_back(e);return true;});
    ButtonConfig left;left.gpio=12;left.action=InputEvent::Kind::focus_move;left.direction=InputEvent::Direction::left;left.repeat_ms=100;CHECK(input.add_button(left).ok());
    input.controls(input.derive_controls());CHECK(input.controls()==ControlScheme::cross);input.set_session(1);
    input_double::levels[12]=1;poll(input,0);input_double::levels[12]=0;poll(input,100);poll(input,125);
    CHECK(!events.empty()&&events.back().kind==InputEvent::Kind::focus_move&&events.back().direction==InputEvent::Direction::left&&!events.back().repeat);
    poll(input,501);CHECK(events.back().kind==InputEvent::Kind::focus_move&&events.back().direction==InputEvent::Direction::left&&events.back().repeat);
    input_double::levels[12]=1;poll(input,600);poll(input,625);CHECK(input.shutdown().ok());
    // Joystick: the dominant axis past 0.5 is one direction; a held stick repeats; neutral re-arms; a diagonal picks the larger axis.
    events.clear();Board stick_board(fixture());CHECK(stick_board.initialize(true).ok());Inputs stick(stick_board,[&](auto e){events.push_back(e);return true;});
    JoystickConfig joystick;joystick.x_gpio=6;joystick.y_gpio=7;CHECK(stick.add_joystick(joystick).ok());stick.controls(stick.derive_controls());CHECK(stick.controls()==ControlScheme::cross);stick.set_session(1);
    input_double::analog[6]=input_double::analog[7]=2048;poll(stick,100);CHECK(events.empty()); // neutral first: arms, no event
    input_double::analog[6]=4095;poll(stick,150);CHECK(events.size()==1&&events[0].kind==InputEvent::Kind::focus_move&&events[0].direction==InputEvent::Direction::right&&events[0].source==InputEvent::Source::joystick&&!events[0].repeat);
    poll(stick,200);CHECK(events.size()==1); // inside the 350 ms repeat delay
    poll(stick,520);CHECK(events.size()==2&&events[1].direction==InputEvent::Direction::right&&events[1].repeat);
    input_double::analog[6]=2048;input_double::analog[7]=0;poll(stick,600);CHECK(events.size()==3&&events[2].direction==InputEvent::Direction::up&&!events[2].repeat);
    input_double::analog[7]=4095;poll(stick,700);CHECK(events.size()==4&&events[3].direction==InputEvent::Direction::down&&!events[3].repeat);
    input_double::analog[6]=0;input_double::analog[7]=3000;poll(stick,800);CHECK(events.size()==5&&events[4].direction==InputEvent::Direction::left); // x 1.0 beats y ~0.46
    input_double::analog[6]=input_double::analog[7]=2048;poll(stick,900);CHECK(events.size()==5);
    CHECK(stick.shutdown().ok());
}
void short_click_survives_slow_ui_poll() {
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;
    Inputs input(board,[&](auto e){events.push_back(e);return true;});
    ButtonConfig config;config.gpio=12;config.navigation_gestures=true;
    input_double::levels[12]=1;CHECK(input.add_button(config).ok());poll(input,1000);
    // Real measured UI polling gap is154ms. Both edges of this80ms tap
    // happen between polls; an ordinary level-only sampler loses the press.
    host_time_us=1020*1000;input_double::edge(12,0);
    host_time_us=1100*1000;input_double::edge(12,1);
    poll(input,1154);
    CHECK(std::count_if(events.begin(),events.end(),[](const auto& e){return e.kind==InputEvent::Kind::focus_next;})==1);
    events.clear();
    host_time_us=1200*1000;input_double::edge(12,0);
    host_time_us=1205*1000;input_double::edge(12,1);
    poll(input,1350);CHECK(events.empty()); // 5ms contact bounce is not a click.
    host_time_us=1400*1000;input_double::edge(12,0);
    host_time_us=1480*1000;input_double::edge(12,1);
    host_time_us=1530*1000;input_double::edge(12,0);
    host_time_us=1610*1000;input_double::edge(12,1);
    poll(input,1700);
    CHECK(std::count_if(events.begin(),events.end(),[](const auto& e){return e.kind==InputEvent::Kind::focus_next;})==2);
    events.clear();
    for(unsigned i=0;i<80;++i){host_time_us=(1800+i)*1000;input_double::edge(12,i%2);}
    poll(input,2000);CHECK(events.empty()); // Lost edges fence gestures.
    host_time_us=2100*1000;input_double::edge(12,0);
    host_time_us=2180*1000;input_double::edge(12,1);
    input.set_session(2);poll(input,2300);CHECK(events.empty());
    host_time_us=2400*1000;input_double::edge(12,0);
    host_time_us=2980*1000;input_double::edge(12,1);
    poll(input,4000);
    CHECK(events.back().kind==InputEvent::Kind::focus_next); //580ms physical hold, not1600ms dispatch delay.
    CHECK(input.shutdown().ok());CHECK(input_double::handlers[12]==nullptr);
}
namespace {
// One physical gesture as timestamped edges; levels follow the active-low wiring.
struct TimedEdge {uint64_t at;int level;};
struct ObservedEvent {InputEvent::Kind kind;bool pressed;uint64_t timestamp;
    bool operator==(const ObservedEvent& other) const {return kind==other.kind&&pressed==other.pressed&&timestamp==other.timestamp;}};

// Replays edges in time order while the UI loop polls every poll_period_ms,
// the way a long core dispatch stretches the real polling gap.
std::vector<ObservedEvent> replay_with_poll_period(const std::vector<TimedEdge>& edges,uint64_t poll_period_ms,uint64_t end_ms) {
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<ObservedEvent> observed;
    Inputs input(board,[&](auto e){observed.push_back({e.kind,e.pressed,e.timestamp});return true;});
    ButtonConfig config;config.gpio=12;config.navigation_gestures=true;
    input_double::levels[12]=1;CHECK(input.add_button(config).ok());poll(input,1000);
    size_t next_edge=0;
    for(uint64_t at=1000+poll_period_ms;at<=end_ms;at+=poll_period_ms) {
        while(next_edge<edges.size()&&edges[next_edge].at<=at) {
            host_time_us=edges[next_edge].at*1000;input_double::edge(12,edges[next_edge].level);++next_edge;
        }
        poll(input,at);
    }
    CHECK(next_edge==edges.size());
    CHECK(input.shutdown().ok());
    return observed;
}
}
void gesture_classification_is_independent_of_poll_cadence() {
    // tap (80 ms), contact bounce (5 ms), activate hold (700 ms), back hold (1600 ms).
    const std::vector<TimedEdge> edges{
        {1100,0},{1180,1},
        {1400,0},{1405,1},
        {1700,0},{2400,1},
        {2800,0},{4400,1}};
    const auto reference=replay_with_poll_period(edges,5,6000);
    std::vector<InputEvent::Kind> gestures;
    for(const auto& e:reference)if(e.kind!=InputEvent::Kind::key)gestures.push_back(e.kind);
    CHECK((gestures==std::vector<InputEvent::Kind>{InputEvent::Kind::focus_next,InputEvent::Kind::activate,InputEvent::Kind::back}));
    // The gesture is stamped with its release edge, not with the late poll that saw it.
    for(const auto& e:reference) {
        if(e.kind==InputEvent::Kind::focus_next)CHECK(e.timestamp==1180);
        if(e.kind==InputEvent::Kind::activate)CHECK(e.timestamp==2400);
        if(e.kind==InputEvent::Kind::back)CHECK(e.timestamp==4400);
    }
    for(const uint64_t period:{10u,50u,150u,400u,1000u})
        CHECK(replay_with_poll_period(edges,period,6000)==reference);
}
void short_tap_inside_one_stalled_poll_is_not_lost() {
    for(const uint64_t stall:{0u,10u,150u,400u}) {
        const std::vector<TimedEdge> tap{{1100,0},{1180,1}};
        const auto observed=replay_with_poll_period(tap,stall?stall:5,2500);
        CHECK(std::count_if(observed.begin(),observed.end(),[](const auto& e){return e.kind==InputEvent::Kind::focus_next;})==1);
    }
}
void button_held_at_boot_needs_a_release_before_it_navigates() {
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;
    Inputs input(board,[&](auto e){events.push_back(e);return true;});
    ButtonConfig config;config.gpio=12;config.navigation_gestures=true;
    input_double::levels[12]=0; // held while the firmware starts
    CHECK(input.add_button(config).ok());poll(input,1000);poll(input,1100);
    CHECK(events.empty());
    host_time_us=1200*1000;input_double::edge(12,1);poll(input,1300);
    CHECK(std::none_of(events.begin(),events.end(),[](const auto& e){return e.kind==InputEvent::Kind::focus_next||e.kind==InputEvent::Kind::activate||e.kind==InputEvent::Kind::back;}));
    events.clear();
    host_time_us=1400*1000;input_double::edge(12,0);host_time_us=1480*1000;input_double::edge(12,1);poll(input,1600);
    CHECK(std::count_if(events.begin(),events.end(),[](const auto& e){return e.kind==InputEvent::Kind::focus_next;})==1);
    CHECK(input.shutdown().ok());
}
void poll_reports_how_many_events_the_sink_accepted() {
    Board board(fixture());CHECK(board.initialize(true).ok());bool accepting=true;unsigned delivered=0;
    Inputs input(board,[&](auto){if(accepting)++delivered;return accepting;});
    ButtonConfig config;config.gpio=12;
    input_double::levels[12]=1;CHECK(input.add_button(config).ok());
    host_time_us=1000*1000;CHECK(input.poll(1000)==0);
    input_double::levels[12]=0;CHECK(input.poll(1001)==0); // still debouncing
    host_time_us=1030*1000;const unsigned before=delivered;const unsigned admitted=input.poll(1030);
    CHECK(admitted==delivered-before&&admitted==2); // key press + action
    accepting=false;input_double::levels[12]=1;host_time_us=1100*1000;input.poll(1100);
    host_time_us=1130*1000;CHECK(input.poll(1130)==0); // refused events are not admissions
    CHECK(input.shutdown().ok());
}
void touch_read_failures_back_off_instead_of_blocking_every_turn() {
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;
    Inputs input(board,[&](auto e){events.push_back(e);return true;});CHECK(input.initialize_touch().ok());input.set_session(1);
    touch(0,0,0);poll(input,10);poll(input,20);
    input_double::touch_error=ESP_FAIL;const auto reads_before=input_double::touch_reads;
    // The scheduler polls roughly every 10 ms; each failing read blocks up to its 10 ms I2C timeout.
    for(uint64_t at=30;at<=2030;at+=10)poll(input,at);
    CHECK(input_double::touch_reads-reads_before<=20); // 200 attempts without back-off
    CHECK(input_double::touch_reads-reads_before>=3);  // still retried, never abandoned
    input_double::touch_error=ESP_OK;touch(0,0,0);
    const auto retried=input_double::touch_reads;
    for(uint64_t at=2040;at<=2400;at+=10)poll(input,at);
    CHECK(input_double::touch_reads>retried); // recovery is noticed within the maximum interval
    poll(input,2410);poll(input,2420);
    const auto steady=input_double::touch_reads;
    poll(input,2430);poll(input,2440);CHECK(input_double::touch_reads==steady+2); // full 10 ms rate restored
    CHECK(input.shutdown().ok());
}
void console_buttons_use_real_gestures_without_gpio_changes(){
    auto profile=fixture();profile.navigation_button=0;profile.select_button=6;profile.controls=ControlScheme::two_button;
    Board board(profile);std::vector<InputEvent> events;Inputs input(board,[&](auto event){events.push_back(event);return true;});
    input.controls(ControlScheme::two_button);
    input_double::levels[0]=input_double::levels[6]=1;
    CHECK(!input.inject_button("other",true,0));
    auto edge=[&](const char* name,bool down,uint64_t at){host_time_us=at*1000;CHECK(input.inject_button(name,down,at));};
    edge("boot",true,100);poll(input,125);edge("boot",false,200);poll(input,225);
    CHECK(events.back().kind==InputEvent::Kind::focus_next);CHECK(events.back().timestamp==200);
    input.focus_changed();edge("pwr",true,300);poll(input,325);edge("pwr",false,400);poll(input,425);
    CHECK(events.back().kind==InputEvent::Kind::activate);
    edge("boot",true,500);poll(input,525);edge("boot",false,1200);poll(input,1225);
    CHECK(events.back().kind==InputEvent::Kind::activate);
    edge("pwr",true,1300);poll(input,1325);edge("pwr",false,3000);poll(input,3025);
    CHECK(events.back().kind==InputEvent::Kind::back);
    edge("boot",true,3100);poll(input,3125);edge("pwr",true,3150);poll(input,3175);
    CHECK(events.back().kind==InputEvent::Kind::back);
    const auto chord_count=events.size();edge("boot",false,3200);edge("pwr",false,3250);poll(input,3275);
    CHECK(events.size()==chord_count+2); // key releases only, no single gestures
    edge("boot",true,3300);poll(input,3325);const auto before_cancel=events.size();
    input.cancel_injected_buttons();poll(input,4000);CHECK(events.size()==before_cancel);
    edge("boot",false,4100);poll(input,4125);CHECK(events.size()==before_cancel);
    edge("boot",true,4200);poll(input,4225);edge("boot",false,4300);poll(input,4325);
    CHECK(events.back().kind==InputEvent::Kind::focus_next);
    CHECK(input_double::levels[0]==1&&input_double::levels[6]==1);
    CHECK(input.shutdown().ok());
}
void injected_navigation_edges_remain_valid_during_scheduler_debounce_polls(){
    auto profile=fixture();profile.navigation_button=0;profile.select_button=6;profile.controls=ControlScheme::two_button;
    Board board(profile);CHECK(board.initialize(true).ok());std::vector<InputEvent> events;
    Inputs input(board,[&](auto event){events.push_back(event);return true;});input.controls(ControlScheme::two_button);
    GestureConfiguration configuration;
    CHECK(input.configure_gestures(configuration,[](auto){return true;}).ok());
    auto edge=[&](const char* name,bool down,uint64_t at){host_time_us=at*1000;CHECK(input.inject_button(name,down,at));};
    poll(input,0);edge("boot",true,100);
    for(uint64_t at=100;at<=130;at+=2)poll(input,at);
    edge("boot",false,200);poll(input,200);
    for(uint64_t at=202;at<=500;at+=2)poll(input,at);
    CHECK(std::count_if(events.begin(),events.end(),[](const auto& event){return event.kind==InputEvent::Kind::focus_next;})==1);
    CHECK(events.back().timestamp==500);
    CHECK(input.shutdown().ok());
}
void release_is_dispatched_at_the_edge_and_the_bounce_after_it_is_absorbed(){
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;Inputs input(board,[&](auto e){events.push_back(e);return true;});
    ButtonConfig config;config.gpio=12;input_double::levels[12]=1;CHECK(input.add_button(config).ok());input.set_session(1);poll(input,0);
    input_double::levels[12]=0;poll(input,100);CHECK(events.empty()); // a press still waits out the debounce interval
    poll(input,125);CHECK(events.size()==2&&events.back().kind==InputEvent::Kind::activate);
    input_double::levels[12]=1;poll(input,130);CHECK(events.size()==3&&events.back().kind==InputEvent::Kind::key&&!events.back().pressed&&events.back().timestamp==130);
    input_double::levels[12]=0;poll(input,133);input_double::levels[12]=1;poll(input,136);poll(input,200);CHECK(events.size()==3); // contact bounce after the release
    input_double::levels[12]=0;poll(input,300);poll(input,324);CHECK(events.size()==3);poll(input,325);CHECK(events.size()==5);
    CHECK(input.shutdown().ok());
    ButtonConfig slow;slow.gpio=12;slow.immediate_release=false;events.clear();input_double::levels[12]=0;CHECK(input.add_button(slow).ok());input.set_session(1);poll(input,1000);
    input_double::levels[12]=1;poll(input,1100);CHECK(events.empty());poll(input,1125);CHECK(events.size()==1&&!events.back().pressed); // the old behaviour stays selectable
    CHECK(input.shutdown().ok());
}
void touch_interrupt_gates_idle_reads_only_after_it_proves_itself(){
    Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;
    Inputs input(board,[&](auto e){events.push_back(e);return true;});CHECK(input.initialize_touch().ok());input.set_session(1);
    CHECK(input_double::handlers[4]!=nullptr);
    touch(0,0,0);poll(input,10);auto reads=input_double::touch_reads;poll(input,20);poll(input,30);CHECK(input_double::touch_reads==reads+2); // not trusted yet: normal 10 ms rate
    // A contact that never raised the interrupt keeps the line untrusted.
    touch(1,180,180);poll(input,40);touch(0,0,0);poll(input,50);reads=input_double::touch_reads;poll(input,60);poll(input,70);CHECK(input_double::touch_reads==reads+2);
    // A contact that did raise it earns trust: the idle controller is then read only on an edge or the 100 ms safety net.
    touch(1,180,180);input_double::edge(4,0);poll(input,80);touch(0,0,0);poll(input,90);reads=input_double::touch_reads;
    poll(input,100);poll(input,110);CHECK(input_double::touch_reads==reads);
    WakeDeadlines deadlines;input.register_deadlines(100,deadlines);CHECK(deadlines.earliest()==190);
    poll(input,190);CHECK(input_double::touch_reads==reads+1);
    touch(1,180,180);input_double::edge(4,0);poll(input,195);CHECK(input_double::touch_reads==reads+2); // an edge makes the read due at once
    touch(0,0,0);poll(input,205);CHECK(input_double::touch_reads==reads+3); // contact down reads at the normal rate
    // The next contact raises no edge: the safety read still finds it, and the line loses its trust.
    touch(1,180,180);poll(input,210);CHECK(input_double::touch_reads==reads+3);poll(input,305);CHECK(input_double::touch_reads==reads+4);
    touch(0,0,0);poll(input,315);reads=input_double::touch_reads;poll(input,325);poll(input,335);CHECK(input_double::touch_reads==reads+2);
    // Read failures always fall back to polling, whatever the trust.
    touch(1,180,180);input_double::edge(4,0);poll(input,345);touch(0,0,0);poll(input,355);
    input_double::touch_error=ESP_FAIL;poll(input,455);input_double::touch_error=ESP_OK;reads=input_double::touch_reads;poll(input,465);CHECK(input_double::touch_reads==reads+1); // the retry is not held back by the idle gate
    CHECK(input.shutdown().ok());CHECK(input_double::handlers[4]==nullptr);
}
void gesture_button_capabilities_follow_attached_controls_and_repeat_ownership(){
 Board board(fixture());CHECK(board.initialize(true).ok());Inputs input(board,[](auto){return true;});
 ButtonConfig button;button.gpio=6;CHECK(input.add_button(button).ok());
 button.gpio=7;button.action=InputEvent::Kind::focus_next;button.repeat_ms=100;CHECK(input.add_button(button).ok());
 button.gpio=12;button.action=InputEvent::Kind::focus_move;button.direction=InputEvent::Direction::up;button.repeat_ms=0;CHECK(input.add_button(button).ok());
 const auto buttons=input.gesture_buttons();CHECK(buttons.at(PressButton::enter).empty());CHECK(buttons.at(PressButton::up).empty());
 CHECK(buttons.at(PressButton::next).find("repeat")!=std::string::npos);CHECK(!buttons.count(PressButton::back));CHECK(!buttons.count(PressButton::down));
 CHECK(input.shutdown().ok());
}
void configured_directional_special_presses_preserve_their_single_action(){
 struct Case {PressButton role;InputEvent::Kind kind;InputEvent::Direction direction;};
 const Case cases[]={{PressButton::previous,InputEvent::Kind::focus_previous,InputEvent::Direction::up},
  {PressButton::up,InputEvent::Kind::focus_move,InputEvent::Direction::up},
  {PressButton::down,InputEvent::Kind::focus_move,InputEvent::Direction::down},
  {PressButton::left,InputEvent::Kind::focus_move,InputEvent::Direction::left},
  {PressButton::right,InputEvent::Kind::focus_move,InputEvent::Direction::right}};
 for(const auto& item:cases){
  Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;std::vector<GestureAction> actions;
  Inputs input(board,[&](auto event){events.push_back(event);return true;});ButtonConfig button;button.gpio=7;button.action=item.kind;button.direction=item.direction;
  CHECK(input.add_button(button).ok());input.controls(ControlScheme::cross);input.set_session(1);
  GestureConfiguration configuration;GestureAction home;home.kind=GestureAction::Kind::home;
  configuration.bindings[item.role][PressGesture::long_press]=home;
  CHECK(input.configure_gestures(configuration,[&](auto action){actions.push_back(action);return true;}).ok());
  input_double::levels[7]=1;poll(input,0);input_double::levels[7]=0;poll(input,100);poll(input,125);poll(input,800);
  CHECK(actions.size()==1&&actions.back().kind==GestureAction::Kind::home);
  CHECK(std::none_of(events.begin(),events.end(),[](const auto& event){return event.kind!=InputEvent::Kind::key;}));
  input_double::levels[7]=1;poll(input,850);poll(input,1200);events.clear();
  input_double::levels[7]=0;poll(input,1300);poll(input,1325);input_double::levels[7]=1;poll(input,1350);poll(input,1700);
  const auto single=std::find_if(events.begin(),events.end(),[](const auto& event){return event.kind!=InputEvent::Kind::key;});
  CHECK(single!=events.end()&&single->kind==item.kind);if(item.kind==InputEvent::Kind::focus_move)CHECK(single->direction==item.direction);
  CHECK(actions.size()==1);CHECK(input.shutdown().ok());
 }
}
void configured_double_and_triple_press_open_screen_context(){
 using namespace smoothie_control;
 for(unsigned count:{2U,3U}){
  Board board(fixture());CHECK(board.initialize(true).ok());std::vector<GestureAction> actions;
  Inputs input(board,[](auto){return true;});ButtonConfig enter;enter.gpio=6;enter.action=InputEvent::Kind::activate;
  CHECK(input.add_button(enter).ok());input.controls(ControlScheme::encoder);input.set_session(1);
  GestureConfiguration configuration;GestureAction menu;menu.kind=GestureAction::Kind::screen_context_menu;
  configuration.bindings[PressButton::enter][count==2?PressGesture::double_click:PressGesture::triple]=menu;
  CHECK(input.configure_gestures(configuration,[&](auto action){actions.push_back(action);return true;}).ok());
  input_double::levels[6]=1;poll(input,0);
  for(unsigned click=0;click<count;++click){
   const auto start=100+click*100;input_double::levels[6]=0;poll(input,start);poll(input,start+25);
   input_double::levels[6]=1;poll(input,start+40);
  }
  poll(input,700);CHECK(actions.size()==1&&actions.front().kind==GestureAction::Kind::screen_context_menu);
  CHECK(input.shutdown().ok());
 }
}
void wheel_forward_repeat_keeps_precedence_over_special_presses(){
 Board board(fixture());CHECK(board.initialize(true).ok());std::vector<InputEvent> events;std::vector<GestureAction> actions;
 Inputs input(board,[&](auto event){events.push_back(event);return true;});ButtonConfig next;next.gpio=7;next.action=InputEvent::Kind::focus_next;next.repeat_ms=100;
 CHECK(input.add_button(next).ok());input.controls(ControlScheme::encoder);
 CHECK(input.configure_gestures(GestureConfiguration{},[&](auto action){actions.push_back(action);return true;}).ok());
 input_double::levels[7]=1;poll(input,0);input_double::levels[7]=0;poll(input,100);poll(input,125);poll(input,225);poll(input,325);
 // Ordinary repeats begin 350 ms after debounce settles, then follow repeat_ms.
 CHECK(std::none_of(events.begin(),events.end(),[](const auto& event){return event.repeat;}));
 poll(input,475);poll(input,575);poll(input,750);
 const auto forward=std::count_if(events.begin(),events.end(),[](const auto& event){return event.kind==InputEvent::Kind::focus_next;});
 CHECK(forward>=3);CHECK(events.back().kind==InputEvent::Kind::focus_next);CHECK(events.back().repeat);CHECK(actions.empty());
 input_double::levels[7]=1;poll(input,800);CHECK(input.shutdown().ok());
}
void wheel_defaults_follow_attached_back_button_not_the_scheme_name(){
 for(bool has_back:{false,true}){
  Board board(fixture());CHECK(board.initialize(true).ok());std::vector<GestureAction> actions;
  Inputs input(board,[](auto){return true;});ButtonConfig enter;enter.gpio=6;enter.action=InputEvent::Kind::activate;CHECK(input.add_button(enter).ok());
  ButtonConfig secondary;secondary.gpio=7;secondary.action=has_back?InputEvent::Kind::back:InputEvent::Kind::focus_next;CHECK(input.add_button(secondary).ok());
  input.controls(ControlScheme::encoder);input.set_session(1);GestureConfiguration configuration;
  CHECK(input.configure_gestures(configuration,[&](auto action){actions.push_back(action);return true;}).ok());
  input_double::levels[6]=input_double::levels[7]=1;poll(input,0);
  for(unsigned i=0;i<2;++i){input_double::levels[6]=0;poll(input,100+i*100);poll(input,125+i*100);input_double::levels[6]=1;poll(input,140+i*100);}poll(input,540);
  CHECK(actions.size()==1);CHECK(actions[0].kind==(has_back?GestureAction::Kind::previous_screen:GestureAction::Kind::history_back));
  input_double::levels[7]=0;poll(input,1000);poll(input,1025);poll(input,1650);
  CHECK(actions.size()==2&&actions.back().kind==GestureAction::Kind::home);
  input_double::levels[7]=1;poll(input,1700);CHECK(input.shutdown().ok());
 }
}
void gesture_tester_observes_without_dispatching_and_cancels_on_exit(){
 auto profile=fixture();profile.navigation_button=0;profile.select_button=6;profile.controls=ControlScheme::two_button;
 profile.pins.push_back({{0},"boot_strap_button","board","",false});profile.pins.push_back({{6},"battery_key","board","",false});
 Board board(profile);CHECK(board.initialize(true).ok());std::vector<InputEvent> events;std::vector<GestureAction> actions;std::vector<RecognizedPress> observed;
 Inputs input(board,[&](auto event){events.push_back(event);return true;});CHECK(input.initialize_onboard_navigation().ok());input.controls(ControlScheme::two_button);input.set_session(1);
 GestureConfiguration configuration;CHECK(input.configure_gestures(configuration,[&](auto action){actions.push_back(action);return true;}).ok());
 input_double::levels[0]=input_double::levels[6]=1;poll(input,0);
 input.test_gestures([&](auto press){observed.push_back(press);});
 for(unsigned i=0;i<3;++i){input_double::levels[6]=0;poll(input,100+i*100);poll(input,125+i*100);input_double::levels[6]=1;poll(input,140+i*100);}
 CHECK(observed.size()==1&&observed[0].gesture==PressGesture::triple);CHECK(actions.empty());CHECK(events.empty());
 input_double::levels[0]=0;poll(input,1000);poll(input,1025);poll(input,1650);
 CHECK(observed.size()==2&&observed.back().button==PressButton::next&&observed.back().gesture==PressGesture::long_press);
 input_double::levels[0]=1;poll(input,1700);poll(input,2000);CHECK(actions.empty());CHECK(events.empty());
 input_double::levels[6]=0;poll(input,2100);poll(input,2125);input_double::levels[6]=1;poll(input,2140);poll(input,2440);
 CHECK(observed.size()==3&&observed.back().gesture==PressGesture::single);CHECK(events.empty());
 input_double::levels[6]=0;poll(input,2500);poll(input,2525);input_double::levels[6]=1;poll(input,2540);
 input.test_gestures({});poll(input,3000);CHECK(actions.empty());CHECK(events.empty());
 input_double::levels[6]=0;poll(input,3100);poll(input,3125);input_double::levels[6]=1;poll(input,3140);poll(input,3440);
 CHECK(std::any_of(events.begin(),events.end(),[](const auto& event){return event.kind==InputEvent::Kind::activate;}));
 CHECK(observed.size()==3);CHECK(input.shutdown().ok());
}
void configurable_special_presses_use_debounced_edges_and_exclusive_actions(){
 auto profile=fixture();profile.navigation_button=0;profile.select_button=6;profile.controls=ControlScheme::two_button;
 profile.pins.push_back({{0},"boot_strap_button","board","",false});profile.pins.push_back({{6},"battery_key","board","",false});
 Board board(profile);CHECK(board.initialize(true).ok());std::vector<InputEvent> events;std::vector<GestureAction> gestures;
 Inputs input(board,[&](auto event){events.push_back(event);return true;});CHECK(input.initialize_onboard_navigation().ok());input.controls(ControlScheme::two_button);input.set_session(1);
 GestureConfiguration configuration;CHECK(input.configure_gestures(configuration,[&](auto action){gestures.push_back(action);return true;}).ok());
 input_double::levels[0]=input_double::levels[6]=1;poll(input,0);
 for(unsigned i=0;i<3;++i){input_double::levels[6]=0;poll(input,100+i*100);poll(input,125+i*100);input_double::levels[6]=1;poll(input,140+i*100);}
 auto actions=[&]{std::vector<InputEvent::Kind> result;for(const auto& event:events)if(event.kind!=InputEvent::Kind::key)result.push_back(event.kind);return result;};
 CHECK(actions().empty());CHECK(gestures.size()==1);CHECK(gestures[0].kind==GestureAction::Kind::gesture_help);poll(input,800);CHECK(actions().empty());
 input_double::levels[0]=0;poll(input,1000);poll(input,1025);poll(input,1650);CHECK(gestures.size()==2);CHECK(gestures.back().kind==GestureAction::Kind::home);
 input_double::levels[0]=1;poll(input,1700);poll(input,2000);CHECK(actions().empty());
 input_double::levels[6]=0;poll(input,2100);poll(input,2125);input_double::levels[6]=1;poll(input,2140);poll(input,2440);CHECK(actions().size()==1&&actions().back()==InputEvent::Kind::activate);
 input_double::levels[6]=0;poll(input,2500);poll(input,2525);input_double::levels[6]=1;poll(input,2540);input.focus_changed();poll(input,3000);CHECK(actions().size()==1);
 CHECK(input.shutdown().ok());
}
namespace smoothie_control::platform {
BoardProfile stock_round();
BoardProfile stock_bar();
BoardProfile stock_small();
BoardProfile stock_large();
}
void stock_control_examples_match_profiles() {
    for (const auto &profile : {stock_round(), stock_bar(), stock_small(), stock_large()}) {
        std::ifstream source("examples/control-settings/" + profile.id + ".yaml", std::ios::binary);
        CHECK(source.good());
        const Bytes yaml{std::istreambuf_iterator<char>(source), std::istreambuf_iterator<char>()};
        auto settings = decode_host_configuration(yaml);
        CHECK(settings.ok && settings.value.controls && settings.value.controls_error.ok());
        Board board(profile);
        CHECK(board.initialize(true).ok());
        Inputs input(board, [](const auto &) { return true; });
        CHECK(input.initialize_configured_controls(settings.value).ok());
        CHECK(input.controls() == profile.controls);
        CHECK(input.gesture_buttons().count(PressButton::next) == 1);
        CHECK(input.gesture_buttons().count(PressButton::enter) == (profile.select_button >= 0 ? 1u : 0u));
        CHECK(input.shutdown().ok());
    }
}
void configured_pair_and_dedicated_back() {
    auto profile = fixture();
    profile.control_port_pins[{1, 14}] = 12;
    Board board(profile);
    CHECK(board.initialize(true).ok());
    std::vector<InputEvent::Kind> actions;
    Inputs input(board, [&](const auto &event) {
        if (event.kind != InputEvent::Kind::key)
            actions.push_back(event.kind);
        return true;
    });
    HostConfiguration config;
    config.controls.emplace();
    config.controls->scheme = ControlScheme::two_button;
    config.controls->pins = {{"next_pin", {1, 14, true}}, {"select_pin", {-1, 13, true}},
                            {"back_pin", {-1, 12, true}}};
    CHECK(input.initialize_configured_controls(config).code == "pin_conflict");
    config.controls->pins.at("back_pin").number = 7;
    CHECK(input.initialize_configured_controls(config).ok());
    CHECK(input.controls() == ControlScheme::two_button && input.has_back_button());
    input.set_session(1);
    CHECK(input.configure_gestures(GestureConfiguration{}, [](const auto &) { return true; }).ok());
    input_double::levels[7] = input_double::levels[12] = input_double::levels[13] = 1;
    poll(input, 100);
    input_double::levels[12] = 0;
    poll(input, 200);
    poll(input, 225);
    input_double::levels[13] = 0;
    poll(input, 300);
    poll(input, 325);
    input_double::levels[7] = 0;
    poll(input, 400);
    poll(input, 425);
    input_double::levels[7] = 1;
    poll(input, 450);
    poll(input, 760);
    const std::vector<InputEvent::Kind> expected{InputEvent::Kind::back, InputEvent::Kind::back};
    CHECK(actions == expected);
    input_double::levels[12] = input_double::levels[13] = 1;
    poll(input, 800);
    CHECK(actions == expected);
    CHECK(input.shutdown().ok());
}
void explicit_schemes_validate_before_initializing_controls() {
    auto profile = fixture();
    profile.external_control_pins.insert(profile.external_control_pins.end(), {15, 16, 17, 18, 21});
    profile.pins.push_back({{4}, "touch_irq", "touch", "", false});
    Board board(profile);
    CHECK(board.initialize(true).ok());
    std::vector<InputEvent> actions;
    Inputs input(board, [&](const auto &event) { actions.push_back(event); return true; });
    const std::string yaml =
        "version: 1\ncontrols:\n  scheme: none\nbuttons:\n"
        "  - pin: \"GPIO15!^\"\n    action: back\n";
    auto config = decode_host_configuration(Bytes(yaml.begin(), yaml.end()));
    CHECK(config.ok && config.value.controls && config.value.button_pins.size() == 1);
    auto &pins = config.value.controls->pins;
    pins["back_pin"] = {1, 0, true};
    CHECK(input.initialize_configured_controls(config.value).message.find("unknown port pin") != std::string::npos);
    pins.at("back_pin") = {-1, 4, true};
    CHECK(input.initialize_configured_controls(config.value).message.find("touch_irq") != std::string::npos);
    pins.clear();
    input_double::gpio_error = ESP_FAIL;
    CHECK(!input.initialize_configured_controls(config.value).ok());
    input_double::gpio_error = ESP_OK;
    CHECK(input.initialize_configured_controls(config.value).ok());
    CHECK(input.controls() == ControlScheme::none && input.has_back_button());
    input_double::levels[15] = 1;
    poll(input, 10);
    input_double::levels[15] = 0;
    poll(input, 100);
    poll(input, 125);
    CHECK(!actions.empty() && actions.back().kind == InputEvent::Kind::back);
    input_double::levels[15] = 1;
    CHECK(input.shutdown().ok());

    config.value.buttons.clear();
    config.value.button_pins.clear();
    config.value.controls->scheme = ControlScheme::encoder;
    pins = {{"select_pin", {-1, 6, true}}, {"encoder_a_pin", {-1, 12, false}}};
    CHECK(input.initialize_configured_controls(config.value).message == "controls.encoder_b_pin");
    pins.emplace("encoder_b_pin", ControlPin{-1, 13, true});
    CHECK(input.initialize_configured_controls(config.value).ok() && input.controls() == ControlScheme::encoder);
    CHECK(input.shutdown().ok());

    config.value.controls->scheme = ControlScheme::cross;
    pins = {{"select_pin", {-1, 6, true}}, {"up_pin", {-1, 15, true}}, {"down_pin", {-1, 16, true}},
            {"left_pin", {-1, 17, true}}, {"right_pin", {-1, 18, true}}, {"back_pin", {-1, 21, true}},
            {"encoder_a_pin", {-1, 12, false}}, {"encoder_b_pin", {-1, 13, false}}};
    for (int pin : {6, 15, 16, 17, 18, 21})
        input_double::levels[pin] = 1;
    CHECK(input.initialize_configured_controls(config.value).ok() && input.controls() == ControlScheme::cross);
    CHECK(input.has_back_button());
    poll(input, 1000);
    input_double::levels[17] = 0;
    poll(input, 1100);
    poll(input, 1125);
    CHECK(actions.back().kind == InputEvent::Kind::focus_move &&
          actions.back().direction == InputEvent::Direction::left);
    input_double::levels[17] = 1;
    CHECK(input.shutdown().ok());
}
int main(){explicit_schemes_validate_before_initializing_controls();stock_control_examples_match_profiles();configured_pair_and_dedicated_back();axs_idle_filler_arms_and_releases_touch();gesture_button_capabilities_follow_attached_controls_and_repeat_ownership();configured_directional_special_presses_preserve_their_single_action();configured_double_and_triple_press_open_screen_context();
    wheel_forward_repeat_keeps_precedence_over_special_presses();wheel_defaults_follow_attached_back_button_not_the_scheme_name();gesture_tester_observes_without_dispatching_and_cancels_on_exit();configurable_special_presses_use_debounced_edges_and_exclusive_actions();console_buttons_use_real_gestures_without_gpio_changes();injected_navigation_edges_remain_valid_during_scheduler_debounce_polls();short_click_survives_slow_ui_poll();gesture_classification_is_independent_of_poll_cadence();short_tap_inside_one_stalled_poll_is_not_lost();button_held_at_boot_needs_a_release_before_it_navigates();poll_reports_how_many_events_the_sink_accepted();touch_read_failures_back_off_instead_of_blocking_every_turn();release_is_dispatched_at_the_edge_and_the_bounce_after_it_is_absorbed();touch_interrupt_gates_idle_reads_only_after_it_proves_itself();touch_initialization_protocol_and_failures();onboard_power_key_navigation();onboard_navigation_tap_hold_and_session_fences();touch_release_session_cancel_and_backpressure();buttons_debounce_repeat_and_owner_fences();encoder_full_detents_and_impossible_transition();joystick_neutral_rearm_deadzone_and_adc2_gate();two_button_chord_is_back_and_single_taps_stay_next_and_click();derived_control_scheme_follows_attached_hardware();encoder_rotation_and_push_are_focus_and_activate_in_the_encoder_scheme();directional_buttons_and_stick_are_focus_move_in_the_cross_scheme();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_inputs\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
