#include <sdkconfig.h>
#include <esp_log.h>
#include "sc_platform/network.hpp"
#include "sc_platform/boot_trace.hpp"
#include <cstdio>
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
    case NetworkStatus::State::disconnected: return "disconnected";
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
    case WIFI_REASON_AUTH_FAIL: case WIFI_REASON_MIC_FAILURE: return "authentication_failed";
    case WIFI_REASON_HANDSHAKE_TIMEOUT: case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT: return "handshake_timeout";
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
        uint32_t codepoint = more == 0 ? c : c & (0x7f >> (more + 1));
        for (size_t k = 1; k <= more; ++k) {
            const uint8_t next = uint8_t(text[i + k]);
            if ((next & 0xc0) != 0x80)
                return false;
            codepoint = (codepoint << 6) | (next & 0x3f);
        }
        if ((more == 1 && codepoint < 0x80) || (more == 2 && codepoint < 0x800) ||
            (more == 3 && codepoint < 0x10000) || (codepoint >= 0xd800 && codepoint <= 0xdfff) ||
            codepoint > 0x10ffff || (codepoint >= 0x80 && codepoint <= 0x9f))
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
    if (!status.scan_error.empty())
        root["scan_error"] = status.scan_error;
#if CONFIG_SC_BOARD_EMULATED
    root["backend"] = "qemu_openeth";
    root["wifi_simulated"] = true;
