#pragma once
#include "base.hpp"
#include <sdkconfig.h>
#if CONFIG_SC_BOARD_EMULATED
#include <esp_eth.h>
#include <esp_eth_netif_glue.h>
#endif
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_wifi.h>
namespace smoothie_control::platform {
struct WifiScanEntry {
    std::string ssid;
    int rssi = 0;
    bool secure = false;
};
// Everything the `network` host state root reports. Copied out under a mutex.
struct NetworkStatus {
    enum class State { off, no_credentials, connecting, connected, failed };
    enum class Internet { unknown, checking, online, offline };
    State state = State::off;
    Internet internet = Internet::unknown;
    std::string ssid, ip, error;
    int rssi = 0;
    bool has_rssi = false, scanning = false;
    std::vector<WifiScanEntry> networks; // newest scan, strongest first, at most max_scan_results
};
JsonValue network_root(const NetworkStatus& status);
// One-line JSON for the read-only debug console (network count instead of the list; no credentials).
std::string network_debug_json(const NetworkStatus& status);
class Network {
    esp_netif_t *interface_ = nullptr;
#if CONFIG_SC_BOARD_EMULATED
    esp_eth_handle_t ethernet_ = nullptr;
    esp_eth_mac_t *ethernet_mac_ = nullptr;
    esp_eth_phy_t *ethernet_phy_ = nullptr;
    esp_eth_netif_glue_handle_t ethernet_glue_ = nullptr;
    std::atomic<bool> ethernet_running_{false};
    static void ethernet_event(void *, esp_event_base_t, int32_t, void *);
    Status start_emulated(const std::string &ssid);
    Status shutdown_emulated();
#endif
    esp_event_handler_instance_t wifi_handler_ = nullptr, ip_handler_ = nullptr;
    bool event_loop_owned_ = false, initialized_ = false;
    std::atomic<bool> started_{false};
    mutable std::mutex mutex_; // status_ and the retry schedule; never held across a Wi-Fi driver call
    NetworkStatus status_;
    std::string hostname_;
    uint64_t retry_at_ = 0, rssi_at_ = 0;
    unsigned attempts_ = 0;
    bool retry_pending_ = false, wanted_ = false;
    std::atomic<bool> connected_{false}, dirty_{false}, scan_done_{false};
    std::atomic<uint32_t> ip_generation_{0};
    static void event(void *, esp_event_base_t, int32_t, void *);
    void disconnected(int reason);
    void got_ip(uint32_t address);
    void mark(const std::function<void(NetworkStatus&)>& change);
    void collect_scan();

  public:
    static constexpr size_t max_scan_results = 16;
    ~Network() {
        retain_until_detached([this] { return shutdown(); });
    }
    // start, reconfigure, shutdown and set_hostname are serialized by one caller (the network worker);
    // scan, tick, status and the dirty flag are safe from the scheduler turn.
    // Radio up in station mode. An empty SSID leaves it idle (state
    // no_credentials) so the panel can still scan for networks.
    Status start(const std::string &ssid, const std::string &password);
    // New credentials on a running radio without tearing it down; starts it when stopped.
    Status reconfigure(const std::string &ssid, const std::string &password);
    Status shutdown();
    // Delay before reconnect attempt number `attempt` (0 based): 1 s doubling up to 30 s.
    static uint64_t backoff_ms(unsigned attempt) { return std::min<uint64_t>(1000ULL << std::min(attempt, 5U), 30000); }
    bool connected() const {
        return connected_.load();
    }
    NetworkStatus status() const;
    // True once after any visible status change; the application then publishes the `network` root.
    bool take_dirty() { return dirty_.exchange(false); }
    uint32_t ip_generation() const { return ip_generation_.load(); }
    void set_internet(NetworkStatus::Internet value);
    void set_hostname(const std::string &name);
    // Non-blocking scan; results arrive in status().networks.
    Status scan();
    // Scheduler-turn housekeeping: due reconnects, finished scans, signal strength.
    void tick(uint64_t now);
};
} // namespace smoothie_control::platform
