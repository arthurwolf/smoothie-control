#pragma once
#include <cstdint>
#include <string>
#if __has_include(<sdkconfig.h>)
#include <sdkconfig.h>
#endif
// Development-build recovery watchdog (CONFIG_SC_DEV_WATCHDOG). A hardware RTC watchdog, independent of every task, interrupt
// and USB state, resets the chip when its deadline passes. While it is armed the RTC force-download bit is set, so the reset
// lands in the ROM serial/JTAG bootloader where esptool can always flash the board. Deliberate esp_restart() calls clear the
// bit (normal boot); panics, hangs and the watchdog itself leave it set. A power-on reset clears it too.
#if defined(CONFIG_SC_DEV_WATCHDOG) && CONFIG_SC_DEV_WATCHDOG
namespace smoothie_control::platform {
void dev_watchdog_start();                 // arm for the initial window (10 minutes)
std::string dev_watchdog_command(const std::string& argument);  // "", "extend" (+20 min), "now" (reset in 2 s), "off" is not offered
void dev_watchdog_keep_download_request(); // an explicit `reboot download` is about to restart: keep the force-download bit
}
#else
namespace smoothie_control::platform {
inline void dev_watchdog_start(){}
inline std::string dev_watchdog_command(const std::string&){return "ERR watchdog_not_built";}
inline void dev_watchdog_keep_download_request(){}
}
#endif