#endif
    JsonValue::Array networks;
    networks.reserve(status.networks.size());
    for (const auto &entry : status.networks)
        networks.push_back(JsonValue::Object{{"ssid", entry.ssid}, {"rssi", double(entry.rssi)}, {"secure", entry.secure}});
    root["networks"] = std::move(networks);
    return root;
}
std::string network_debug_json(const NetworkStatus &status) {
    static const char *const states[] = {"off", "no_credentials", "connecting", "connected", "failed", "disconnected"};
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
    if (!status.scan_error.empty())
        out += ",\"scan_error\":" + quoted(status.scan_error);
    if (status.disconnect_reason_count) {
        out += ",\"disconnect_reasons\":[";
        for (size_t i = 0; i < status.disconnect_reason_count; ++i) {
            if (i) out += ',';
            out += std::to_string(status.disconnect_reasons[i]);
        }
        out += ']';
    }
    return out + ",\"scanning\":" + (status.scanning ? "true" : "false") + ",\"networks\":" + std::to_string(status.networks.size()) + "}";
}
void Network::mark(const std::function<void(NetworkStatus &)> &change) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto before = status_;
    change(status_);
    if (status_.state != before.state || status_.internet != before.internet || status_.ssid != before.ssid || status_.ip != before.ip ||
        status_.error != before.error || status_.scan_error != before.scan_error || status_.rssi != before.rssi || status_.has_rssi != before.has_rssi ||
        status_.scanning != before.scanning || status_.networks.size() != before.networks.size() ||
        !std::equal(status_.networks.begin(), status_.networks.end(), before.networks.begin(), before.networks.end(),
                    [](const WifiScanEntry &a, const WifiScanEntry &b) { return a.ssid == b.ssid && a.rssi == b.rssi && a.secure == b.secure; }))
        dirty_.store(true);
}
void Network::disconnected(int reason) {
    std::lock_guard<std::mutex> lock(mutex_);
    connected_.store(false);
    associated_ = false;
    if (!wanted_)
        return;
    if (status_.disconnect_reason_count == status_.disconnect_reasons.size()) {
        std::move(status_.disconnect_reasons.begin() + 1, status_.disconnect_reasons.end(), status_.disconnect_reasons.begin());
        --status_.disconnect_reason_count;
    }
    status_.disconnect_reasons[status_.disconnect_reason_count++] = reason;
    // Link recovery only. Transport sessions/commands are never replayed.
    retry_at_ = now_ms() + backoff_ms(attempts_);
    retry_pending_ = true;
    ++attempts_;
    status_.state = attempts_ >= 3 ? NetworkStatus::State::failed : NetworkStatus::State::connecting;
    // ESP-IDF can follow a handshake timeout with a generic connection failure
    // before the next retry is started. Retain the specific observed reason
    // until another attempt, a distinct reason, or a successful connection.
    if (reason != WIFI_REASON_CONNECTION_FAIL ||
        (status_.error != "authentication_failed" && status_.error != "handshake_timeout"))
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
    if (!wanted_ || !address)
        return; // Ignore a queued DHCP event after an explicit disconnect or forget.
#if !CONFIG_SC_BOARD_EMULATED
    if (!associated_)
        return; // An address from the previous connection is not a new association.
#endif
    attempts_ = 0;
    retry_pending_ = false;
    rssi_at_ = 0;
    connected_.store(true);
    status_.state = NetworkStatus::State::connected;
    status_.ip = text;
    status_.error.clear();
    if (status_.internet != NetworkStatus::Internet::checking)
        status_.internet = NetworkStatus::Internet::unknown;
    ip_generation_.fetch_add(1);
    dirty_.store(true);
}
void Network::event(void *p, esp_event_base_t base, int32_t event, void *data) {
    auto *self = static_cast<Network *>(p);
    if (base == IP_EVENT && event == IP_EVENT_STA_GOT_IP)
        self->got_ip(data ? static_cast<ip_event_got_ip_t *>(data)->ip_info.ip.addr : 0);
    if (base == WIFI_EVENT && event == WIFI_EVENT_STA_CONNECTED && data) {
        const auto &connection = *static_cast<wifi_event_sta_connected_t *>(data);
        std::lock_guard<std::mutex> lock(self->mutex_);
        self->associated_ = self->wanted_ && self->attempt_started_ && connection.ssid_len <= sizeof(connection.ssid) &&
                            self->status_.ssid.size() == connection.ssid_len &&
                            std::memcmp(self->status_.ssid.data(), connection.ssid, connection.ssid_len) == 0;
    }
    if (base == WIFI_EVENT && event == WIFI_EVENT_STA_DISCONNECTED)
        self->disconnected(data ? static_cast<wifi_event_sta_disconnected_t *>(data)->reason : 0);
}
Status Network::start(const std::string &ssid, const std::string &password) {
    std::lock_guard<std::mutex> radio_lock(radio_mutex_);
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
        associated_ = false;
        attempt_started_ = false;
        status_ = {};
        status_.ssid = ssid;
        status_.state = ssid.empty() ? NetworkStatus::State::no_credentials : NetworkStatus::State::connecting;
        dirty_.store(true);
    }
    const auto start_failed = [this](Status failure) {
        mark([&](NetworkStatus &status) {
            status.state = NetworkStatus::State::failed;
            status.error = "Wi-Fi start failed: " + failure.code;
            status.scan_error = "Wi-Fi could not start";
        });
        return failure;
    };
#if CONFIG_SC_BOARD_EMULATED
    auto emulated = start_emulated(ssid);
    return emulated.ok() ? emulated : start_failed(emulated);
