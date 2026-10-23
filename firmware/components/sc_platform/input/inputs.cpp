#include "sc_platform/input.hpp"
#include "sc_platform/debug.hpp"
#include <cmath>
#include <cstring>
#include <esp_log.h>
#include <esp_rom_sys.h>
#include "sdkconfig.h"
namespace smoothie_control::platform {
Status Inputs::configure_gestures(const GestureConfiguration& configuration,GestureSink sink){
    for(const auto& button:configuration.bindings){
        if(std::size_t(button.first)>=std::size_t(PressButton::count))return Status::failure("gesture_settings_invalid","Unknown button role");
        for(const auto& binding:button.second)if(binding.first==PressGesture::single||std::size_t(binding.first)>std::size_t(PressGesture::triple)||!validate_gesture_action(binding.second))return Status::failure("gesture_settings_invalid","Invalid special press binding");
    }
    if(configuration.version!=1||!sink||!press_recognizer_.configure(configuration.timing))
        return Status::failure("gesture_settings_invalid","Invalid gesture timing, version or action sink");
    cancel_gestures();gesture_configuration_=configuration;gesture_sink_=std::move(sink);
    return {};
}
std::optional<PressButton> Inputs::gesture_role(const ButtonState& button)const{
    if(!gesture_configuration_)return {};
    if(button.config.navigation_gestures)return button.config.select_gestures?PressButton::enter:PressButton::next;
    if(button.config.action==InputEvent::Kind::activate)return PressButton::enter;
    if(button.config.action==InputEvent::Kind::back)return PressButton::back;
    if(button.config.action==InputEvent::Kind::focus_next&&controls_==ControlScheme::two_button)return PressButton::next;
    return {};
}
void Inputs::gesture_edge(ButtonState& button,PressButton role){
    const bool injected=std::any_of(injected_buttons_.begin(),injected_buttons_.end(),[&](const ButtonState& item){return &item==&button;});
    auto& holders=gesture_holders_[role];const int source=button.config.gpio+(injected?128:0);
    const bool was_pressed=!holders.empty();
    if(button.line.stable())holders.insert(source);else holders.erase(source);
    const bool pressed=!holders.empty();
    if(was_pressed!=pressed)deliver_gestures(press_recognizer_.feed({role,pressed,double(button.line.changed_at()),false}));
}
void Inputs::deliver_gestures(const std::vector<RecognizedPress>& presses){
    for(const auto& press:presses){
        if(press.gesture==PressGesture::single){
            InputEvent event;event.source=InputEvent::Source::button;
            event.kind=press.button==PressButton::enter?InputEvent::Kind::activate:press.button==PressButton::back?InputEvent::Kind::back:InputEvent::Kind::focus_next;
            emit(event,uint64_t(press.timestamp));continue;
        }
        const auto defaults=default_gesture_bindings(controls_!=ControlScheme::two_button);
        GestureAction action;
        const auto fallback=defaults.find(press.button);
        if(fallback!=defaults.end()){const auto found=fallback->second.find(press.gesture);if(found!=fallback->second.end())action=found->second;}
        const auto button=gesture_configuration_->bindings.find(press.button);
        if(button!=gesture_configuration_->bindings.end()){const auto found=button->second.find(press.gesture);if(found!=button->second.end())action=found->second;}
        if(action.kind!=GestureAction::Kind::none&&gesture_sink_(std::move(action)))++admitted_;
    }
}
// The CST9217 needs the register address written with a STOP, a short pause, and a separate read; a combined
// repeated-start read returns an invalid report (the manufacturer driver esp_lcd_touch_cst9217 does the same).
static esp_err_t cst9217_read_report(i2c_master_dev_handle_t device, uint8_t *bytes, size_t length, int timeout_ms) {
    const uint8_t report_register[2] = {0xd0, 0x00};
    auto error = i2c_master_transmit(device, report_register, sizeof(report_register), timeout_ms);
    if (error != ESP_OK)
        return error;
    esp_rom_delay_us(2000);
    return i2c_master_receive(device, bytes, length, timeout_ms);
}

void Inputs::emit(InputEvent e) {
    emit(std::move(e), now_ms());
}
void Inputs::emit(InputEvent e, uint64_t occurred_at_ms) {
    // Never later than the dispatch time the sink stamps on the core envelope;
    // the core rejects an input newer than its own event.
    e.timestamp = std::min(occurred_at_ms, now_ms());
    debug_record("input_read",0,uint64_t(e.kind));
    if (sink_(e))
        ++admitted_;
    else
        cancel_touch();
}
Status Inputs::claim(int pin,bool onboard) {
    if (!board_.ready())
        return Status::failure("input_unavailable", "Board resources are not initialized");
    if (pin < 0 || pin > 48 || !GPIO_IS_VALID_GPIO(pin))
        return Status::failure("input_pin_invalid", "Invalid external control pin");
    for (const auto &r : board_.profile().pins)
        if (r.pin.domain == PinDomain::gpio && r.pin.number == pin &&
            !(onboard && ((board_.profile().navigation_button==pin && r.role=="boot_strap_button") ||
                          (board_.profile().select_button==pin && r.role=="battery_key"))))
            return Status::failure("pin_conflict", r.role);
    if (std::find(claimed_.begin(), claimed_.end(), pin) != claimed_.end())
        return Status::failure("pin_conflict", "External control already owns pin");
    const auto &available = board_.profile().external_control_pins;
    if (!(onboard && (board_.profile().navigation_button==pin || board_.profile().select_button==pin)) &&
        std::find(available.begin(), available.end(), pin) == available.end())
        return Status::failure("input_pin_unqualified",
                               "Selected profile has no verified external control attachment on this pin");
    claimed_.push_back(pin);
    return {};
}
Status Inputs::initialize_onboard_navigation() {
    const int pin=board_.profile().navigation_button;
    if(pin<0)return {"input_unavailable","Profile has no readable onboard navigation button"};
    auto status=claim(pin,true);
    if(!status.ok())return status;
    gpio_config_t gpio{};
    gpio.pin_bit_mask=1ULL<<pin;gpio.mode=GPIO_MODE_INPUT;gpio.pull_up_en=GPIO_PULLUP_ENABLE;
    status=idf_status(gpio_config(&gpio),"onboard navigation button");
    if(!status.ok())return status; // Retain claimed pin for checked shutdown.
    ButtonConfig config;config.gpio=pin;config.navigation_gestures=true;
    buttons_.push_back({config});
    status=edges_.attach(pin);
    if(!status.ok())return status;
    ESP_LOGI("sc_input","BOOT navigation: tap next, hold 0.6-1.5s select, hold 1.5s back; action on release");
    const int select_pin=board_.profile().select_button;
    if(select_pin>=0) {
        status=claim(select_pin,true);
        if(!status.ok())return status;
        gpio.pin_bit_mask=1ULL<<select_pin;
        status=idf_status(gpio_config(&gpio),"onboard PWR navigation button");
        if(!status.ok())return status;
        ButtonConfig select;select.gpio=select_pin;select.navigation_gestures=true;select.select_gestures=true;
        buttons_.push_back({select});
        status=edges_.attach(select_pin);
        if(!status.ok())return status;
        ESP_LOGI("sc_input","PWR navigation: tap select, hold 1.5s back; GPIO7 power control remains unclaimed");
    }
    return {};
}
Status Inputs::initialize_touch() {
    const auto &p = board_.profile();
    if (p.touch != Presence::present || !board_.touch_bus())
        return Status::failure("input_unavailable", "Touch wiring not established");
    if(touch_)return {"input_already_initialized","Touch device already owned"};
    // The manufacturer resets touch after LCD initialization, immediately
    // before reading identity; the board's earlier shared reset is insufficient
    // if the controller has entered its default automatic sleep meanwhile.
    { // The CST9217 drives INT low for ~24 ms after reset release and is ready ~65 ms later (measured), so the
      // manufacturer's 50 ms is too short for a warm reset; wait 150 ms before the first read.
        auto r=board_.set_pin(p.touch_reset,true);if(!r.ok())return r;
        vTaskDelay(pdMS_TO_TICKS(15));
        r=board_.set_pin(p.touch_reset,false);if(!r.ok())return r;
        vTaskDelay(pdMS_TO_TICKS(150));
    }
    i2c_device_config_t c{};
    c.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    c.device_address = p.touch_address;
    c.scl_speed_hz = 400000;
    auto s = idf_status(i2c_master_bus_add_device(board_.touch_bus(), &c, &touch_), "CST816 attach");
    if (!s.ok())
        return s;
    if (p.touch_kind == TouchKind::cst9217) {
        // CST9217: 16-bit big-endian register 0xD000 holds the report (protocol per waveshare esp_lcd_touch_cst9217,
        // Apache-2.0); a successful read proves the controller answers. Coordinates are mapped in poll().
        uint8_t report[7]{};
        s=idf_status(cst9217_read_report(touch_,report,sizeof(report),20),"CST9217 report read");
        if(!s.ok()){
            ESP_LOGE("sc_input","%s (address 0x%02x acknowledgement: %s)",s.message.c_str(),p.touch_address,
                esp_err_to_name(i2c_master_probe(board_.touch_bus(),p.touch_address,50)));
            return s;
        }
        ESP_LOGI("sc_input","CST9217 answers at 0x%02x; report ack byte 0x%02x",p.touch_address,unsigned(report[6]));
    } else {
    // Original manufacturer CST816.c reads identity at 0xA7 and writes
    // AutoSleep_REG (0xFE) = 1 for continuous polling. Without this the
    // controller can sleep while the UI waits for its first idle sample.
    const uint8_t identity_register=0xa7;uint8_t identity=0;
    s=idf_status(i2c_master_transmit_receive(touch_,&identity_register,1,&identity,1,50),"CST816 identity");
    if(!s.ok()) {
        ESP_LOGE("sc_input","%s; retrying documented bus at 100 kHz",s.message.c_str());
        const auto acknowledgement=i2c_master_probe(board_.touch_bus(),p.touch_address,50);
        ESP_LOGI("sc_input","Touch address 0x%02x acknowledgement: %s; SDA%d=%d SCL%d=%d IRQ%d=%d",
            p.touch_address,esp_err_to_name(acknowledgement),p.touch_sda,gpio_get_level(gpio_num_t(p.touch_sda)),
            p.touch_scl,gpio_get_level(gpio_num_t(p.touch_scl)),p.touch_irq,gpio_get_level(gpio_num_t(p.touch_irq)));
        const auto detached=idf_status(i2c_master_bus_rm_device(touch_),"CST816 retry detach");
        if(!detached.ok())return detached;
        touch_=nullptr;c.scl_speed_hz=100000;
        s=idf_status(i2c_master_bus_add_device(board_.touch_bus(),&c,&touch_),"CST816 standard-mode attach");
        if(!s.ok())return s;
        s=idf_status(i2c_master_transmit_receive(touch_,&identity_register,1,&identity,1,50),"CST816 standard-mode identity");
        if(!s.ok()){ESP_LOGE("sc_input","%s",s.message.c_str());return s;}
    }
    const uint8_t awake[]={0xfe,1};
    s=idf_status(i2c_master_transmit(touch_,awake,sizeof(awake),50),"CST816 disable automatic sleep");
    if(!s.ok()){ESP_LOGE("sc_input","%s",s.message.c_str());return s;}
    ESP_LOGI("sc_input","CST816 identity 0x%02x; continuous polling configured",unsigned(identity));
    }
    gpio_config_t gpio{};
    gpio.pin_bit_mask = 1ULL << p.touch_irq;
    gpio.mode = GPIO_MODE_INPUT;
    // The interrupt only counts falling edges and wakes the scheduler; no ISR may call into core or LVGL, and the
    // register state is still read by poll(). Failing to attach merely keeps the 10 ms polling.
    touch_irq_owned_ = true;
    touch_irq_listening_=touch_irq_trusted_=touch_contact_=false;
    touch_activity_seen_=edges_.activity_edges();
    s=idf_status(gpio_config(&gpio), "touch interrupt input");
    touch_ready_=s.ok();
    if(touch_ready_) {
        const auto listening=edges_.attach_activity(p.touch_irq);
        touch_irq_listening_=listening.ok();
        if(!listening.ok())ESP_LOGW("sc_input","Touch interrupt not attached (%s); polling every read interval",listening.message.c_str());
    }
    return s;
}
Status Inputs::add_button(const ButtonConfig &config) {
    auto s = claim(config.gpio);
    if (!s.ok())
        return s;
    gpio_config_t c{};
    c.pin_bit_mask = 1ULL << config.gpio;
    c.mode = GPIO_MODE_INPUT;
    c.pull_up_en = config.active_low ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
    c.pull_down_en = config.active_low ? GPIO_PULLDOWN_DISABLE : GPIO_PULLDOWN_ENABLE;
    s = idf_status(gpio_config(&c), "button GPIO");
    if (!s.ok())
        return s;
    buttons_.push_back({config});
    return edges_.attach(config.gpio);
}
Status Inputs::add_encoder(const EncoderConfig &c) {
    if (encoder_ || c.transitions_per_detent == 0 || c.transitions_per_detent > 16)
        return Status::failure("input_config_invalid", "Encoder detents");
    auto s = claim(c.a);
    if (!s.ok())
        return s;
    s = claim(c.b);
    if (!s.ok()) {
        claimed_.pop_back();
        return s;
    }
    gpio_config_t gpio{};
    gpio.pin_bit_mask = (1ULL << c.a) | (1ULL << c.b);
    gpio.mode = GPIO_MODE_INPUT;
    gpio.pull_up_en = GPIO_PULLUP_ENABLE;
    s = idf_status(gpio_config(&gpio), "encoder GPIO");
    if (!s.ok())
        return s;
    encoder_ = c;
    encoder_previous_ = (gpio_get_level(gpio_num_t(c.a)) << 1) | gpio_get_level(gpio_num_t(c.b));
    return {};
}
#if CONFIG_SC_BOARD_EMULATED
// The ADC driver self-calibrates at boot against hardware QEMU does not model, so the emulated board has no joystick.
Status Inputs::add_joystick(const JoystickConfig &) {
    return Status::failure("input_unavailable", "Joystick is not emulated");
}
#else
Status Inputs::add_joystick(const JoystickConfig &c) {
    if (joystick_ || c.x_min >= c.x_center || c.x_center >= c.x_max || c.y_min >= c.y_center || c.y_center >= c.y_max ||
        c.deadzone < 0 || c.deadzone >= 1)
        return Status::failure("input_config_invalid", "Joystick calibration");
    adc_unit_t x_unit{}, y_unit{};
    auto s = idf_status(adc_oneshot_io_to_channel(c.x_gpio, &x_unit, &x_channel_), "joystick X channel");
    if (!s.ok())
        return s;
    s = idf_status(adc_oneshot_io_to_channel(c.y_gpio, &y_unit, &y_channel_), "joystick Y channel");
    if (!s.ok())
        return s;
    if (x_unit != ADC_UNIT_1 || y_unit != ADC_UNIT_1)
        return Status::failure("input_unavailable", "Joystick requires ADC1, avoiding Wi-Fi ADC2 ownership");
    s = claim(c.x_gpio);
    if (!s.ok())
        return s;
    s = claim(c.y_gpio);
    if (!s.ok()) {
        claimed_.pop_back();
        return s;
    }
    adc_oneshot_unit_init_cfg_t init{};
    init.unit_id = ADC_UNIT_1;
    s = idf_status(adc_oneshot_new_unit(&init, &adc_), "joystick ADC");
    if (!s.ok()) {
        claimed_.resize(claimed_.size() - 2);
        return s;
    }
    adc_oneshot_chan_cfg_t channel{};
    channel.atten = ADC_ATTEN_DB_12;
    channel.bitwidth = ADC_BITWIDTH_DEFAULT;
    s = idf_status(adc_oneshot_config_channel(adc_, x_channel_, &channel), "joystick X configure");
    if (s.ok())
        s = idf_status(adc_oneshot_config_channel(adc_, y_channel_, &channel), "joystick Y configure");
    if (!s.ok())
        return s;
    // retain partial ADC/pin ownership for checked teardown
    joystick_ = c;
    return {};
}
#endif
ControlScheme Inputs::derive_controls() const {
    // An attached focus-mode encoder rotates focus exactly like the encoder scheme; an adjust-mode encoder emits
    // `adjust`, so it must not advertise rotate hints.
    if (encoder_ && !encoder_->adjust_mode)
        return ControlScheme::encoder;
    // Directional buttons or a joystick are spatial: the cross scheme sends focus_move for them.
    if (joystick_)
        return ControlScheme::cross;
    for (const auto &b : buttons_)
        if (b.config.action == InputEvent::Kind::focus_move)
            return ControlScheme::cross;
    const auto declared = board_.profile().controls;
    if (declared == ControlScheme::two_button) {
        // Next and Click are the two onboard navigation buttons; with fewer registered the chord cannot exist.
        unsigned navigation = 0;
        for (const auto &b : buttons_)
            navigation += b.config.navigation_gestures ? 1 : 0;
        return navigation >= 2 ? ControlScheme::two_button : ControlScheme::none;
    }
    return declared;
}
void Inputs::cancel_touch() {
    if (!pressed_)
        return;
    pressed_ = false;
    InputEvent e;
    e.kind = InputEvent::Kind::pointer_cancel;
    e.source = InputEvent::Source::touch;
    e.timestamp = now_ms();
    sink_(e);
}
void Inputs::set_session(uint32_t session) {
    if (session == session_)
        return;
    cancel_touch();
    session_ = session;
    cancel_injected_buttons();
    edges_.discard();
    encoder_accumulator_ = 0;
    touch_armed_ = false;
    joystick_armed_ = false;
    joystick_move_ = -1;
    chord_active_ = false;
    if (encoder_)
        encoder_previous_ = (gpio_get_level(gpio_num_t(encoder_->a)) << 1) | gpio_get_level(gpio_num_t(encoder_->b));
    for (auto &b : buttons_) {
        b.line.rebaseline();
        b.armed = false;
        b.next_repeat = 0;
    }
}
void Inputs::focus_changed() {
    cancel_gestures();
    encoder_accumulator_ = 0;
    // A held cross direction repeats through the engine gate; only the legacy joystick path is fenced per focus move.
    if (controls_ != ControlScheme::cross)
        joystick_armed_ = false;
    for(auto& button:injected_buttons_){
        button.armed=button.line.seeded()&&!button.line.raw()&&!button.line.stable();
        button.next_repeat=0;
    }
    for (auto &button : buttons_) {
        // A release gesture itself can move focus. Only a held or unobserved
        // button needs fencing; disarming an already released button would
        // swallow its next independent press after every navigation step.
        button.armed = button.line.seeded() && !button.line.raw() && !button.line.stable();
        button.next_repeat = 0;
    }
}
uint64_t Inputs::touch_read_interval_ms() const {
    // A healthy controller is read every 10 ms. A failing read can occupy the
    // scheduler for its whole 10 ms I2C timeout, so after a short burst of
    // retries (to ride out one glitch) the retry rate drops to 5 per second.
    // Recovery is noticed at the next retry and restores the full rate.
    constexpr uint32_t fast_retries = 2;
    constexpr uint64_t healthy_interval_ms = 10, degraded_interval_ms = 200;
    return touch_error_count_ < fast_retries ? healthy_interval_ms : degraded_interval_ms;
}
uint64_t Inputs::touch_next_read_at(uint64_t at) const {
    if(!touch_idle_gated())return last_touch_ + touch_read_interval_ms();
    // An idle controller is read when its interrupt fired since the last read. The slow read is only a safety net
    // for a missed edge, so an INT line that stops working costs latency, never a lost touch.
    constexpr uint64_t idle_safety_interval_ms = 100;
    return edges_.activity_edges() != touch_activity_seen_ ? at : last_touch_ + idle_safety_interval_ms;
}
unsigned Inputs::poll(uint64_t at) {
    admitted_ = 0;
    if (touch_ready_ && touch_ && at >= touch_next_read_at(at)) {
        last_touch_ = at;
        const uint32_t activity = edges_.activity_edges();
        uint8_t reg = 2, bytes[10]{};
        const bool cst9217 = board_.profile().touch_kind == TouchKind::cst9217;
        auto error = cst9217 ? cst9217_read_report(touch_, bytes, 10, 10)
                             : i2c_master_transmit_receive(touch_, &reg, 1, bytes, 5, 10);
        if (cst9217 && error == ESP_OK && bytes[6] != 0xab)
            error = ESP_ERR_INVALID_RESPONSE; // Report not valid (controller busy); treat like a failed read.
        if (error != ESP_OK) {
            ++touch_error_count_;
            if(!touch_read_failed_)
                ESP_LOGI("sc_input","Touch read failed: %s; cancelling contact",esp_err_to_name(error));
            touch_read_failed_=true;
            touch_contact_=false;
            cancel_touch();
        } else {
            if(touch_read_failed_)ESP_LOGI("sc_input","Touch reads recovered after %u failures",unsigned(touch_error_count_));
            touch_read_failed_=false;touch_error_count_=0;
            // CST9217 report: finger count in byte 5, first point status 6 = down, X/Y 12 bit packed in bytes 1..3.
            const unsigned fingers = cst9217 ? ((bytes[5] & 0x7f) && (bytes[0] & 0x0f) == 0x06 ? 1u : 0u) : (bytes[0] & 0x0f);
            // Interrupt-gated reads are earned: a new contact must have raised INT since the previous read, otherwise
            // the line is not trusted and the controller keeps being polled.
            if (fingers && !touch_contact_)
                touch_irq_trusted_ = touch_irq_listening_ && activity != touch_activity_seen_;
            touch_contact_ = fingers > 0;
            touch_activity_seen_ = activity;
            int raw_x = ((bytes[1] & 15) << 8) | bytes[2], raw_y = ((bytes[3] & 15) << 8) | bytes[4];
            if (cst9217) {
                const int controller_x = (bytes[1] << 4) | (bytes[3] >> 4), controller_y = (bytes[2] << 4) | (bytes[3] & 0x0f);
                // Board orientation from the manufacturer demo: swap_xy then mirror_y.
                raw_x = controller_y;
                raw_y = board_.profile().height - 1 - controller_x;
            }
            const double x = calibration_.xx * raw_x + calibration_.xy * raw_y + calibration_.x0;
            const double y = calibration_.yx * raw_x + calibration_.yy * raw_y + calibration_.y0;
            const auto &p = board_.profile();
            const double dx = x - p.width / 2.0, dy = y - p.height / 2.0;
            bool inside =
                x >= 0 && x < p.width && y >= 0 && y < p.height &&
                (!p.round_panel || dx * dx + dy * dy <= p.width * p.width / 4.0);
            if (!fingers)
                touch_armed_ = true;
            if (!fingers && pressed_) {
                InputEvent e;
                e.kind = InputEvent::Kind::pointer_up;
                e.source = InputEvent::Source::touch;
                e.x = last_x_;
                e.y = last_y_;
                pressed_ = false;
                ESP_LOGI("sc_input","Touch release at %.0f,%.0f",e.x,e.y);
                emit(e);
            } else if (touch_armed_ && fingers == 1 && inside && (!pressed_ || x != last_x_ || y != last_y_)) {
                InputEvent e;
                e.kind = pressed_ ? InputEvent::Kind::pointer_move : InputEvent::Kind::pointer_down;
                e.source = InputEvent::Source::touch;
                e.x = x;
                e.y = y;
                pressed_ = true;
                last_x_ = x;
                last_y_ = y;
                if(e.kind==InputEvent::Kind::pointer_down)ESP_LOGI("sc_input","Touch press at %.0f,%.0f",x,y);
                emit(e);
            } else if (fingers != 1 || !inside)
                cancel_touch();
        }
    }
    poll_buttons(at);
    for(auto& button:injected_buttons_)sample_button(button,button.line.raw(),std::max(at,button.line.changed_at()),false);
    if(gesture_configuration_)deliver_gestures(press_recognizer_.tick(double(at)));
    if (encoder_) {
        unsigned next = (gpio_get_level(gpio_num_t(encoder_->a)) << 1) | gpio_get_level(gpio_num_t(encoder_->b));
        static constexpr int8_t transitions[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
        if ((next ^ encoder_previous_) == 3)
            encoder_accumulator_ = 0;
        else
            encoder_accumulator_ += transitions[(encoder_previous_ << 2) | next];
        encoder_previous_ = next;
        if (std::abs(encoder_accumulator_) >= int(encoder_->transitions_per_detent)) {
            InputEvent e;
            e.kind = encoder_->adjust_mode
                         ? InputEvent::Kind::adjust
                         : (encoder_accumulator_ > 0 ? InputEvent::Kind::focus_next : InputEvent::Kind::focus_previous);
            e.source = InputEvent::Source::encoder;
            e.delta = encoder_accumulator_ > 0 ? 1 : -1;
            encoder_accumulator_ = 0;
            emit(e);
        }
    }
    if (joystick_ && at - last_joystick_ >= 50) {
        last_joystick_ = at;
        int x = 0, y = 0;
#if CONFIG_SC_BOARD_EMULATED
        return admitted_;
#else
        if (adc_oneshot_read(adc_, x_channel_, &x) != ESP_OK || adc_oneshot_read(adc_, y_channel_, &y) != ESP_OK)
            return admitted_;
#endif
        auto axis = [](int v, int lo, int center, int hi, double dz) {
            double value = std::clamp(double(v - center) / (v < center ? center - lo : hi - center), -1.0, 1.0);
            return std::abs(value) <= dz ? 0.0 : std::copysign((std::abs(value) - dz) / (1 - dz), value);
        };
        InputEvent e;
        e.kind = InputEvent::Kind::joystick;
        e.source = InputEvent::Source::joystick;
        e.x = axis(x, joystick_->x_min, joystick_->x_center, joystick_->x_max, joystick_->deadzone);
        e.y = axis(y, joystick_->y_min, joystick_->y_center, joystick_->y_max, joystick_->deadzone);
        if (e.x == 0 && e.y == 0)
            joystick_armed_ = true;
        if (controls_ == ControlScheme::cross) {
            // Spatial focus (spec section 2): the dominant axis past the same 0.5 threshold the core uses becomes one of
            // four focus_move directions; a held stick repeats, the core's repeat gate applies its 350/80 ms timing.
            int move = -1;
            if (std::max(std::abs(e.x), std::abs(e.y)) > 0.5)
                move = std::abs(e.y) >= std::abs(e.x) ? int(e.y < 0 ? InputEvent::Direction::up : InputEvent::Direction::down)
                                                     : int(e.x < 0 ? InputEvent::Direction::left : InputEvent::Direction::right);
            const bool changed = move != joystick_move_;
            joystick_move_ = move;
            if (move >= 0 && joystick_armed_ && (changed || at >= joystick_next_repeat_)) {
                InputEvent step;
                step.kind = InputEvent::Kind::focus_move;
                step.source = InputEvent::Source::joystick;
                step.direction = InputEvent::Direction(move);
                step.repeat = !changed;
                joystick_next_repeat_ = at + (changed ? 350 : 100);
                emit(step);
            }
        } else if (joystick_armed_)
            emit(e);
    }
    return admitted_;
}

void Inputs::register_deadlines(uint64_t at,WakeDeadlines& deadlines) const {
    if(gesture_configuration_){const auto deadline=press_recognizer_.deadline();if(deadline)deadlines.add(uint64_t(*deadline));}
    if(edges_.pending()) {deadlines.add(at);return;}
    // Encoders are sampled by level and have no interrupt, so they keep the scheduler turning at the old 2 ms rate.
    constexpr uint64_t encoder_sample_ms = 2;
    if(encoder_)deadlines.add(at + encoder_sample_ms);
    if(touch_ready_&&touch_)deadlines.add(touch_next_read_at(at));
    if(joystick_)deadlines.add(last_joystick_+50);
    const auto add_button=[&](const ButtonState& b,bool repeats) {
        if(!b.line.seeded())return;
        if(b.line.raw()!=b.line.stable())deadlines.add(b.line.changed_at()+b.config.debounce_ms);
        else if(repeats&&b.line.stable()&&b.armed&&b.config.repeat_ms)deadlines.add(b.next_repeat);
    };
    for(const auto& b:buttons_)add_button(b,true);
    for(const auto& b:injected_buttons_)add_button(b,false);
}
bool Inputs::inject_button(const std::string& name,bool pressed,uint64_t at) {
    if(name!="boot" && name!="pwr")return false;
    if(injected_buttons_.empty()) {
        injected_buttons_.reserve(2);
        for(unsigned i=0;i<2;++i) {
            ButtonConfig config;config.gpio=i?board_.profile().select_button:board_.profile().navigation_button;
            config.navigation_gestures=true;config.select_gestures=i==1;
            injected_buttons_.emplace_back(config);
            sample_button(injected_buttons_.back(),false,at,false);
        }
    }
    // Settle earlier edges before applying this edge, exactly as GPIO replay does.
    for(auto& button:injected_buttons_)sample_button(button,button.line.raw(),at,false);
    auto& button=injected_buttons_[name=="boot"?0:1];
    sample_button(button,pressed,at,false);
    return true;
}
void Inputs::cancel_injected_buttons() {
    cancel_gestures();
    injected_buttons_.clear();
    injected_chord_active_=false;
}
void Inputs::poll_buttons(uint64_t at) {
    if(edges_.take_overflow()) {
        cancel_gestures();
        for(auto& button:buttons_){button.line.rebaseline();button.armed=false;}
        chord_active_=false;
        ESP_LOGE("sc_input","Button edge queue overflow; release controls to rearm");
    }
    // Only consume the finite batch visible at entry, never chase a noisy pin.
    const unsigned count=edges_.pending();
    for(unsigned i=0;i<count;++i) {
        ButtonEdge edge;
        if(!edges_.pop(edge))break;
        replay_edge(edge);
    }
    for(auto& button:buttons_) {
        // Do not sample an electrical level ahead of a pending timestamped edge.
        if(edges_.pending())break;
        sample_button(button,gpio_get_level(gpio_num_t(button.config.gpio))!=button.config.active_low,std::max(at,button.line.changed_at()));
    }
}
void Inputs::replay_edge(const ButtonEdge& edge) {
    // First let every other button's pending debounce settle up to this edge's
    // time, so events leave in the order the edges happened.
    for(auto& button:buttons_)
        if(button.line.seeded() && edge.at>=button.line.changed_at())
            sample_button(button,button.line.raw(),edge.at,false);
    for(auto& button:buttons_)
        if(button.config.gpio==edge.pin && (!button.line.seeded() || edge.at>=button.line.changed_at()))
            sample_button(button,edge.level!=button.config.active_low,edge.at,false);
}

void Inputs::sample_button(ButtonState& b,bool raw,uint64_t at,bool allow_repeat) {
    const auto observation=b.line.observe(raw,at,b.config.debounce_ms,b.config.immediate_release);
    if(observation.seeded_now) {
        if(b.config.navigation_gestures)ESP_LOGI("sc_input","Navigation GPIO%d baseline: %s",b.config.gpio,raw?"pressed":"released");
        // A button already held when observation starts must be released before it can navigate.
        b.armed=!raw;
        return;
    }
    if(observation.raw_changed && b.config.navigation_gestures)
        ESP_LOGI("sc_input","Navigation GPIO%d signal: %s",b.config.gpio,raw?"pressed":"released");
    if(observation.settled && settle_button(b,at))
        return;
    if (allow_repeat && !gesture_role(b) && b.line.stable() && b.armed && b.config.repeat_ms && at >= b.next_repeat) {
        // The first repeat respects the frozen 350 ms delay. Delayed polls
        // emit one repeat, never a burst replay of missed operator inputs.
        b.next_repeat = at + b.config.repeat_ms;
        InputEvent e;
        e.kind = b.config.action;
        e.source = InputEvent::Source::button;
        e.direction = b.config.direction;
        e.repeat = true;
        emit(e);
    }
}
bool Inputs::settle_button(ButtonState& b,uint64_t at) {
    // The level became stable at the edge that started the settle interval.
    const uint64_t edge_at=b.line.changed_at();
    b.next_repeat = at + 350;
    InputEvent key;
    key.kind = InputEvent::Kind::key;
    key.source = InputEvent::Source::button;
    key.key = std::to_string(b.config.gpio);
    key.pressed = b.line.stable();
    emit(key,edge_at);
    if(const auto role=gesture_role(b)){
        if(b.line.stable()&&b.armed&&b.config.navigation_gestures&&controls_==ControlScheme::two_button)detect_chord(b);
        const bool injected=std::any_of(injected_buttons_.begin(),injected_buttons_.end(),[&](const ButtonState& item){return &item==&b;});
        bool& chord=injected?injected_chord_active_:chord_active_;
        if(b.armed&&!chord)gesture_edge(b,*role);
        if(!b.line.stable()){
            b.armed=true;
            const auto& group=injected?injected_buttons_:buttons_;
            if(chord&&std::none_of(group.begin(),group.end(),[](const ButtonState& item){return item.config.navigation_gestures&&item.line.stable();}))chord=false;
        }
        return true;
    }
    if(b.config.navigation_gestures) {
        if(b.line.stable() && b.armed)b.pressed_at=edge_at;
        if(b.line.stable() && b.armed && controls_==ControlScheme::two_button)
            detect_chord(b);
        if(!b.line.stable())
            finish_navigation_press(b);
        return true;
    }
    if (!b.line.stable())
        b.armed = true;
    if (b.line.stable() && b.armed) {
        InputEvent action;
        action.kind = b.config.action;
        action.source = InputEvent::Source::button;
        action.direction = b.config.direction;
        emit(action,edge_at);
    }
    return false;
}
void Inputs::detect_chord(ButtonState& pressed) {
    // Two-button chord (spec section 2): Next and Click held together are Back. It fires when the
    // second button goes down; neither single event is sent for the chord, and it stays silent until
    // every chord button has been released (control_scheme.ts ControlsInput).
    auto& group=std::any_of(injected_buttons_.begin(),injected_buttons_.end(),[&](const ButtonState& b){return &b==&pressed;})?injected_buttons_:buttons_;
    const bool other_held=std::any_of(group.begin(),group.end(),[&](const ButtonState& other){
        return &other!=&pressed && other.config.navigation_gestures && other.line.seeded() && other.line.stable() && other.armed;});
    bool& chord_latched=(&group==&injected_buttons_)?injected_chord_active_:chord_active_;
    if(!other_held||chord_latched)return;
    chord_latched=true;
    cancel_gestures();
    InputEvent chord;chord.kind=InputEvent::Kind::back;chord.source=InputEvent::Source::button;
    ESP_LOGI("sc_input","Two-button chord: back");
    emit(chord,pressed.line.changed_at());
}
void Inputs::finish_navigation_press(ButtonState& released) {
    const uint64_t released_at=released.line.changed_at();
    auto& group=std::any_of(injected_buttons_.begin(),injected_buttons_.end(),[&](const ButtonState& b){return &b==&released;})?injected_buttons_:buttons_;
    bool& chord_latched=(&group==&injected_buttons_)?injected_chord_active_:chord_active_;
    if(released.armed && !chord_latched) {
        // Hold time is release edge minus press edge: poll timing cannot change the gesture.
        const uint64_t held=released_at>released.pressed_at?released_at-released.pressed_at:0;
        const auto gesture=classify_button_hold(held,released.config.select_gestures);
        InputEvent action;action.source=InputEvent::Source::button;
        switch(gesture) {
            case ButtonGesture::back:action.kind=InputEvent::Kind::back;break;
            case ButtonGesture::activate:action.kind=InputEvent::Kind::activate;break;
            case ButtonGesture::focus_next:action.kind=InputEvent::Kind::focus_next;break;
        }
        ESP_LOGI("sc_input","%s GPIO%d released after %u ms; navigation %s",
            released.config.select_gestures?"PWR":"BOOT",released.config.gpio,unsigned(held),
            gesture==ButtonGesture::back?"back":gesture==ButtonGesture::activate?"select":"next");
        emit(action,released_at);
    }
    released.armed=true;
    if(chord_latched && std::none_of(group.begin(),group.end(),[](const ButtonState& other){
        return other.config.navigation_gestures && other.line.stable();}))
        chord_latched=false;
}
Status Inputs::shutdown() {
    cancel_injected_buttons();
    // Detaching the interrupt service synchronizes all handlers before the queues are freed.
    auto edge_status=edges_.detach();
    if(!edge_status.ok())return edge_status;

    touch_ready_=false;
    touch_irq_listening_=touch_irq_trusted_=touch_contact_=false;
    cancel_touch();
    if (touch_) {
        auto s = idf_status(i2c_master_bus_rm_device(touch_), "touch device release");
        if (!s.ok())
            return s;
        touch_ = nullptr;
    }
    if (touch_irq_owned_) {
        auto s = idf_status(gpio_reset_pin(gpio_num_t(board_.profile().touch_irq)), "touch IRQ release");
        if (!s.ok())
            return s;
        touch_irq_owned_ = false;
    }
#if !CONFIG_SC_BOARD_EMULATED
    if (adc_) {
        auto s = idf_status(adc_oneshot_del_unit(adc_), "joystick ADC release");
        if (!s.ok())
            return s;
        adc_ = nullptr;
    }
#endif
    while (!claimed_.empty()) {
        auto s = idf_status(gpio_reset_pin(gpio_num_t(claimed_.back())), "input GPIO release");
        if (!s.ok())
            return s;
        claimed_.pop_back();
    }
    buttons_.clear();
    encoder_.reset();
    joystick_.reset();
    return {};
}
} // namespace smoothie_control::platform
