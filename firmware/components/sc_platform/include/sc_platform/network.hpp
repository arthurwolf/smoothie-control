#pragma once
#include "base.hpp"
#include <array>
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
    enum class State { off, no_credentials, connecting, connected, failed, disconnected };
    enum class Internet { unknown, checking, online, offline };
    State state = State::off;
    Internet internet = Internet::unknown;
    std::string ssid, ip, error, scan_error;
    int rssi = 0;
    bool has_rssi = false, scanning = false;
    std::vector<WifiScanEntry> networks; // newest scan, strongest first, at most max_scan_results
    std::array<int, 8> disconnect_reasons{}; // bounded diagnostic history; no credentials
    size_t disconnect_reason_count = 0;
};
JsonValue network_root(const NetworkStatus& status);
// One-line JSON for the read-only debug console (network count instead of the list; no credentials).
std::string network_debug_json(const NetworkStatus& status);
class Network {
    struct ScanLifetime { std::mutex mutex; Network *owner = nullptr; };
    std::shared_ptr<ScanLifetime> scan_lifetime_ = std::make_shared<ScanLifetime>();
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
    std::mutex radio_mutex_; // serializes driver operations; event callbacks never acquire it
    mutable std::mutex mutex_; // status_ and the retry schedule; never held across a Wi-Fi driver call
    NetworkStatus status_;
    std::string hostname_;
    uint64_t retry_at_ = 0, rssi_at_ = 0;
    uint64_t scan_started_at_ = 0, scan_generation_ = 0, scan_retry_at_ = 0; // Protected by mutex_.
    bool scan_in_flight_ = false, scan_timeout_latched_ = false;
    std::function<bool(std::function<void()>, std::function<void()>)> scan_submit_;
    unsigned attempts_ = 0;
    bool retry_pending_ = false, wanted_ = false, associated_ = false, attempt_started_ = false;
    std::atomic<bool> connected_{false}, dirty_{false};
    std::atomic<uint32_t> ip_generation_{0};
    static void event(void *, esp_event_base_t, int32_t, void *);
    void disconnected(int reason);
    void got_ip(uint32_t address);
    void mark(const std::function<void(NetworkStatus&)>& change);
    void run_scan(uint64_t generation);
    bool submit_scan(uint64_t generation);

  public:
    static constexpr size_t max_scan_results = 16;
    Network() { scan_lifetime_->owner = this; }
    ~Network() {
        { std::lock_guard<std::mutex> lock(scan_lifetime_->mutex); scan_lifetime_->owner = nullptr; }
        retain_until_detached([this] { return shutdown(); });
    }
    // start, reconfigure, shutdown and set_hostname are serialized by one caller (the network worker);
    // scan, tick, status and the dirty flag are safe from the scheduler turn.
    // Radio up in station mode. An empty SSID leaves it idle (state
    // no_credentials) so the panel can still scan for networks.
    Status start(const std::string &ssid, const std::string &password);
    // New credentials on a running radio without tearing it down; starts it when stopped.
    Status reconfigure(const std::string &ssid, const std::string &password);
    Status disconnect();
    Status shutdown();
    // Delay before reconnect attempt number `attempt` (0 based): 1 s doubling up to 30 s.
    static uint64_t backoff_ms(unsigned attempt) { return std::min<uint64_t>(1000ULL << std::min(attempt, 5U), 30000); }
    bool connected() const {
        return connected_.load();
    }
    bool radio_started() const { return started_.load(); }
    NetworkStatus status() const;
    // A coherent snapshot for periodic work. Leave the scan list, text and
    // disconnect history in place until the UI actually needs them.
    struct Link {
        NetworkStatus::State state;
        NetworkStatus::Internet internet;
        uint32_t generation;
        bool current(uint32_t expected) const {
            return state == NetworkStatus::State::connected && generation == expected;
        }
    };
    Link link() const;
    // True once after any visible status change; the application then publishes the `network` root.
    bool take_dirty() { return dirty_.exchange(false); }
    uint32_t ip_generation() const { return ip_generation_.load(); }
    bool set_internet(NetworkStatus::Internet value, uint32_t generation);
    void set_hostname(const std::string &name);
    // Install before admitting scans; the executor must outlive all submitted work.
    void set_scan_submit(std::function<bool(std::function<void()>, std::function<void()>)> submit) { scan_submit_ = std::move(submit); }
    void cancel_scan();
    // Non-blocking scan; results arrive in status().networks.
    Status scan(bool enabled = true);
    // Scheduler-turn housekeeping: due reconnects, finished scans, signal strength.
    void tick(uint64_t now);
};
// Read-only dump of lwIP TCP connection state ("netstat"), for diagnosing stalled connections.
std::string network_tcp_diagnostics();

} // namespace smoothie_control::platform
