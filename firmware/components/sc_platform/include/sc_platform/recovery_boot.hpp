#pragma once
namespace smoothie_control::platform {
void recovery_watchdog_start();
void recovery_watchdog_feed();
void recovery_host_heartbeat();
// A parsed host command, distinct from the boot-time watchdog timestamp.
bool recovery_usb_heartbeat_recent();
// Validated private rescue_state NVS as read before the application starts.
bool recovery_metadata_valid();
// Sustained local health is required before clearing the crash-attempt count.
// Native-only SD diagnostic trials additionally require actual recent host
// traffic before SDK confirmation; they never read or write rescue metadata.
bool recovery_boot_healthy(bool healthy);
}
