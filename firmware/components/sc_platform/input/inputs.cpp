#include "sc_platform/configuration.hpp"
#include "sc_platform/axs15231b_report.hpp"
#include "sc_platform/input.hpp"
#include "sc_platform/debug.hpp"
#include <algorithm>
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
bool Inputs::has_back_button()const{
    return std::any_of(buttons_.begin(),buttons_.end(),[](const ButtonState& button){
        return button.config.action==InputEvent::Kind::back;
    });
}
namespace {
std::optional<PressButton> physical_button_role(const ButtonConfig& button){
    if(button.navigation_gestures)return button.select_gestures?PressButton::enter:PressButton::next;
    if(button.action==InputEvent::Kind::activate)return PressButton::enter;
    if(button.action==InputEvent::Kind::back)return PressButton::back;
    if(button.action==InputEvent::Kind::focus_next)return PressButton::next;
    if(button.action==InputEvent::Kind::focus_previous)return PressButton::previous;
    if(button.action==InputEvent::Kind::focus_move){
        switch(button.direction){
        case InputEvent::Direction::up:return PressButton::up;
        case InputEvent::Direction::down:return PressButton::down;
        case InputEvent::Direction::left:return PressButton::left;
        case InputEvent::Direction::right:return PressButton::right;
        }
    }
    return {};
}
}
std::map<PressButton,std::string> Inputs::gesture_buttons()const{
    std::map<PressButton,std::string> result;
    for(const auto& button:buttons_)if(const auto role=physical_button_role(button.config)){
        const std::string reason=button.config.repeat_ms?"Hold repeat reserves this button; special presses are unavailable":"";
        // A role shared by multiple switches is unavailable if any switch has
        // repeat ownership, rather than advertising inconsistent semantics.
        auto inserted=result.emplace(*role,reason);
        if(!inserted.second&&!reason.empty())inserted.first->second=reason;
    }
    return result;
}
std::optional<PressButton> Inputs::gesture_role(const ButtonState& button)const{
    if(!gesture_configuration_||button.config.repeat_ms)return {};
    const auto role=physical_button_role(button.config);if(!role)return {};
    // Main buttons have defaults. Additional controls arbitrate clicks only
    // after the user assigns extras, preserving immediate ordinary arrows.
    if(*role==PressButton::enter||*role==PressButton::back||*role==PressButton::next||
       gesture_configuration_->bindings.count(*role))return role;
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
        if(gesture_test_sink_){gesture_test_sink_(press);continue;}
        if(press.gesture==PressGesture::single){
            InputEvent event;event.source=InputEvent::Source::button;
            switch(press.button){
            case PressButton::enter:event.kind=InputEvent::Kind::activate;break;
            case PressButton::back:event.kind=InputEvent::Kind::back;break;
            case PressButton::next:event.kind=InputEvent::Kind::focus_next;break;
            case PressButton::previous:event.kind=InputEvent::Kind::focus_previous;break;
            case PressButton::up:event.kind=InputEvent::Kind::focus_move;event.direction=InputEvent::Direction::up;break;
            case PressButton::down:event.kind=InputEvent::Kind::focus_move;event.direction=InputEvent::Direction::down;break;
            case PressButton::left:event.kind=InputEvent::Kind::focus_move;event.direction=InputEvent::Direction::left;break;
            case PressButton::right:event.kind=InputEvent::Kind::focus_move;event.direction=InputEvent::Direction::right;break;
            case PressButton::count:continue;
            }
            emit(event,uint64_t(press.timestamp));continue;
        }
        const auto defaults=default_gesture_bindings(controls_!=ControlScheme::two_button&&has_back_button());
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

// AXS15231B touch (Waveshare 3.49, vendor esp_lcd_axs15231b.c): one fixed 11-byte request, then an 8-byte report whose
// byte 1 is the point count and bytes 2..5 hold point 1 (X and Y, 12 bit). The report is repacked into the CST816 layout
// that poll() already decodes: byte 0 finger count, bytes 1..2 X, bytes 3..4 Y.
static esp_err_t axs15231b_read_report(i2c_master_dev_handle_t device, uint8_t (&report)[8], int timeout_ms) {
    static const uint8_t request[11] = {0xb5, 0xab, 0xa5, 0x5a, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00};
    auto error = i2c_master_transmit(device, request, sizeof(request), timeout_ms);
    if (error != ESP_OK)
        return error;
    return i2c_master_receive(device, report, sizeof(report), timeout_ms);
}

void Inputs::emit(InputEvent e) {
    emit(std::move(e), now_ms());
}
void Inputs::emit(InputEvent e, uint64_t occurred_at_ms) {
    if(gesture_test_sink_&&e.source!=InputEvent::Source::touch&&e.source!=InputEvent::Source::pointer)return;
    // Never later than the dispatch time the sink stamps on the core envelope;
    // the core rejects an input newer than its own event.
    e.timestamp = std::min(occurred_at_ms, now_ms());
    // Every UI action a physical button produced, with the time of the press/release that caused it (value = kind number).
    if(e.source==InputEvent::Source::button&&e.kind!=InputEvent::Kind::key)edges_.log().record('a',-1,e.pressed,uint32_t(e.timestamp),uint32_t(e.kind));
    debug_record("input_read",0,uint64_t(e.kind));
    if (sink_(e))
        ++admitted_;
    else
        cancel_touch();
}
Status Inputs::validate_pin(int pin,bool onboard) const {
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

    return {};
}
Status Inputs::claim(int pin, bool onboard) {
    auto status = validate_pin(pin, onboard);
    if (status.ok())
        claimed_.push_back(pin);
    return status;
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
    if(select_pin==BoardProfile::kPmicKey) {
        // Enable the AXP2101 power-key press/release flags (INTEN2 0x41 bits 0,1: PKEY positive/negative edge); the flags latch without the INT line.
        auto s=board_.pmic_set_bits(0x41,0x03);
        if(!s.ok())return s;
        ButtonConfig select;select.gpio=BoardProfile::kPmicKey;select.navigation_gestures=true;select.select_gestures=true;
        buttons_.push_back({select});
        ESP_LOGI("sc_input","PWR key (AXP2101): tap select, hold 1.5s back");
    } else if(select_pin>=0) {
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
#ifdef ESP_PLATFORM
    // Redundant 5 ms level path beside the interrupts (host tests drive levels by hand and have no such task).
    status=edges_.start_level_poller();
    if(!status.ok())return status;
#endif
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
        if(p.touch_reset.number>=0){ // The CrowPanel resets touch through its board controller during Board::initialize.
        auto r=board_.set_pin(p.touch_reset,true);if(!r.ok())return r;
        vTaskDelay(pdMS_TO_TICKS(15));
        r=board_.set_pin(p.touch_reset,false);if(!r.ok())return r;
        vTaskDelay(pdMS_TO_TICKS(150));}
    }
    i2c_device_config_t c{};
    c.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    c.device_address = p.touch_address;
    c.scl_speed_hz = 400000;
    auto s = idf_status(i2c_master_bus_add_device(board_.touch_bus(), &c, &touch_), "CST816 attach");
    if (!s.ok())
        return s;
    if (p.touch_kind == TouchKind::gt911) {
        // GT911: 16-bit big-endian registers; 0x8140.. holds the product id ("911"). The controller answers at 0x5d or
        // 0x14 depending on how INT was held during reset, so try the other address when the first read fails.
        const uint8_t id_register[2]={0x81,0x40};uint8_t product[4]{};
        s=idf_status(i2c_master_transmit_receive(touch_,id_register,2,product,4,50),"GT911 product id");
        if(!s.ok()&&p.touch_address==0x5d){
            idf_status(i2c_master_bus_rm_device(touch_),"GT911 detach");touch_=nullptr;
            c.device_address=0x14;
            s=idf_status(i2c_master_bus_add_device(board_.touch_bus(),&c,&touch_),"GT911 alternate attach");
            if(s.ok())s=idf_status(i2c_master_transmit_receive(touch_,id_register,2,product,4,50),"GT911 alternate product id");
        }
        if(!s.ok()){ESP_LOGE("sc_input","%s",s.message.c_str());return s;}
        ESP_LOGI("sc_input","GT911 product id %c%c%c%c",product[0],product[1],product[2],product[3]);
    } else if (p.touch_kind == TouchKind::axs15231b) {
        // A successful report read proves the AXS15231B answers at its address; INT and RST are not wired on this board.
        uint8_t probe[8]{};
        s=idf_status(axs15231b_read_report(touch_,probe,20),"AXS15231B report read");
        if(!s.ok()){
            ESP_LOGE("sc_input","%s (address 0x%02x acknowledgement: %s)",s.message.c_str(),p.touch_address,
                esp_err_to_name(i2c_master_probe(board_.touch_bus(),p.touch_address,50)));
            return s;
        }
        ESP_LOGI("sc_input","AXS15231B answers at 0x%02x; idle report points %u",p.touch_address,unsigned(probe[0]));
    } else if (p.touch_kind == TouchKind::ft6336) {
        // FT6336 (FT5x06 protocol): chip id at 0xA3, vendor id at 0xA8. Its default mode already reports continuously,
        // so there is no automatic-sleep write as on the CST816.
        const uint8_t chip_register=0xa3,vendor_register=0xa8;uint8_t chip=0,vendor=0;
        s=idf_status(i2c_master_transmit_receive(touch_,&chip_register,1,&chip,1,50),"FT6336 chip id");
        if(s.ok())s=idf_status(i2c_master_transmit_receive(touch_,&vendor_register,1,&vendor,1,50),"FT6336 vendor id");
        if(!s.ok()){
            ESP_LOGE("sc_input","%s (address 0x%02x acknowledgement: %s)",s.message.c_str(),p.touch_address,
                esp_err_to_name(i2c_master_probe(board_.touch_bus(),p.touch_address,50)));
            return s;
        }
        ESP_LOGI("sc_input","FT6336 chip id 0x%02x vendor id 0x%02x at 0x%02x",unsigned(chip),unsigned(vendor),p.touch_address);
    } else if (p.touch_kind == TouchKind::cst9217) {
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
        { // Vendor read_config: enter command mode (written twice, as the vendor address+data pair) and stay in it.
            const uint8_t command_mode[2]={0xd1,0x01};
            i2c_master_transmit(touch_,command_mode,sizeof(command_mode),20);
            i2c_master_transmit(touch_,command_mode,sizeof(command_mode),20);
            vTaskDelay(pdMS_TO_TICKS(10));
            const uint8_t regs[3][2]={{0xd1,0xfc},{0xd1,0xf8},{0xd2,0x04}};
            for(const auto &reg:regs){uint8_t v[4]{};i2c_master_transmit(touch_,reg,2,20);vTaskDelay(pdMS_TO_TICKS(2));
                i2c_master_receive(touch_,v,4,20);ESP_LOGI("sc_input","CST9217 cfg %02x%02x: %02x %02x %02x %02x",reg[0],reg[1],v[0],v[1],v[2],v[3]);}
        }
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
    if (p.touch_irq < 0) {
        // Some panels do not wire the touch interrupt; the existing poll path still reads touch reports.
        touch_irq_owned_ = touch_irq_listening_ = touch_irq_trusted_ = touch_contact_ = false;
        touch_ready_ = true;
        return {};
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
    auto s = claim(config.gpio, config.onboard);
    if (!s.ok())
        return s;
    gpio_config_t c{};
    c.pin_bit_mask = 1ULL << config.gpio;
    c.mode = GPIO_MODE_INPUT;
    const auto pull = config.pull.value_or(config.active_low ? ControlPull::up : ControlPull::down);
    c.pull_up_en = pull == ControlPull::up ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
    c.pull_down_en = pull == ControlPull::down ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE;
    s = idf_status(gpio_config(&c), "button GPIO");
    if (!s.ok())
        return s;
    buttons_.push_back({config});
    return edges_.attach(config.gpio);
}
namespace {
unsigned encoder_level(const EncoderConfig &config) {
    const auto a = bool(gpio_get_level(gpio_num_t(config.a))) ^ config.invert_a;
    const auto b = bool(gpio_get_level(gpio_num_t(config.b))) ^ config.invert_b;
    return (unsigned(a) << 1) | unsigned(b);
}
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
    for (const auto &[pin, pull] : {std::pair{c.a, c.pull_a}, std::pair{c.b, c.pull_b}}) {
        gpio_config_t gpio{};
        gpio.pin_bit_mask = 1ULL << pin;
        gpio.mode = GPIO_MODE_INPUT;
        gpio.pull_up_en = pull == ControlPull::up ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
        gpio.pull_down_en = pull == ControlPull::down ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE;
        s = idf_status(gpio_config(&gpio), "encoder GPIO");
        if (!s.ok())
            return s;
    }
    encoder_ = c;
    encoder_previous_ = encoder_level(c);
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
Status Inputs::initialize_configured_controls(const HostConfiguration &configuration) {
    if (!configuration.controls_error.ok())
        return configuration.controls_error;
    if (!configuration.controls)
        return Status::failure("configuration_missing", "controls");
    const auto &wiring = *configuration.controls;
    const auto &profile = board_.profile();
    const auto has = [&](const char *name) { return wiring.pins.count(name) != 0; };
    const auto missing = [](const char *name) {
        return Status::failure("configuration_missing", std::string("controls.") + name);
    };
    if (wiring.scheme != ControlScheme::none && !has("select_pin"))
        return missing("select_pin");
    if (wiring.scheme == ControlScheme::two_button && !has("next_pin"))
        return missing("next_pin");
    if ((wiring.scheme == ControlScheme::encoder || has("encoder_b_pin")) && !has("encoder_a_pin"))
        return missing("encoder_a_pin");
    if (has("encoder_a_pin") && !has("encoder_b_pin"))
        return missing("encoder_b_pin");
    if (has("encoder_a_pin") && configuration.encoder)
        return Status::failure("configuration_invalid", "controls.encoder_a_pin: encoder already configured");
    const auto directional = {"up_pin", "down_pin", "left_pin", "right_pin"};
    if (wiring.scheme == ControlScheme::cross && !configuration.joystick)
        for (const auto *name : directional)
            if (!has(name))
                return missing(name);

    std::set<int> used;
    const auto check = [&](int pin, bool onboard, const std::string &field) {
        auto status = validate_pin(pin, onboard);
        if (!status.ok())
            return Status::failure(status.code, field + ": " + status.message);
        if (!used.insert(pin).second)
            return Status::failure("pin_conflict", field + ": GPIO already assigned");
        return Status{};
    };
    const auto resolve = [&](const ControlPin &spec, bool allow_onboard, const std::string &field, ButtonConfig &button) {
        int pin = spec.number;
        if (spec.port >= 0) {
            const auto mapped = profile.control_port_pins.find({spec.port, spec.number});
            if (mapped == profile.control_port_pins.end())
                return Status::failure("input_pin_invalid", field + ": unknown port pin");
            pin = mapped->second;
        }
        button.gpio = pin;
        button.onboard = allow_onboard && (pin == profile.navigation_button || pin == profile.select_button);
        auto status = check(pin, button.onboard, field);
        if (!status.ok())
            return status;
#if CONFIG_IDF_TARGET_ESP32S3
        if (pin == 46 && spec.pull != ControlPull::none)
            return Status::failure("input_pin_invalid", field + ": GPIO46 has no configurable pull");
#endif
        button.active_low = spec.inverted;
        button.pull = spec.pull;
        return Status{};
    };
    auto buttons = configuration.buttons;
    auto encoder = configuration.encoder;
    std::map<std::string, ButtonConfig> resolved;
    for (const auto &[name, spec] : wiring.pins) {
        ButtonConfig button;
        const bool is_button = name != "encoder_a_pin" && name != "encoder_b_pin";
        auto status = resolve(spec, is_button, "controls." + name, button);
        if (!status.ok())
            return status;
        resolved.emplace(name, button);
    }
    for (size_t index = 0; index < buttons.size(); ++index) {
        const auto field = "buttons[" + std::to_string(index) + "]";
        const auto configured = configuration.button_pins.find(index);
        auto status = configured == configuration.button_pins.end()
            ? check(buttons[index].gpio, false, field + ".gpio")
            : resolve(configured->second, true, field + ".pin", buttons[index]);
        if (!status.ok())
            return status;
    }
    if (encoder) {
        auto status = check(encoder->a, false, "encoder.a");
        if (status.ok())
            status = check(encoder->b, false, "encoder.b");
        if (!status.ok())
            return status;
    }
    if (configuration.joystick) {
        auto status = check(configuration.joystick->x_gpio, false, "joystick.x_gpio");
        if (status.ok())
            status = check(configuration.joystick->y_gpio, false, "joystick.y_gpio");
        if (!status.ok())
            return status;
    }
    if (has("encoder_a_pin")) {
        const auto &a = resolved.at("encoder_a_pin");
        const auto &b = resolved.at("encoder_b_pin");
        encoder = EncoderConfig{a.gpio, b.gpio, 4, wiring.scheme != ControlScheme::encoder,
                                *a.pull, *b.pull, a.active_low, b.active_low};
        resolved.erase("encoder_a_pin");
        resolved.erase("encoder_b_pin");
    }
    for (auto &[name, button] : resolved) {
        if (name == "next_pin" || name == "select_pin") {
            button.select_gestures = name == "select_pin";
            button.navigation_gestures = wiring.scheme == ControlScheme::two_button ||
                (wiring.scheme == ControlScheme::none && name == "next_pin" &&
                 button.gpio == profile.navigation_button);
            button.action = button.select_gestures ? InputEvent::Kind::activate : InputEvent::Kind::focus_next;
        } else if (name == "back_pin") {
            button.action = InputEvent::Kind::back;
        } else {
            button.action = InputEvent::Kind::focus_move;
            if (name == "down_pin")
                button.direction = InputEvent::Direction::down;
            else if (name == "left_pin")
                button.direction = InputEvent::Direction::left;
            else if (name == "right_pin")
                button.direction = InputEvent::Direction::right;
        }
        buttons.push_back(button);
    }

    Status status;
    for (const auto &button : buttons) {
        status = add_button(button);
        if (!status.ok())
            break;
    }
    if (status.ok() && encoder)
        status = add_encoder(*encoder);
    if (status.ok() && configuration.joystick)
        status = add_joystick(*configuration.joystick);
    if (!status.ok()) {
        const auto cleanup = shutdown();
        if (!cleanup.ok()) {
            buttons_.clear();
            encoder_.reset();
            joystick_.reset();
            return Status::failure(status.code, status.message + "; input rollback: " + cleanup.message);
        }
        return status;
    }
    controls(wiring.scheme);
    return {};
}
Status Inputs::start_button_level_poller() {
#ifdef ESP_PLATFORM
    if (!buttons_.empty())
        return edges_.start_level_poller();
#endif
    return {};
}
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
    if (board_.profile().touch_kind == TouchKind::axs15231b)
        edges_.log().record('c', -1, false, uint32_t(e.timestamp), touch_error_count_);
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
        encoder_previous_ = encoder_level(*encoder_);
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
        const bool gt911 = board_.profile().touch_kind == TouchKind::gt911;
        bool fresh = true;
        esp_err_t error;
        if (gt911) { // status 0x814e (bit 7 ready, low nibble point count), then point 1 at 0x814f: id, x lo/hi, y lo/hi
            const uint8_t status_register[2]={0x81,0x4e};
            error = i2c_master_transmit_receive(touch_, status_register, 2, bytes, 6, 10);
            if (error == ESP_OK && (bytes[0] & 0x80)) {
                const uint8_t clear[3]={0x81,0x4e,0};
                i2c_master_transmit(touch_, clear, sizeof(clear), 10); // the controller holds the report until cleared
            }
        } else if (board_.profile().touch_kind == TouchKind::axs15231b) {
            uint8_t report[8]{};
            error = axs15231b_read_report(touch_, report, 10);
            if (error == ESP_OK) {
                fresh = decode_axs15231b_report(report, bytes, board_.profile().height, board_.profile().width);
                if (pressed_ && (!fresh || bytes[0] != 1)) {
                    const uint32_t header = (uint32_t(report[0]) << 10) | (uint32_t(report[1]) << 2) | (report[2] >> 6);
                    edges_.log().record('r', -1, fresh, uint32_t(at), header);
                }
            }
        } else
            error = cst9217 ? cst9217_read_report(touch_, bytes, 10, 10)
                            : i2c_master_transmit_receive(touch_, &reg, 1, bytes, 5, 10);
        if (cst9217 && error == ESP_OK && bytes[6] != 0xab) {
            // After the startup configuration read the controller answers idle polls without the 0xab report marker
            // until its first touch. A read that succeeded but carries no marker holds no finger: treat it as an idle
            // report, never as a failed read (failures slow polling to 5 per second and cancel contacts).
            for (uint8_t &b : bytes)
                b = 0;
        }
        { // Trace-visible proof that the touch controller keeps answering, without needing a contact (debug builds).
            static uint32_t reads_ok = 0, reads_failed = 0;
            static uint64_t reported_at = 0;
            (error == ESP_OK ? reads_ok : reads_failed)++;
            if (at >= reported_at + 5000) {
                reported_at = at;
                debug_record("touch_stats", reads_ok, reads_failed);
            }
        }
        if (error != ESP_OK) {
            ++touch_error_count_;
            if(!touch_read_failed_)
                ESP_LOGI("sc_input","Touch read failed: %s; cancelling contact",esp_err_to_name(error));
            touch_read_failed_=true;
            touch_contact_=false;
            cancel_touch();
        } else if (!fresh || (gt911 && !(bytes[0] & 0x80))) {
            // No new report since the last read: the previous contact state still holds.
        } else {
            if(touch_read_failed_)ESP_LOGI("sc_input","Touch reads recovered after %u failures",unsigned(touch_error_count_));
            touch_read_failed_=false;touch_error_count_=0;
            // CST9217 report: finger count in byte 5, first point status 6 = down, X/Y 12 bit packed in bytes 1..3.
            const unsigned fingers = gt911 ? unsigned(bytes[0] & 0x0f) : cst9217 ? ((bytes[5] & 0x7f) && (bytes[0] & 0x0f) == 0x06 ? 1u : 0u) : (bytes[0] & 0x0f);
            // Interrupt-gated reads are earned: a new contact must have raised INT since the previous read, otherwise
            // the line is not trusted and the controller keeps being polled.
            if (fingers && !touch_contact_)
                touch_irq_trusted_ = touch_irq_listening_ && activity != touch_activity_seen_;
            touch_contact_ = fingers > 0;
            touch_activity_seen_ = activity;
            int raw_x = ((bytes[1] & 15) << 8) | bytes[2], raw_y = ((bytes[3] & 15) << 8) | bytes[4];
            if (gt911) {
                raw_x = bytes[2] | (bytes[3] << 8);
                raw_y = bytes[4] | (bytes[5] << 8);
            } else if (cst9217) {
                const int controller_x = (bytes[1] << 4) | (bytes[3] >> 4), controller_y = (bytes[2] << 4) | (bytes[3] & 0x0f);
                // Board orientation from the manufacturer demo: swap_xy then mirror_y.
                raw_x = controller_y;
                raw_y = board_.profile().height - 1 - controller_x;
            } else if (board_.profile().touch_kind == TouchKind::ft6336) {
                // Vendor demo (landscape): swap_xy and mirror_y with x_max 449 / y_max 599, i.e. the controller's X axis
                // (0..449) is the screen's short vertical axis and its Y axis (0..599) runs right to left.
                const int controller_x = std::min<int>(raw_x, board_.profile().height - 1), controller_y = std::min<int>(raw_y, board_.profile().width - 1);
                raw_x = board_.profile().width - 1 - controller_y;
                raw_y = controller_x;
            } else if (board_.profile().touch_kind == TouchKind::axs15231b) {
                // Vendor lvgl_port.c (portrait, Rotated off): the controller's X axis runs along the 640 px long edge and
                // its Y axis along the 172 px short edge, so screen x = controller Y and screen y = 640 - controller X.
                // Without this swap every touch fell outside the 172 px width and was cancelled.
                std::swap(raw_x, raw_y);
                raw_y = board_.profile().height - 1 - raw_y;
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
                if (p.touch_kind == TouchKind::axs15231b)
                    edges_.log().record('t', -1, false, uint32_t(at));
                ESP_LOGI("sc_input","Touch release at %.0f,%.0f",e.x,e.y);
                emit(e);
            } else if (touch_armed_ && fingers == 1 && inside && (!pressed_ || x != last_x_ || y != last_y_)) {
                InputEvent e;
                e.kind = pressed_ ? InputEvent::Kind::pointer_move : InputEvent::Kind::pointer_down;
                e.source = InputEvent::Source::touch;
                if (p.touch_kind == TouchKind::axs15231b) {
                    const auto distance = pressed_ ? std::hypot(x - last_x_, y - last_y_) : 0.0;
                    edges_.log().record(pressed_ ? 'm' : 't', -1, true, uint32_t(at), uint32_t(distance));
                }
                e.x = x;
                e.y = y;
                pressed_ = true;
                last_x_ = x;
                last_y_ = y;
                if(e.kind==InputEvent::Kind::pointer_down)ESP_LOGI("sc_input","Touch press at %.0f,%.0f",x,y);
                emit(e);
            } else if (fingers != 1 || !inside) {
                if (fingers > 1) touch_armed_ = false;
                cancel_touch();
            }
        }
    }
            poll_buttons(at);
    for(auto& button:injected_buttons_)sample_button(button,button.line.raw(),std::max(at,button.line.changed_at()),false);
    if(gesture_configuration_){
        // Debounced edges retain their original GPIO/console timestamps. Hold the
        // recognizer clock at the earliest unsettled navigation edge so routine
        // scheduler polls cannot make that edge stale before it is submitted.
        uint64_t gesture_at=at;
        const auto hold_clock_for_pending_edge=[&](const ButtonState& button){
            if(gesture_role(button)&&button.line.seeded()&&button.line.raw()!=button.line.stable())
                gesture_at=std::min(gesture_at,button.line.changed_at());
        };
        for(const auto& button:buttons_)hold_clock_for_pending_edge(button);
        for(const auto& button:injected_buttons_)hold_clock_for_pending_edge(button);
        deliver_gestures(press_recognizer_.tick(double(gesture_at)));
    }
    if (encoder_) {
        unsigned next = encoder_level(*encoder_);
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
std::string Inputs::button_diagnostics() const {
    std::string text="now_us="+std::to_string(uint32_t(esp_timer_get_time()))+" dropped="+std::to_string(edges_.dropped_edges())+
        " pending="+std::to_string(edges_.pending())+
        " consumed="+std::to_string(consumed_edges_)+" late_gt100ms="+std::to_string(late_edges_)+
        " last_latency_ms="+std::to_string(last_edge_latency_ms_)+" max_latency_ms="+std::to_string(max_edge_latency_ms_)+
        " max_poll_gap_ms="+std::to_string(max_poll_gap_ms_);
    for(const auto& b:buttons_) {
        const int pin=b.config.gpio;
        if(pin<0)continue; // also skips the PMIC key (negative)
        const auto st=edges_.statistics(pin);
        text+=" | g"+std::to_string(pin)+" raw="+std::to_string(gpio_get_level(gpio_num_t(pin)))+
            " stable="+std::to_string(b.line.stable())+" armed="+std::to_string(b.armed)+
            " edges="+std::to_string(st.edges)+" fall="+std::to_string(st.falling)+" rise="+std::to_string(st.rising)+
            " lt1ms="+std::to_string(st.gaps_under_1ms)+" lt5ms="+std::to_string(st.gaps_under_5ms)+
            " lt25ms="+std::to_string(st.gaps_under_25ms)+" min_gap_us="+std::to_string(st.min_gap_us)+
            " last_us="+std::to_string(st.last_edge_us)+" last_level="+std::to_string(st.last_level);
        text+=" recent=";
        for(unsigned i=0;i<EdgeStatistics::recent_count;++i)text+=(i?",":"")+std::to_string(st.recent_gap_us[i])+(st.recent_level[i]?"h":"l");
    }
    text+=" poller_corrections="+std::to_string(edges_.poller_corrections())+" now_ms="+std::to_string(uint32_t(now_ms()))+" "+edges_.log().format_recent();
    return text;
}
void Inputs::poll_buttons(uint64_t at) {
    if(last_poll_at_&&at>last_poll_at_)max_poll_gap_ms_=std::max(max_poll_gap_ms_,at-last_poll_at_);
    last_poll_at_=at;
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
        // Edge-to-consumption latency (ms, value = GPIO): separates ISR/scheduler delay from gesture holdback.
        const uint64_t latency=at>edge.at?at-edge.at:0;
        last_edge_latency_ms_=latency;max_edge_latency_ms_=std::max(max_edge_latency_ms_,latency);
        ++consumed_edges_;if(latency>100)++late_edges_;
        debug_record("button_edge_latency",latency,uint64_t(edge.pin));
        edges_.log().record('e',edge.pin,edge.level,uint32_t(edge.at),uint32_t(latency));
        replay_edge(edge);
    }
    poll_pmic_key(at);
    for(auto& button:buttons_) {
        // Do not sample an electrical level ahead of a pending timestamped edge.
        if(edges_.pending())break;
        const bool level=button.config.gpio==BoardProfile::kPmicKey?pmic_key_pressed_:gpio_get_level(gpio_num_t(button.config.gpio))!=button.config.active_low;
        sample_button(button,level,std::max(at,button.line.changed_at()));
    }
}
void Inputs::poll_pmic_key(uint64_t at) {
    if(board_.profile().select_button!=BoardProfile::kPmicKey||at<pmic_key_polled_+30)return;
    pmic_key_polled_=at;
    uint8_t flags=0;
    if(!board_.pmic_read(0x49,flags).ok()||!(flags&0x03))return;
    board_.pmic_write(0x49,flags&0x03); // write-one-to-clear
    // INTSTS2 (XPowersLib XPOWERS_AXP2101_PKEY_*): bit 1 negative edge = key pressed, bit 0 positive edge = key released. A press and release in one poll is a tap.
    if(flags&0x02)pmic_key_pressed_=true;
    if(flags&0x01)pmic_key_pressed_=false;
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
        ESP_LOGD("sc_input","Navigation GPIO%d signal: %s",b.config.gpio,raw?"pressed":"released");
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
        if(b.armed&&(!chord||!b.config.navigation_gestures))gesture_edge(b,*role);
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
    for (const auto role : {PressButton::next, PressButton::enter}) {
        press_recognizer_.cancel(role);
        gesture_holders_.erase(role);
    }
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
    test_gestures({});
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
