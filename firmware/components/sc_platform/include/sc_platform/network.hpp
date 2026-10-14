#pragma once
#include "base.hpp"
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_wifi.h>
namespace smoothie_control::platform {
class Network {
    esp_netif_t *interface_ = nullptr;
    esp_event_handler_instance_t wifi_handler_ = nullptr, ip_handler_ = nullptr;
    bool event_loop_owned_ = false, initialized_ = false, started_ = false;
    std::atomic<bool> connected_{false};
    std::atomic<unsigned> retries_{0};
    static void event(void *, esp_event_base_t, int32_t, void *);

  public:
    ~Network() {
        retain_until_detached([this] { return shutdown(); });
    }
    Status start(const std::string &ssid, const std::string &password);
    bool connected() const {
        return connected_.load();
    }
    Status shutdown();
};
} // namespace smoothie_control::platform
