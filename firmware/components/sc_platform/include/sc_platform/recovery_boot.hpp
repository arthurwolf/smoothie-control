#pragma once
namespace smoothie_control::platform {
void recovery_watchdog_start();
void recovery_watchdog_feed();
void recovery_host_heartbeat();
// Sustained local health is required before clearing the crash-attempt count.
bool recovery_boot_healthy(bool healthy);
}