#endif
    boot_trace_stage("wifi:netif_init"); // DIAG(wifi-2026-11-07): remove once the scan hang is fixed
    auto s = idf_status(esp_netif_init(), "network interface library");
    if (!s.ok())
        return start_failed(s);
    boot_trace_stage("wifi:event_loop"); // DIAG(wifi-2026-11-07): remove once the scan hang is fixed
    auto error = esp_event_loop_create_default();
    if (error != ESP_OK && error != ESP_ERR_INVALID_STATE)
        return start_failed(idf_status(error, "event loop"));
    event_loop_owned_ = error == ESP_OK;
    boot_trace_stage("wifi:create_sta"); // DIAG(wifi-2026-11-07): remove once the scan hang is fixed
    interface_ = esp_netif_create_default_wifi_sta();
    if (!interface_)
        return start_failed(Status::failure("resource_limit", "Wi-Fi interface"));
    if (!hostname_.empty())
        esp_netif_set_hostname(interface_, hostname_.c_str());
    boot_trace_stage("wifi:wifi_init"); // DIAG(wifi-2026-11-07): remove once the scan hang is fixed
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    s = idf_status(esp_wifi_init(&init), "Wi-Fi init");
    if (!s.ok())
        return start_failed(s);
    initialized_ = true;
    s = idf_status(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &Network::event, this, &wifi_handler_), "Wi-Fi handler");
    if (!s.ok())
        return start_failed(s);
    s = idf_status(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &Network::event, this, &ip_handler_), "IP handler");
    if (!s.ok())
        return start_failed(s);
    boot_trace_stage("wifi:set_mode"); // DIAG(wifi-2026-11-07): remove once the scan hang is fixed
    wifi_config_t config{};
    memcpy(config.sta.ssid, ssid.data(), ssid.size());
    memcpy(config.sta.password, password.data(), password.size());
    config.sta.threshold.authmode = password.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;
    s = idf_status(esp_wifi_set_storage(WIFI_STORAGE_RAM), "Wi-Fi RAM settings");
    if (!s.ok())
        return start_failed(s);
    s = idf_status(esp_wifi_set_mode(WIFI_MODE_STA), "Wi-Fi station mode");
    if (!s.ok())
        return start_failed(s);
    s = idf_status(esp_wifi_set_config(WIFI_IF_STA, &config), "Wi-Fi configuration");
    if (!s.ok())
        return start_failed(s);
    boot_trace_stage("wifi:wifi_start"); // DIAG(wifi-2026-11-07): remove once the scan hang is fixed
    s = idf_status(esp_wifi_start(), "Wi-Fi start");
    if (!s.ok())
        return start_failed(s);
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
    // Mains-powered 5-inch panel serving the web console: with the default modem sleep, pings took
    // 40-150 ms and the first web request after boot could wait about a minute for a retransmission.
    (void)esp_wifi_set_ps(WIFI_PS_NONE);
