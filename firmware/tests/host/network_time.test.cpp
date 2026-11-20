#include "sc_platform/network_time.hpp"
#include <esp_netif_sntp.h>
#include <iostream>
using namespace smoothie_control::platform;
#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL " << __LINE__ << " " #x "\n"; return 1; } } while (false)
int main() {
    CHECK(synchronize_network_time().ok());
    CHECK(sntp_double::initializes==1 && sntp_double::waits==1 && sntp_double::deinits==1);
    CHECK(sntp_double::timeout==pdMS_TO_TICKS(10000));
    sntp_double::init=ESP_FAIL;
    CHECK(!synchronize_network_time().ok());
    CHECK(sntp_double::waits==1 && sntp_double::deinits==1);
    sntp_double::init=ESP_OK; sntp_double::wait=ESP_FAIL;
    CHECK(!synchronize_network_time().ok());
    CHECK(sntp_double::waits==2 && sntp_double::deinits==2);
    sntp_double::wait=ESP_ERR_TIMEOUT;
    CHECK(synchronize_network_time().code=="time_sync_timeout");
    sntp_double::init=ESP_FAIL;
    CHECK(synchronize_network_time().code=="time_sync_unavailable");
    std::cout << "{\"type\":\"result\",\"suite\":\"network_time\",\"status\":\"passed\"}\n";
}
