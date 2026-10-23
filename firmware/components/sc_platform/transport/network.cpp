#include <sdkconfig.h>
#include <esp_log.h>
#include "sc_platform/network.hpp"
#include <cstdlib>
#include <cstring>
namespace smoothie_control::platform {
namespace {
const char *state_name(NetworkStatus::State state) {
    switch (state) {
    case NetworkStatus::State::off: return "off";
    case NetworkStatus::State::no_credentials: return "no_credentials";
    case NetworkStatus::State::connecting: return "connecting";
    case NetworkStatus::State::connected: return "connected";
    case NetworkStatus::State::failed: return "failed";
    }
    return "off";
}
const char *internet_name(NetworkStatus::Internet value) {
    switch (value) {
    case NetworkStatus::Internet::unknown: return "unknown";
    case NetworkStatus::Internet::checking: return "checking";
    case NetworkStatus::Internet::online: return "online";
    case NetworkStatus::Internet::offline: return "offline";
    }
    return "unknown";
}
const char *reason_text(int reason) {
    switch (reason) {
    case WIFI_REASON_NO_AP_FOUND: return "network_not_found";
    case WIFI_REASON_AUTH_FAIL: case WIFI_REASON_HANDSHAKE_TIMEOUT: case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_MIC_FAILURE: return "authentication_failed";
    default: return "disconnected";
    }
}
// SSIDs are arbitrary bytes; only well-formed UTF-8 without control characters can enter JSON state.
bool printable_utf8(const std::string &text) {
    size_t i = 0;
    while (i < text.size()) {
        const uint8_t c = uint8_t(text[i]);
        const size_t more = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : size_t(-1);
        if (more == size_t(-1) || i + more >= text.size() || c < 0x20 || c == 0x7f)
            return false;
        for (size_t k = 1; k <= more; ++k)
            if ((uint8_t(text[i + k]) & 0xc0) != 0x80)
                return false;
        i += more + 1;
    }
    return true;
}
} // namespace
JsonValue network_root(const NetworkStatus &status) {
    JsonValue::Object root{{"state", state_name(status.state)}, {"ssid", status.ssid}, {"ip", status.ip},
                           {"internet", internet_name(status.internet)}, {"scanning", status.scanning}};
    if (status.has_rssi)
        root["rssi"] = double(status.rssi);
    if (!status.error.empty())
        root["error"] = status.error;
    JsonValue::Array networks;
    for (const auto &entry : status.networks)
        networks.push_back(JsonValue::Object{{"ssid", entry.ssid}, {"rssi", double(entry.rssi)}, {"secure", entry.secure}});
    root["networks"] = std::move(networks);
    return root;
}
std::string network_debug_json(const NetworkStatus &status) {
    static const char *const states[] = {"off", "no_credentials", "connecting", "connected", "failed"};
    static const char *const internet[] = {"unknown", "checking", "online", "offline"};
    auto quoted = [](const std::string &text) {
        std::string out = "\"";
        for (const char c : text) {
            if (c == '"' || c == '\\')
                out += '\\';
            out += (unsigned char)c < 0x20 ? '?' : c;
        }
        return out + "\"";
    };
    std::string out = std::string("{\"state\":\"") + states[int(status.state)] + "\",\"ssid\":" + quoted(status.ssid) +
                      ",\"ip\":" + quoted(status.ip) + ",\"internet\":\"" + internet[int(status.internet)] + "\"";
    if (status.has_rssi)
        out += ",\"rssi\":" + std::to_string(status.rssi);
    if (!status.error.empty())
        out += ",\"error\":" + quoted(status.error);
    return out + ",\"scanning\":" + (status.scanning ? "true" : "false") + ",\"networks\":" + std::to_string(status.networks.size()) + "}";
}
void Network::mark(const std::function<void(NetworkStatus &)> &change) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto before = status_;
    change(status_);
    if (status_.state != before.state || status_.internet != before.internet || status_.ssid != before.ssid || status_.ip != before.ip ||
        status_.error != before.error || status_.rssi != before.rssi || status_.has_rssi != before.has_rssi ||
        status_.scanning != before.scanning || status_.networks.size() != before.networks.size() ||
        !std::equal(status_.networks.begin(), status_.networks.end(), before.networks.begin(), before.networks.end(),
                    [](const WifiScanEntry &a, const WifiScanEntry &b) { return a.ssid == b.ssid && a.rssi == b.rssi && a.secure == b.secure; }))
        dirty_.store(true);
}
void Network::disconnected(int reason) {
    connected_.store(false);
    std::lock_guard<std::mutex> lock(mutex_);
    if (!wanted_)
        return;
    // Link recovery only. Transport sessions/commands are never replayed.
    retry_at_ = now_ms() + backoff_ms(attempts_);
    retry_pending_ = true;
    ++attempts_;
    status_.state = attempts_ >= 3 ? NetworkStatus::State::failed : NetworkStatus::State::connecting;
    status_.error = reason_text(reason);
    status_.ip.clear();
    status_.has_rssi = false;
    status_.internet = NetworkStatus::Internet::unknown;
    dirty_.store(true);
}
void Network::got_ip(uint32_t address) {
    char text[16] = "";
    if (address)
        snprintf(text, sizeof text, "%u.%u.%u.%u", unsigned(address & 255), unsigned((address >> 8) & 255), unsigned((address >> 16) & 255), unsigned(address >> 24));
    std::lock_guard<std::mutex> lock(mutex_);
    attempts_ = 0;
    retry_pending_ = false;
    rssi_at_ = 0;
    connected_.store(true);
    status_.state = NetworkStatus::State::connected;
    status_.ip = text;
    status_.error.clear();
    ip_generation_.fetch_add(1);
    dirty_.store(true);
}
void Network::event(void *p, esp_event_base_t base, int32_t event, void *data) {
    auto *self = static_cast<Network *>(p);
    if (base == IP_EVENT && event == IP_EVENT_STA_GOT_IP)
        self->got_ip(data ? static_cast<ip_event_got_ip_t *>(data)->ip_info.ip.addr : 0);
    if (base == WIFI_EVENT && event == WIFI_EVENT_STA_DISCONNECTED)
        self->disconnected(data ? static_cast<wifi_event_sta_disconnected_t *>(data)->reason : 0);
    if (base == WIFI_EVENT && event == WIFI_EVENT_SCAN_DONE)
        self->scan_done_.store(true);
}
Status Network::start(const std::string &ssid, const std::string &password) {
    if (ssid.size() > 32 || password.size() > 64)
        return Status::failure("network_config_invalid", "SSID/password bounds");
    if (initialized_ || interface_ || event_loop_owned_ || wifi_handler_ || ip_handler_)
        return {"network_busy", "Explicit shutdown required before station reconfiguration"};
    connected_.store(false);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        attempts_ = 0;
        retry_pending_ = false;
        wanted_ = !ssid.empty();
        status_ = {};
        status_.ssid = ssid;
        status_.state = ssid.empty() ? NetworkStatus::State::no_credentials : NetworkStatus::State::connecting;
        dirty_.store(true);
    }