#endif
    started_.store(true);
    if (ssid.empty())
        return {};
    {
        std::lock_guard<std::mutex> lock(mutex_);
        attempt_started_ = true;
    }
    s = idf_status(esp_wifi_connect(), "Wi-Fi connect");
    if (!s.ok()) {
        // The radio is up, so the tick keeps retrying with backoff instead of giving up.
        std::lock_guard<std::mutex> lock(mutex_);
        if (connected_.load())
            return {}; // The successful IP event supersedes the late driver error.
        retry_at_ = now_ms() + backoff_ms(attempts_);
        retry_pending_ = true;
        ++attempts_;
        status_.state = NetworkStatus::State::failed;
        status_.error = "connect_failed";
        dirty_.store(true);
        return Status::failure("network_connect_retrying", s.message);
    }
    return s;
}
Status Network::reconfigure(const std::string &ssid, const std::string &password) {
    if (ssid.size() > 32 || password.size() > 64)
        return Status::failure("network_config_invalid", "SSID/password bounds");
#if !CONFIG_SC_BOARD_EMULATED
    if (!started_) {
        // A failed start may still own the event loop, interface or handlers.
        // Tear those down before trying to start the station again.
        auto stopped = shutdown();
        if (!stopped.ok()) return stopped;
        return start(ssid, password);
    }
#endif
#if CONFIG_SC_BOARD_EMULATED
    // Also clean partial initialization after a failed start, when started_
    // remains false but the interface or event loop may already be owned.
    // Detach the old event owner before creating the next interface.
    auto stopped = shutdown();
    if (!stopped.ok()) return stopped;
    return start(ssid, password);
#endif
    std::lock_guard<std::mutex> radio_lock(radio_mutex_);
    wifi_config_t config{};
    memcpy(config.sta.ssid, ssid.data(), ssid.size());
    memcpy(config.sta.password, password.data(), password.size());
    config.sta.threshold.authmode = password.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;
    {
        // Configuration can itself trigger callbacks. Invalidate the old link
        // before invoking the driver so it cannot publish an obsolete address.
        std::lock_guard<std::mutex> lock(mutex_);
        connected_.store(false);
        wanted_ = false;
        associated_ = false;
        attempt_started_ = false;
        retry_pending_ = false;
        status_.state = NetworkStatus::State::connecting;
        status_.ip.clear();
        status_.has_rssi = false;
        status_.internet = NetworkStatus::Internet::unknown;
        dirty_.store(true);
    }
    auto s = idf_status(esp_wifi_set_config(WIFI_IF_STA, &config), "Wi-Fi configuration");
    if (!s.ok()) {
        std::lock_guard<std::mutex> lock(mutex_);
        connected_.store(false);
        wanted_ = false;
        associated_ = false;
        retry_pending_ = false;
        status_.state = NetworkStatus::State::failed;
        status_.error = "configuration_failed";
        status_.ip.clear();
        status_.has_rssi = false;
        status_.internet = NetworkStatus::Internet::unknown;
        dirty_.store(true);
        return s;
    }
    const auto disconnect_result = esp_wifi_disconnect();
    if (disconnect_result != ESP_OK && disconnect_result != ESP_ERR_WIFI_NOT_CONNECT) {
        std::lock_guard<std::mutex> lock(mutex_);
        status_.state = NetworkStatus::State::failed;
        status_.error = "disconnect_failed";
        dirty_.store(true);
        return idf_status(disconnect_result, "Wi-Fi disconnect before reconfiguration");
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        connected_.store(false);
        attempts_ = 0;
        wanted_ = !ssid.empty();
        associated_ = false;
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
    return {};
}
Status Network::disconnect() {
    std::lock_guard<std::mutex> radio_lock(radio_mutex_);
    if (!started_)
        return Status::failure("network_off", "Wi-Fi is off");
#if CONFIG_SC_BOARD_EMULATED
    auto stopped = shutdown_emulated();
    if (!stopped.ok()) return stopped;
#else
    const auto result = esp_wifi_disconnect();
    if (result != ESP_OK && result != ESP_ERR_WIFI_NOT_CONNECT)
        return idf_status(result, "Wi-Fi disconnect");
#endif
    std::lock_guard<std::mutex> lock(mutex_);
    connected_.store(false);
    wanted_ = false;
    associated_ = false;
    retry_pending_ = false;
    status_.state = NetworkStatus::State::disconnected;
    status_.ip.clear();
    status_.error.clear();
    status_.has_rssi = false;
    status_.internet = NetworkStatus::Internet::unknown;
    dirty_.store(true);
    return {};
}
Status Network::shutdown() {
    std::lock_guard<std::mutex> radio_lock(radio_mutex_);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        connected_.store(false);
        wanted_ = false;
        associated_ = false;
        retry_pending_ = false;
        status_.state = NetworkStatus::State::failed;
        status_.error = "Wi-Fi shutdown incomplete";
        status_.ip.clear();
        status_.has_rssi = false;
        status_.internet = NetworkStatus::Internet::unknown;
        dirty_.store(true);
    }
#if CONFIG_SC_BOARD_EMULATED
    auto stopped = shutdown_emulated();
    if (!stopped.ok()) return stopped;
#endif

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
        if (status.scan_error != "Wi-Fi is off") status.scan_error.clear();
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
Network::Link Network::link() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return {status_.state, status_.internet, ip_generation_.load()};
}
bool Network::set_internet(NetworkStatus::Internet value, uint32_t generation) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (status_.state != NetworkStatus::State::connected || generation != ip_generation_.load()) return false;
    if (status_.internet != value) {
        status_.internet = value;
        dirty_.store(true);
    }
    return true;
}
void Network::set_hostname(const std::string &name) {
    std::lock_guard<std::mutex> radio_lock(radio_mutex_);
    hostname_ = name;
    if (interface_ && !name.empty())
        esp_netif_set_hostname(interface_, name.c_str());
}
void Network::cancel_scan() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!scan_in_flight_ && !status_.scanning) return;
    ++scan_generation_;
    scan_retry_at_ = 0;
    status_.scanning = false;
    status_.networks.clear();
    status_.scan_error = scan_in_flight_ ? "Scan cancelled; waiting for Wi-Fi" : "Scan cancelled";
    dirty_.store(true);
}
Status Network::scan(bool enabled) {
    uint64_t generation = 0;
    bool defer_for_reconnect = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!enabled || !started_.load()) {
            ++scan_generation_;
            scan_retry_at_ = 0;
            status_.scanning = false;
            status_.scan_error = "Wi-Fi is off";
            status_.networks.clear();
            dirty_.store(true);
            return Status::failure("network_off", "Wi-Fi is off");
        }
        if (scan_in_flight_ || status_.scanning) {
            if (!status_.scanning) status_.scan_error = "Waiting for previous scan";
            dirty_.store(true);
            return Status::failure("network_busy", "A scan is already in progress");
        }
        if (scan_timeout_latched_) {
            status_.scan_error = "Wi-Fi scan timed out; restart display";
            dirty_.store(true);
            return Status::failure("network_busy", "Restart display before scanning again");
        }
        if (!scan_submit_) {
            status_.scan_error = "Scan worker unavailable";
            dirty_.store(true);
            return Status::failure("network_unavailable", "Scan worker unavailable");
        }
        generation = ++scan_generation_;
        scan_started_at_ = now_ms();
        defer_for_reconnect = retry_pending_ && scan_started_at_ >= retry_at_ && !connected_.load();
        scan_in_flight_ = !defer_for_reconnect;
        scan_retry_at_ = defer_for_reconnect ? std::max<uint64_t>(1, scan_started_at_) : 0;
        status_.networks.clear();
        status_.scanning = true;
        status_.scan_error.clear();
        dirty_.store(true);
    }
    if (!defer_for_reconnect && !submit_scan(generation)) return Status::failure("network_busy", "Scan worker unavailable");
    return {};
}
bool Network::submit_scan(uint64_t generation) {
    const auto lifetime = scan_lifetime_;
    const auto failed = [lifetime, generation] {
        std::lock_guard<std::mutex> guard(lifetime->mutex);
        auto *owner = lifetime->owner;
        if (!owner) return;
        std::lock_guard<std::mutex> lock(owner->mutex_);
        owner->scan_in_flight_ = false;
        if (owner->scan_generation_ == generation) {
            owner->status_.scanning = false;
            owner->status_.scan_error = "Scan worker failed";
            owner->dirty_.store(true);
        }
    };
    if (!scan_submit_([lifetime, generation] {
            std::lock_guard<std::mutex> guard(lifetime->mutex);
            if (lifetime->owner) lifetime->owner->run_scan(generation);
        }, failed)) {
        failed();
        return false;
    }
    return true;
}
void Network::run_scan(uint64_t generation) {
    std::vector<WifiScanEntry> list;
    std::string error;
    bool driver_timed_out = false, driver_connecting = false;
    {
        std::lock_guard<std::mutex> radio_lock(radio_mutex_);
        bool active = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            active = scan_generation_ == generation && status_.scanning;
        }
        if (!active || !started_.load()) {
            error = "Scan cancelled";
        } else {
#if CONFIG_SC_BOARD_EMULATED
            list = {{"QEMU-Virtual-AP (simulated)", -45, true}, {"QEMU-Open (simulated)", -70, false}};
#else
            wifi_scan_config_t config{};
            const auto started = esp_wifi_scan_start(&config, true);
            if (started != ESP_OK) {
                esp_wifi_clear_ap_list();
                driver_timed_out = started == ESP_ERR_WIFI_TIMEOUT;
                driver_connecting = started == ESP_ERR_WIFI_STATE;
                error = driver_timed_out ? "Wi-Fi scan timed out; restart display" :
                    driver_connecting ? "Wi-Fi connecting; retrying scan" : "Scan could not start";
            } else {
                uint16_t count = 0;
                auto result = esp_wifi_scan_get_ap_num(&count);
                std::vector<wifi_ap_record_t> found;
                if (result == ESP_OK && count) {
                    count = std::min<uint16_t>(count, 32);
                    found.resize(count);
                    result = esp_wifi_scan_get_ap_records(&count, found.data());
                    if (result != ESP_OK) count = 0;
                    found.resize(count);
                }
                if (result != ESP_OK) {
                    esp_wifi_clear_ap_list();
                    error = "Could not read scan results";
                }
                std::sort(found.begin(), found.end(), [](const wifi_ap_record_t &a, const wifi_ap_record_t &b) { return a.rssi > b.rssi; });
                for (const auto &record : found) {
                    const std::string ssid(reinterpret_cast<const char *>(record.ssid), strnlen(reinterpret_cast<const char *>(record.ssid), 32));
                    if (ssid.empty() || !printable_utf8(ssid) || list.size() >= max_scan_results ||
                        std::any_of(list.begin(), list.end(), [&](const WifiScanEntry &entry) { return entry.ssid == ssid; }))
                        continue;
                    list.push_back({ssid, record.rssi, record.authmode != WIFI_AUTH_OPEN});
                }
            }
#endif
        }
    }
    std::lock_guard<std::mutex> lock(mutex_);
    scan_in_flight_ = false;
    if (driver_timed_out) scan_timeout_latched_ = true;
    if (scan_generation_ != generation || !status_.scanning) return;
    if (driver_connecting) {
        scan_retry_at_ = now_ms() + 1000;
        status_.scan_error = std::move(error);
        dirty_.store(true);
        return;
    }
    scan_retry_at_ = 0;
    status_.networks = std::move(list);
    status_.scanning = false;
    status_.scan_error = std::move(error);
    dirty_.store(true);
}
void Network::tick(uint64_t now) {
    uint64_t retry_generation = 0;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (status_.scanning && now >= scan_started_at_ && now - scan_started_at_ >= 30000) {
            ++scan_generation_;
            scan_retry_at_ = 0;
            status_.scanning = false;
            status_.networks.clear();
            status_.scan_error = scan_in_flight_ ? "Scan timed out; waiting for Wi-Fi" : "Scan timed out";
            dirty_.store(true);
        } else if (status_.scanning && !scan_in_flight_ && scan_retry_at_ && now >= scan_retry_at_ &&
                   !(retry_pending_ && now >= retry_at_ && !connected_.load())) {
            scan_in_flight_ = true;
            scan_retry_at_ = 0;
            retry_generation = scan_generation_;
        }
    }
    if (retry_generation) submit_scan(retry_generation);
    std::unique_lock<std::mutex> radio_lock(radio_mutex_, std::try_to_lock);
    if (!radio_lock.owns_lock())
        return;
    if (!started_)
        return;
