#include "sc_platform/input.hpp"
#include <cmath>
namespace smoothie_control::platform {
void Inputs::emit(InputEvent e) {
    e.timestamp = now_ms();
    if (!sink_(e))
        cancel_touch();
}
Status Inputs::claim(int pin) {
    if (!board_.ready())
        return Status::failure("input_unavailable", "Board resources are not initialized");
    if (pin < 0 || pin > 48 || !GPIO_IS_VALID_GPIO(pin))
        return Status::failure("input_pin_invalid", "Invalid external control pin");
    for (const auto &r : board_.profile().pins)
        if (r.pin.domain == PinDomain::gpio && r.pin.number == pin)
            return Status::failure("pin_conflict", r.role);
    if (std::find(claimed_.begin(), claimed_.end(), pin) != claimed_.end())
        return Status::failure("pin_conflict", "External control already owns pin");
    const auto &available = board_.profile().external_control_pins;
    if (std::find(available.begin(), available.end(), pin) == available.end())
        return Status::failure("input_pin_unqualified",
                               "Selected profile has no verified external control attachment on this pin");
    claimed_.push_back(pin);
    return {};
}
Status Inputs::initialize_touch() {
    const auto &p = board_.profile();
    if (p.touch != Presence::present || !board_.touch_bus())
        return Status::failure("input_unavailable", "Touch wiring not established");
    i2c_device_config_t c{};
    c.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    c.device_address = p.touch_address;
    c.scl_speed_hz = 400000;
    auto s = idf_status(i2c_master_bus_add_device(board_.touch_bus(), &c, &touch_), "CST816 attach");
    if (!s.ok())
        return s;
    gpio_config_t gpio{};
    gpio.pin_bit_mask = 1ULL << p.touch_irq;
    gpio.mode = GPIO_MODE_INPUT;
    // Poll register state; no ISR may call into core or LVGL.
    touch_irq_owned_ = true;
    return idf_status(gpio_config(&gpio), "touch interrupt input");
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
    return {};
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
    encoder_accumulator_ = 0;
    touch_armed_ = false;
    joystick_armed_ = false;
    if (encoder_)
        encoder_previous_ = (gpio_get_level(gpio_num_t(encoder_->a)) << 1) | gpio_get_level(gpio_num_t(encoder_->b));
    for (auto &b : buttons_) {
        b.baseline = false;
        b.armed = false;
        b.next_repeat = 0;
    }
}
void Inputs::focus_changed() {
    encoder_accumulator_ = 0;
    joystick_armed_ = false;
    for (auto &button : buttons_) {
        button.armed = false;
        button.next_repeat = 0;
    }
}
void Inputs::poll(uint64_t at) {
    if (touch_ && at - last_touch_ >= 10) {
        last_touch_ = at;
        uint8_t reg = 2, bytes[5]{};
        auto error = i2c_master_transmit_receive(touch_, &reg, 1, bytes, sizeof(bytes), 10);
        if (error != ESP_OK) {
            cancel_touch();
        } else {
            const unsigned fingers = bytes[0] & 0x0f;
            const int raw_x = ((bytes[1] & 15) << 8) | bytes[2], raw_y = ((bytes[3] & 15) << 8) | bytes[4];
            const double x = calibration_.xx * raw_x + calibration_.xy * raw_y + calibration_.x0;
            const double y = calibration_.yx * raw_x + calibration_.yy * raw_y + calibration_.y0;
            const auto &p = board_.profile();
            const double dx = x - p.width / 2.0, dy = y - p.height / 2.0;
            bool inside =
                x >= 0 && x < p.width && y >= 0 && y < p.height && dx * dx + dy * dy <= p.width * p.width / 4.0;
            if (!fingers)
                touch_armed_ = true;
            if (!fingers && pressed_) {
                InputEvent e;
                e.kind = InputEvent::Kind::pointer_up;
                e.source = InputEvent::Source::touch;
                e.x = last_x_;
                e.y = last_y_;
                pressed_ = false;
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
                emit(e);
            } else if (fingers != 1 || !inside)
                cancel_touch();
        }
    }
    for (auto &b : buttons_) {
        bool raw = gpio_get_level(gpio_num_t(b.config.gpio)) != b.config.active_low;
        if (!b.baseline) {
            b.raw = b.stable = raw;
            b.changed = at;
            b.baseline = true;
            b.armed = !raw;
            continue;
        }
        if (raw != b.raw) {
            b.raw = raw;
            b.changed = at;
        }
        if (b.raw != b.stable && at - b.changed >= b.config.debounce_ms) {
            b.stable = b.raw;
            b.next_repeat = at + 350;
            InputEvent key;
            key.kind = InputEvent::Kind::key;
            key.source = InputEvent::Source::button;
            key.key = std::to_string(b.config.gpio);
            key.pressed = b.stable;
            emit(key);
            if (!b.stable)
                b.armed = true;
            if (b.stable && b.armed) {
                InputEvent action;
                action.kind = b.config.action;
                action.source = InputEvent::Source::button;
                emit(action);
            }
        }
        if (b.stable && b.armed && b.config.repeat_ms && at >= b.next_repeat) {
            // The first repeat respects the frozen 350 ms delay. Delayed polls
            // emit one repeat, never a burst replay of missed operator inputs.
            b.next_repeat = at + b.config.repeat_ms;
            InputEvent e;
            e.kind = b.config.action;
            e.source = InputEvent::Source::button;
            e.repeat = true;
            emit(e);
        }
    }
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
        if (adc_oneshot_read(adc_, x_channel_, &x) != ESP_OK || adc_oneshot_read(adc_, y_channel_, &y) != ESP_OK)
            return;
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
        if (joystick_armed_)
            emit(e);
    }
}
Status Inputs::shutdown() {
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
    if (adc_) {
        auto s = idf_status(adc_oneshot_del_unit(adc_), "joystick ADC release");
        if (!s.ok())
            return s;
        adc_ = nullptr;
    }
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
