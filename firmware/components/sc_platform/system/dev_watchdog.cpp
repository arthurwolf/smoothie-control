#include "sc_platform/dev_watchdog.hpp"
#include <sdkconfig.h>
#if CONFIG_SC_DEV_WATCHDOG
#include <algorithm>
#include <atomic>
#include <esp_system.h>
#include <esp_timer.h>
#include <soc/rtc_cntl_reg.h>
#include <hal/wdt_hal.h>
#include <soc/rtc.h>
namespace smoothie_control::platform {
namespace {
constexpr int64_t initial_us = int64_t(CONFIG_SC_DEV_WATCHDOG_INITIAL_SECONDS) * 1000000;
constexpr int64_t extend_us = int64_t(CONFIG_SC_DEV_WATCHDOG_EXTEND_SECONDS) * 1000000;
constexpr int64_t cap_us = int64_t(6) * 3600 * 1000000;   // the 32-bit RTC counter reaches about 8 hours
std::atomic<int64_t> deadline_us{0};
std::atomic<bool> keep_download{false};

void program(int64_t remaining_us) {
    const uint64_t ms = uint64_t(std::max<int64_t>(remaining_us, 1000000) / 1000);
    const uint32_t ticks = uint32_t(uint64_t(rtc_clk_slow_freq_get_hz()) * ms / 1000);
    wdt_hal_context_t ctx;
    wdt_hal_init(&ctx, WDT_RWDT, 0, false);
    wdt_hal_write_protect_disable(&ctx);
    wdt_hal_disable(&ctx);
    wdt_hal_config_stage(&ctx, WDT_STAGE0, ticks, WDT_STAGE_ACTION_RESET_SYSTEM);
    wdt_hal_config_stage(&ctx, WDT_STAGE1, 0, WDT_STAGE_ACTION_OFF);
    wdt_hal_config_stage(&ctx, WDT_STAGE2, 0, WDT_STAGE_ACTION_OFF);
    wdt_hal_config_stage(&ctx, WDT_STAGE3, 0, WDT_STAGE_ACTION_OFF);
    wdt_hal_enable(&ctx);
    wdt_hal_feed(&ctx);
    wdt_hal_write_protect_enable(&ctx);
}
void on_deliberate_restart() {
    if (!keep_download.load()) REG_WRITE(RTC_CNTL_OPTION1_REG, 0);
}
}  // namespace

void dev_watchdog_start() {
    deadline_us.store(esp_timer_get_time() + initial_us);
    REG_WRITE(RTC_CNTL_OPTION1_REG, RTC_CNTL_FORCE_DOWNLOAD_BOOT);
    esp_register_shutdown_handler(on_deliberate_restart);
    program(initial_us);
}
void dev_watchdog_keep_download_request() { keep_download.store(true); }
std::string dev_watchdog_command(const std::string& argument) {
    const int64_t now = esp_timer_get_time();
    if (argument == "extend") {
        const int64_t next = std::min(std::max(deadline_us.load(), now) + extend_us, now + cap_us);
        deadline_us.store(next);
        program(next - now);
    } else if (argument == "now") {
        deadline_us.store(now + 15000000);
        program(15000000);
    } else if (!argument.empty()) {
        return "ERR usage_watchdog_[extend|now]";
    }
    return "OK watchdog_remaining_seconds=" + std::to_string(std::max<int64_t>(deadline_us.load() - esp_timer_get_time(), 0) / 1000000);
}
}  // namespace smoothie_control::platform
#endif
