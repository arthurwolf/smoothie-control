#pragma once
// Wi-Fi web console: a small HTTP server that serves one self-contained HTML page and forwards console commands
// ("fs ls /", "capture 1", "bmp ...", "fs ota ...", "reboot") to the same command handler the serial debug link uses.
#include "sdkconfig.h"
namespace smoothie_control::platform {
#if CONFIG_SC_WEB_CONSOLE
/** Starts the server once (idempotent). Call when the network is connected; returns true when it is running. */
bool web_console_start();
#else
inline bool web_console_start(){return false;}
#endif
}
