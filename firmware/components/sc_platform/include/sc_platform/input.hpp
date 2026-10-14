#pragma once
#include "board.hpp"
#include <esp_adc/adc_oneshot.h>
namespace smoothie_control::platform {
struct TouchCalibration {double xx=1,xy=0,x0=0,yx=0,yy=1,y0=0;};
using InputSink=std::function<bool(InputEvent)>;
struct ButtonConfig {int gpio=-1;bool active_low=true;InputEvent::Kind action=InputEvent::Kind::activate;uint32_t debounce_ms=25,repeat_ms=0;};
struct EncoderConfig {int a=-1,b=-1;unsigned transitions_per_detent=4;bool adjust_mode=false;};
struct JoystickConfig {int x_gpio=-1,y_gpio=-1;int x_min=0,x_center=2048,x_max=4095,y_min=0,y_center=2048,y_max=4095;double deadzone=0.15;};
class Inputs {
    Board& board_;InputSink sink_;TouchCalibration calibration_;i2c_master_dev_handle_t touch_=nullptr;
    struct ButtonState {ButtonConfig config;bool raw=false,stable=false,baseline=false,armed=false;uint64_t changed=0,next_repeat=0;};
    std::vector<ButtonState> buttons_;
    std::optional<EncoderConfig> encoder_;unsigned encoder_previous_=0;int encoder_accumulator_=0;
    std::optional<JoystickConfig> joystick_;adc_oneshot_unit_handle_t adc_=nullptr;
    adc_channel_t x_channel_{},y_channel_{};bool touch_irq_owned_=false;bool pressed_=false,touch_armed_=false,joystick_armed_=false;double last_x_=0,last_y_=0;
    uint32_t session_=0;uint64_t last_touch_=0,last_joystick_=0;
    std::vector<int> claimed_;
    Status claim(int pin);
    void emit(InputEvent event);
public:
    Inputs(Board& board,InputSink sink):board_(board),sink_(std::move(sink)){}
    ~Inputs(){retain_until_detached([this]{return shutdown();});}
    Status initialize_touch();
    void calibration(TouchCalibration value){calibration_=value;}
    Status add_button(const ButtonConfig&);
    Status add_encoder(const EncoderConfig&);
    Status add_joystick(const JoystickConfig&);
    void poll(uint64_t at);
    void set_session(uint32_t session);
    void cancel_touch();
    void focus_changed();
    Status shutdown();
};
}