#if CONFIG_SC_BOARD_EMULATED
    return;
#endif
    bool reconnect = false, refresh = false;
    uint32_t refresh_ip_generation = 0;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (retry_pending_ && now >= retry_at_ && !connected_.load() && !scan_in_flight_) {
            retry_pending_ = false;
            attempt_started_ = true;
            status_.state = NetworkStatus::State::connecting;
            status_.error.clear();
            dirty_.store(true);
            reconnect = true;
        }
        if (connected_.load() && now - rssi_at_ >= 5000) {
            rssi_at_ = now;
            refresh_ip_generation = ip_generation_.load();
            refresh = true;
        }
    }
    if (reconnect) {
        const auto error = esp_wifi_connect();
        if (error != ESP_OK) {
            std::lock_guard<std::mutex> lock(mutex_);
            // A matching IP event may have succeeded while the driver call was in flight.
            if (!connected_.load()) {
                retry_at_ = now + backoff_ms(attempts_);
                retry_pending_ = true;
                ++attempts_;
                status_.state = attempts_ >= 3 ? NetworkStatus::State::failed : NetworkStatus::State::connecting;
                status_.error = "connect_failed";
                dirty_.store(true);
            }
        }
    }
    if (refresh) {
        wifi_ap_record_t record{};
        if (esp_wifi_sta_get_ap_info(&record) == ESP_OK) {
            std::lock_guard<std::mutex> lock(mutex_);
            // The driver read may overlap a replacement connection.
            if (!connected_.load() || ip_generation_.load() != refresh_ip_generation) return;
            if (!status_.has_rssi || std::abs(status_.rssi - record.rssi) >= 4) {
                status_.rssi = record.rssi;
                status_.has_rssi = true;
                dirty_.store(true);
            }
        }
    }
}
} // namespace smoothie_control::platform

