#pragma once
#include "board.hpp"
#include "button_edges.hpp"
#include "button_gesture.hpp"
#include <esp_adc/adc_oneshot.h>
#include <freertos/queue.h>
namespace smoothie_control::platform {
struct TouchCalibration {double xx=1,xy=0,x0=0,yx=0,yy=1,y0=0;};
using InputSink=std::function<bool(InputEvent)>;
struct ButtonConfig {int gpio=-1;bool active_low=true;InputEvent::Kind action=InputEvent::Kind::activate;uint32_t debounce_ms=25,repeat_ms=0;bool navigation_gestures=false;bool select_gestures=false;/** Used only by action focus_move (cross control scheme). */InputEvent::Direction direction=InputEvent::Direction::up;};
struct EncoderConfig {int a=-1,b=-1;unsigned transitions_per_detent=4;bool adjust_mode=false;};
struct JoystickConfig {int x_gpio=-1,y_gpio=-1;int x_min=0,x_center=2048,x_max=4095,y_min=0,y_center=2048,y_max=4095;double deadzone=0.15;};
class Inputs {
    Board& board_;InputSink sink_;TouchCalibration calibration_;i2c_master_dev_handle_t touch_=nullptr;
    /**
     * `line` debounces the electrical level. `armed` is false for a button that
     * was held at boot or whose edges were lost, until it is next released.
     * `pressed_at` is the press edge time of the gesture in progress.
     */
    struct ButtonState {
        ButtonState(const ButtonConfig& configured):config(configured){}
        ButtonConfig config;ButtonDebouncer line;bool armed=false;uint64_t next_repeat=0,pressed_at=0;
    };
    std::vector<ButtonState> buttons_;
    // Console buttons have independent levels; never drive or override physical GPIO.
    std::vector<ButtonState> injected_buttons_;
    bool injected_chord_active_=false;
    // Edges are stamped by the GPIO interrupt when they happen; polling only
    // replays them, so gesture timing never depends on the polling cadence.
    ButtonEdgeCapture edges_;
    void poll_buttons(uint64_t at);
    void replay_edge(const ButtonEdge&);
    void sample_button(ButtonState&,bool raw,uint64_t at,bool allow_repeat=true);
    /** Handles a debounced level change. Returns true when a navigation button consumed it. */
    bool settle_button(ButtonState&,uint64_t at);
    void detect_chord(ButtonState& pressed);
    void finish_navigation_press(ButtonState& released);
    uint64_t touch_read_interval_ms() const;
    std::optional<EncoderConfig> encoder_;unsigned encoder_previous_=0;int encoder_accumulator_=0;
    std::optional<JoystickConfig> joystick_;adc_oneshot_unit_handle_t adc_=nullptr;
    adc_channel_t x_channel_{},y_channel_{};bool touch_irq_owned_=false;bool pressed_=false,touch_armed_=false,joystick_armed_=false;double last_x_=0,last_y_=0;
    uint32_t session_=0;uint64_t last_touch_=0,last_joystick_=0,joystick_next_repeat_=0;
    // Control scheme the engine was configured with (spec section 2). none keeps every legacy mapping unchanged.
    ControlScheme controls_=ControlScheme::none;bool chord_active_=false;int joystick_move_=-1;
    bool touch_ready_=false,touch_read_failed_=false;uint32_t touch_error_count_=0;
    std::vector<int> claimed_;
    Status claim(int pin,bool onboard=false);
    /** Delivers an event stamped with the time it physically happened (a button edge), not the poll time. */
    void emit(InputEvent event,uint64_t occurred_at_ms);
    void emit(InputEvent event);
    unsigned admitted_=0;
public:
    Inputs(Board& board,InputSink sink):board_(board),sink_(std::move(sink)){}
    ~Inputs(){retain_until_detached([this]{return shutdown();});}
    /** Scheduler-only virtual BOOT/PWR edges, using the production gesture path. */
    bool inject_button(const std::string& name,bool pressed,uint64_t at);
    /** Abandon held console gestures without generating release actions. */
    void cancel_injected_buttons();
    Status initialize_touch();
    Status initialize_onboard_navigation();
    void calibration(TouchCalibration value){calibration_=value;}
    Status add_button(const ButtonConfig&);
    Status add_encoder(const EncoderConfig&);
    Status add_joystick(const JoystickConfig&);
    /** Scheme implied by what is actually attached: encoder, else directional buttons/joystick (cross), else the board's own scheme. */
    ControlScheme derive_controls() const;
    /** Selects the event mapping; two_button enables the Next+Click chord (back), cross maps the joystick to focus_move. */
    void controls(ControlScheme scheme){controls_=scheme;chord_active_=false;joystick_move_=-1;}
    ControlScheme controls() const {return controls_;}
    /** Samples every attached control once; returns how many events the sink accepted during this call. */
    unsigned poll(uint64_t at);
    void set_session(uint32_t session);
    void cancel_touch();
    void focus_changed();
    Status shutdown();
};
}