#if CONFIG_SC_BOARD_EMULATED
    // Virtual station (emulation only): QEMU has no radio, so any non-empty SSID "connects" at once to QEMU's user-mode
    // network address 10.0.2.15.
    started_.store(true);
    ESP_LOGW("sc_network", "virtual station started, ssid %s", ssid.empty() ? "(none)" : ssid.c_str());
    if (!ssid.empty()) {
        // No IP is reported: lwIP is not initialised in QEMU, and a "connected" state makes the HTTP transport call getaddrinfo, which aborts.
        mark([](NetworkStatus &status) { status.rssi = -50; status.has_rssi = true; });
    }
    return {};
#endif
    auto s = idf_status(esp_netif_init(), "network interface library");
    if (!s.ok())
        return s;
    auto error = esp_event_loop_create_default();
    if (error != ESP_OK && error != ESP_ERR_INVALID_STATE)
        return idf_status(error, "event loop");
    event_loop_owned_ = error == ESP_OK;
    interface_ = esp_netif_create_default_wifi_sta();
    if (!interface_)
        return Status::failure("resource_limit", "Wi-Fi interface");
    if (!hostname_.empty())
        esp_netif_set_hostname(interface_, hostname_.c_str());
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    s = idf_status(esp_wifi_init(&init), "Wi-Fi init");
    if (!s.ok())
        return s;
    initialized_ = true;
    s = idf_status(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &Network::event, this, &wifi_handler_), "Wi-Fi handler");
    if (!s.ok())
        return s;
    s = idf_status(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &Network::event, this, &ip_handler_), "IP handler");
    if (!s.ok())
        return s;
    wifi_config_t config{};
    memcpy(config.sta.ssid, ssid.data(), ssid.size());
    memcpy(config.sta.password, password.data(), password.size());
    config.sta.threshold.authmode = password.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;
    s = idf_status(esp_wifi_set_storage(WIFI_STORAGE_RAM), "Wi-Fi RAM settings");
    if (!s.ok())
        return s;
    s = idf_status(esp_wifi_set_mode(WIFI_MODE_STA), "Wi-Fi station mode");
    if (!s.ok())
        return s;
    s = idf_status(esp_wifi_set_config(WIFI_IF_STA, &config), "Wi-Fi configuration");
    if (!s.ok())
        return s;
    s = idf_status(esp_wifi_start(), "Wi-Fi start");
    if (!s.ok())
        return s;
    started_.store(true);
    if (ssid.empty())
        return {};
    s = idf_status(esp_wifi_connect(), "Wi-Fi connect");
    if (!s.ok()) {
        // The radio is up, so the tick keeps retrying with backoff instead of giving up.
        std::lock_guard<std::mutex> lock(mutex_);
        retry_at_ = now_ms() + backoff_ms(attempts_);
        retry_pending_ = true;
        ++attempts_;
        status_.state = NetworkStatus::State::failed;
        status_.error = "connect_failed";
        dirty_.store(true);
    }
    return s;
}
Status Network::reconfigure(const std::string &ssid, const std::string &password) {
    if (!started_)
        return start(ssid, password);
    if (ssid.size() > 32 || password.size() > 64)
        return Status::failure("network_config_invalid", "SSID/password bounds");
#if CONFIG_SC_BOARD_EMULATED
    connected_.store(false);
    mark([&](NetworkStatus &status) {
        status.ssid = ssid;
        status.state = ssid.empty() ? NetworkStatus::State::no_credentials : NetworkStatus::State::connecting;
        status.error.clear();
        status.ip.clear();
        status.has_rssi = false;
        status.internet = NetworkStatus::Internet::unknown;
    });
    {
        std::lock_guard<std::mutex> lock(mutex_);
        wanted_ = !ssid.empty();
    }
    if (!ssid.empty()) {
        // No IP is reported: lwIP is not initialised in QEMU, and a "connected" state makes the HTTP transport call getaddrinfo, which aborts.
        mark([](NetworkStatus &status) { status.rssi = -50; status.has_rssi = true; });
    }
    return {};
#endif
    wifi_config_t config{};
    memcpy(config.sta.ssid, ssid.data(), ssid.size());
    memcpy(config.sta.password, password.data(), password.size());
    config.sta.threshold.authmode = password.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        attempts_ = 0;
        wanted_ = !ssid.empty();
        // The tick reconnects at once; a late disconnect event of the old link only postpones that by the first backoff.
        retry_pending_ = wanted_;
        retry_at_ = 0;
        status_.ssid = ssid;
        status_.state = wanted_ ? NetworkStatus::State::connecting : NetworkStatus::State::no_credentials;
        status_.error.clear();
        status_.ip.clear();
        status_.has_rssi = false;
        status_.internet = NetworkStatus::Internet::unknown;
        dirty_.store(true);
    }
    connected_.store(false);
    auto s = idf_status(esp_wifi_set_config(WIFI_IF_STA, &config), "Wi-Fi configuration");
    if (!s.ok())
        return s;
    esp_wifi_disconnect(); // Not connected is not an error here.
    return {};
}
Status Network::shutdown() {
    connected_.store(false);
#if CONFIG_SC_BOARD_EMULATED
    started_.store(false); // Virtual station: nothing to stop in the driver.
#endif
    {
        std::lock_guard<std::mutex> lock(mutex_);
        wanted_ = false;
        retry_pending_ = false;
    }
    if (wifi_handler_) {
        auto s = idf_status(esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_handler_), "Wi-Fi handler detach");
        if (!s.ok())
            return s;
        wifi_handler_ = nullptr;
    }
    if (ip_handler_) {
        auto s = idf_status(esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, ip_handler_), "IP handler detach");
        if (!s.ok())
            return s;
        ip_handler_ = nullptr;
    }
    if (started_) {
        auto s = idf_status(esp_wifi_stop(), "Wi-Fi stop");
        if (!s.ok())
            return s;
        started_.store(false);
        esp_wifi_clear_ap_list();
    }
    scan_done_.store(false);
    if (initialized_) {
        auto s = idf_status(esp_wifi_deinit(), "Wi-Fi deinit");
        if (!s.ok())
            return s;
        initialized_ = false;
    }
    if (interface_) {
        esp_netif_destroy_default_wifi(interface_);
        interface_ = nullptr;
    }
    if (event_loop_owned_) {
        auto s = idf_status(esp_event_loop_delete_default(), "event loop delete");
        if (!s.ok())
            return s;
        event_loop_owned_ = false;
    }
    mark([](NetworkStatus &status) {
        status.state = NetworkStatus::State::off;
        status.ip.clear();
        status.error.clear();
        status.has_rssi = false;
        status.scanning = false;
        status.internet = NetworkStatus::Internet::unknown;
        status.networks.clear();
    });
    return {};
}
NetworkStatus Network::status() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}
void Network::set_internet(NetworkStatus::Internet value) {
    mark([&](NetworkStatus &status) { status.internet = value; });
}
void Network::set_hostname(const std::string &name) {
    hostname_ = name;
    if (interface_ && !name.empty())
        esp_netif_set_hostname(interface_, name.c_str());
}
Status Network::scan() {
    if (!started_)
        return Status::failure("network_off", "Wi-Fi is off");
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (status_.scanning)
            return {};
    }
