#include "sc_platform/power.hpp"
#include <sdkconfig.h>
#include <driver/ledc.h>
namespace smoothie_control::platform {
Status Power::brightness(unsigned percent) {
    if (!owned_)
        return {"power_unavailable", "Backlight PWM not initialized"};
#if CONFIG_SC_BOARD_EMULATED
    return {}; // Virtual backlight: no PWM hardware; the level is only policy state.
#endif
    auto status = idf_status(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 1023 * std::min(percent, 100U) / 100),
                             "backlight duty");
    if (status.ok())
        status = idf_status(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0), "backlight update");
    return status;
}
Status Power::initialize(PowerPolicy policy) {
    if (owned_ || timer_owned_)
        return {"power_busy", "Backlight owner already initialized"};
    if (!board_.ready() || !board_.profile().complete ||
#if !CONFIG_SC_BOARD_EMULATED
        board_.profile().backlight < 0 ||
#endif
        policy.brightness_percent > 100 || policy.dim_percent > policy.brightness_percent ||
        policy.idle_dim_ms > 86400000)
        return {"power_configuration_invalid", "Verified backlight and bounded power policy required"};
#if CONFIG_SC_BOARD_EMULATED
    owned_ = true; // Virtual backlight (emulation only).
    policy_ = policy;
    last_input_ = now_ms();
    return {};
#endif
    ledc_timer_config_t timer{};
    timer.speed_mode = LEDC_LOW_SPEED_MODE;
    timer.timer_num = LEDC_TIMER_0;
    timer.duty_resolution = LEDC_TIMER_10_BIT;
    timer.freq_hz = 5000;
    timer.clk_cfg = LEDC_AUTO_CLK;
    auto status = idf_status(ledc_timer_config(&timer), "backlight timer");
    if (!status.ok())
        return status;
    timer_owned_ = true;
    ledc_channel_config_t channel{};
    channel.gpio_num = board_.profile().backlight;
    channel.speed_mode = LEDC_LOW_SPEED_MODE;
    channel.channel = LEDC_CHANNEL_0;
    channel.timer_sel = LEDC_TIMER_0;
    channel.duty = 0;
    status = idf_status(ledc_channel_config(&channel), "backlight channel");
    if (!status.ok())
        return status;
    owned_ = true;
    policy_ = policy;
    last_input_ = now_ms();
    return brightness(policy.brightness_percent);
}
Status Power::apply(PowerPolicy policy) {
    if (policy.brightness_percent > 100 || policy.dim_percent > policy.brightness_percent || policy.idle_dim_ms > 86400000)
        return {"power_configuration_invalid", "Bounded power policy required"};
    policy_ = policy;
    if (!owned_)
        return {"power_unavailable", "Backlight PWM not initialized"};
    return dimmed_ ? Status{} : brightness(policy.brightness_percent);
}
bool Power::input(const InputEvent &input) {
    if (input.kind == InputEvent::Kind::joystick && input.x == 0 && input.y == 0)
        return false;
    if (now_ms() < wake_suppression_until_)
        return true;
    if (input.kind == InputEvent::Kind::pointer_move && !dimmed_) {
        last_input_ = input.timestamp;
        return false;
    }
    const bool waking = dimmed_;
    last_input_ = now_ms();
    if (waking) {
        wake_reset_ = true;
        wake_suppression_until_ = now_ms() + 200;
        auto status = brightness(policy_.brightness_percent);
        if (status.ok())
            dimmed_ = false;
    }
    return waking;
}
void Power::tick(uint64_t at) {
    if (!owned_ || dimmed_ || !policy_.idle_dim_ms || at - last_input_ < policy_.idle_dim_ms)
        return;
    auto status = brightness(policy_.dim_percent);
    if (status.ok())
        dimmed_ = true;
}
Status Power::can_deep_sleep(bool authorized, bool drained) const {
    if (!authorized || !drained)
        return {"sleep_denied", "Explicit lifecycle authorization and drained owners required"};
    // No wake pin/timer is invented. A board-specific qualified wake source must
    // be supplied before an operational phase invokes ESP deep-sleep APIs.
    return {"wake_source_unconfigured", "No qualified deep-sleep wake source for this purchased board"};
}
Status Power::shutdown() {
#if CONFIG_SC_BOARD_EMULATED
    owned_ = false;
#endif
    if (owned_) {
        auto s = idf_status(ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0), "backlight PWM stop");
        if (!s.ok())
            return s;
        s = idf_status(gpio_reset_pin(gpio_num_t(board_.profile().backlight)), "backlight PWM release");
        if (!s.ok())
            return s;
        owned_ = false;
    }
    if (timer_owned_) {
        auto s = idf_status(ledc_timer_pause(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0), "backlight timer pause");
        if (!s.ok())
            return s;
        ledc_timer_config_t timer{};
        timer.speed_mode = LEDC_LOW_SPEED_MODE;
        timer.timer_num = LEDC_TIMER_0;
        timer.deconfigure = true;
        s = idf_status(ledc_timer_config(&timer), "backlight timer release");
        if (!s.ok())
            return s;
        timer_owned_ = false;
    }
    return {};
}
} // namespace smoothie_control::platform