#if defined(ESP_PLATFORM) && __has_include("lwip/priv/tcp_priv.h")
#include "lwip/tcp.h"
#include "lwip/priv/tcp_priv.h"
#include "lwip/ip_addr.h"
#include "lwip/etharp.h"
namespace smoothie_control::platform {
namespace {
const char* tcp_state_name(int st) {
    static const char* const n[] = {"CLOSED","LISTEN","SYN_SENT","SYN_RCVD","ESTABLISHED","FIN_WAIT_1","FIN_WAIT_2","CLOSE_WAIT","CLOSING","LAST_ACK","TIME_WAIT"};
    return st >= 0 && st <= 10 ? n[st] : "?";
}
}
std::string network_tcp_diagnostics() {
    std::string out; char b[200]; int i = 0;
    for (const tcp_pcb_listen* l = tcp_listen_pcbs.listen_pcbs; l && i < 12; l = l->next, ++i) {
        std::snprintf(b, sizeof b, "listen%d=port%u ", i, (unsigned)l->local_port);
        out += b;
    }
    i = 0;
    for (const tcp_pcb* p = tcp_active_pcbs; p && i < 12; p = p->next, ++i) {
        std::snprintf(b, sizeof b, "tcp%d=%s:%u<%s:%u:wnd%u:sndbuf%u:unacked%d:unsent%d:nrtx%u:rto%d:flags%x ", i, tcp_state_name(p->state), (unsigned)p->local_port,
                      ipaddr_ntoa(&p->remote_ip), (unsigned)p->remote_port, (unsigned)p->rcv_wnd, (unsigned)p->snd_buf, p->unacked ? 1 : 0, p->unsent ? 1 : 0,
                      (unsigned)p->nrtx, (int)p->rto, (unsigned)p->flags);
        out += b;
    }
    int tw = 0; for (const tcp_pcb* p = tcp_tw_pcbs; p; p = p->next) ++tw;
    std::snprintf(b, sizeof b, "timewait=%d", tw); out += b;
    for (size_t i = 0; i < ARP_TABLE_SIZE; ++i) {
        ip4_addr_t* ip = nullptr; struct netif* nif = nullptr; struct eth_addr* mac = nullptr;
        if (etharp_get_entry(i, &ip, &nif, &mac) == 0 || !ip || !mac) continue;
        std::snprintf(b, sizeof b, " arp%u=%s/%02x:%02x:%02x:%02x:%02x:%02x", (unsigned)i, ip4addr_ntoa(ip),
                      mac->addr[0], mac->addr[1], mac->addr[2], mac->addr[3], mac->addr[4], mac->addr[5]);
        out += b;
    }
    return out;
}
} // namespace smoothie_control::platform
#else
namespace smoothie_control::platform {
std::string network_tcp_diagnostics() { return "unavailable"; }
}
#endif