#if CONFIG_SC_BOARD_EMULATED
    mark([](NetworkStatus &status) {
        status.networks = {{"QEMU-Virtual-AP", -45, true}, {"QEMU-Open", -70, false}};
        status.scanning = false;
    });
    return {};
#endif
    wifi_scan_config_t config{};
    auto s = idf_status(esp_wifi_scan_start(&config, false), "Wi-Fi scan");
    if (s.ok())
        mark([](NetworkStatus &status) { status.scanning = true; });
    return s;
}
void Network::collect_scan() {
    uint16_t count = 0;
    std::vector<wifi_ap_record_t> found;
    if (esp_wifi_scan_get_ap_num(&count) == ESP_OK && count) {
        count = std::min<uint16_t>(count, 32);
        found.resize(count);
        if (esp_wifi_scan_get_ap_records(&count, found.data()) != ESP_OK)
            count = 0;
        found.resize(count);
    }
    std::sort(found.begin(), found.end(), [](const wifi_ap_record_t &a, const wifi_ap_record_t &b) { return a.rssi > b.rssi; });
    std::vector<WifiScanEntry> list;
    for (const auto &record : found) {
        const std::string ssid(reinterpret_cast<const char *>(record.ssid), strnlen(reinterpret_cast<const char *>(record.ssid), 32));
        if (ssid.empty() || !printable_utf8(ssid) || list.size() >= max_scan_results ||
            std::any_of(list.begin(), list.end(), [&](const WifiScanEntry &e) { return e.ssid == ssid; }))
            continue;
        list.push_back({ssid, record.rssi, record.authmode != WIFI_AUTH_OPEN});
    }
    mark([&](NetworkStatus &status) { status.networks = std::move(list); status.scanning = false; });
}
void Network::tick(uint64_t now) {
    if (!started_)
        return;
#if CONFIG_SC_BOARD_EMULATED
    return;
#endif
    bool reconnect = false, refresh = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (retry_pending_ && now >= retry_at_ && !connected_.load()) {
            retry_pending_ = false;
            reconnect = true;
        }
        if (connected_.load() && now - rssi_at_ >= 5000) {
            rssi_at_ = now;
            refresh = true;
        }
    }
    if (reconnect) {
        const auto error = esp_wifi_connect();
        if (error != ESP_OK) {
            std::lock_guard<std::mutex> lock(mutex_);
            retry_at_ = now + backoff_ms(attempts_);
            retry_pending_ = true;
            ++attempts_;
        }
    }
    if (scan_done_.exchange(false))
        collect_scan();
    if (refresh) {
        wifi_ap_record_t record{};
        if (esp_wifi_sta_get_ap_info(&record) == ESP_OK)
            mark([&](NetworkStatus &status) {
                // Report signal in 4 dB steps so the state root is not republished for every fluctuation.
                if (!status.has_rssi || std::abs(status.rssi - record.rssi) >= 4) {
                    status.rssi = record.rssi;
                    status.has_rssi = true;
                }
            });
    }
}
} // namespace smoothie_control::platform
