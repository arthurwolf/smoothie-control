#include "sc_platform/recovery_boot.hpp"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "esp_ota_ops.h"
#include <cstdlib>
#include <iostream>
using namespace smoothie_control::platform;
#define CHECK(value) do {if(!(value)){std::cerr<<"FAIL "<<__LINE__<<" " #value "\n";std::exit(1);}}while(false)
int main() {
#if CONFIG_SC_DIAG_USB_SD_ONLY
    recovery_watchdog_start();
    CHECK(recovery_double::initialized==1 && recovery_double::added==1);
    CHECK(!recovery_metadata_valid()); // Non-rescue layouts never invent rescue records.
    recovery_watchdog_feed();
    CHECK(recovery_double::feeds==1);
    CHECK(!recovery_usb_heartbeat_recent()); // Boot timestamp is not host traffic.
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=16000000; // Fifteen seconds after start: no lease renewal.
    recovery_watchdog_feed();
    CHECK(recovery_double::feeds==1);
    CHECK(!recovery_boot_healthy(true));
    recovery_host_heartbeat();
    CHECK(recovery_usb_heartbeat_recent());
    recovery_watchdog_feed();
    CHECK(recovery_double::feeds==2);
    CHECK(!recovery_boot_healthy(true));
    for(int second: {26,36}) {
        recovery_double::now=int64_t(second)*1000000;
        recovery_host_heartbeat();
        CHECK(!recovery_boot_healthy(true));
    }
    recovery_double::now=46000000;
    recovery_host_heartbeat();
    CHECK(recovery_boot_healthy(true)); // Thirty continuous seconds of health + real host.
    recovery_double::now=61000000;
    CHECK(!recovery_usb_heartbeat_recent());
    CHECK(!recovery_boot_healthy(true)); // Qualification cannot survive host loss while pending.
    recovery_watchdog_feed();
    CHECK(recovery_double::feeds==2);
    recovery_double::state=ESP_OTA_IMG_VALID;
    recovery_watchdog_feed();
    CHECK(recovery_double::feeds==3); // Confirmed image can run standalone.
    recovery_double::state_error=ESP_FAIL;
    recovery_watchdog_feed();
    CHECK(recovery_double::feeds==3); // SDK state read errors fail closed.
    recovery_double::state_error=ESP_OK;
    recovery_double::partition_present=false;
    recovery_watchdog_feed();
    CHECK(recovery_double::feeds==3);
    recovery_double::partition_present=true;
    recovery_double::state=ESP_OTA_IMG_PENDING_VERIFY;
    recovery_double::now=100000000;
    recovery_double::already_initialized=true;
    recovery_watchdog_start(); // New application boot clears all qualification state.
    CHECK(recovery_double::initialized==2 && recovery_double::added==2);
    recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=110000000; recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(false));
    recovery_double::now=120000000; recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=130000000; recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=140000000; recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=150000000; recovery_host_heartbeat();
    CHECK(recovery_boot_healthy(true));
    recovery_double::now=149000000; // Monotonic-clock regression cannot retain a host lease.
    CHECK(!recovery_usb_heartbeat_recent());
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=200000000;
    recovery_watchdog_start();
    recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=210000000; recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    // A renewed ping must not conceal a stale interval while health sampling
    // was delayed. The task watchdog has not yet expired after this 21 s gap.
    recovery_double::now=231000000; recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=241000000; recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=251000000; recovery_host_heartbeat();
    CHECK(!recovery_boot_healthy(true));
    recovery_double::now=261000000; recovery_host_heartbeat();
    CHECK(recovery_boot_healthy(true));
#else
    recovery_watchdog_start(); recovery_watchdog_feed(); recovery_host_heartbeat();
    CHECK(recovery_double::initialized==0 && recovery_double::added==0 && recovery_double::feeds==0);
    CHECK(!recovery_usb_heartbeat_recent() && !recovery_metadata_valid());
    CHECK(recovery_boot_healthy(true) && !recovery_boot_healthy(false));
#endif
    std::cout<<"{\"type\":\"result\",\"suite\":\"diagnostic-usb-recovery\",\"status\":\"passed\"}\n";
}
