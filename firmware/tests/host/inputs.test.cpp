// Execute actual normalization/session fences with explicit peripheral doubles.
// Custom attachment profiles below are test fixtures, not wiring evidence.
#include "sc_platform/input.hpp"
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {Status Board::initialize(bool){ready_=true;touch_bus_=reinterpret_cast<void*>(1);return {};}Status Board::shutdown(){ready_=false;touch_bus_=nullptr;return {};}}
static BoardProfile fixture(){BoardProfile p;p.id="test-only-attachment";p.external_control_pins={6,7,12,13};p.touch=Presence::present;p.touch_irq=4;p.touch_address=0x15;return p;}
static void poll(Inputs& input,uint64_t at){host_time_us=at*1000;input.poll(at);}
static void touch(unsigned fingers,unsigned x,unsigned y){input_double::touch={uint8_t(fingers),uint8_t(x>>8),uint8_t(x),uint8_t(y>>8),uint8_t(y)};}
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
int main(){touch_release_session_cancel_and_backpressure();buttons_debounce_repeat_and_owner_fences();encoder_full_detents_and_impossible_transition();joystick_neutral_rearm_deadzone_and_adc2_gate();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_inputs\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
