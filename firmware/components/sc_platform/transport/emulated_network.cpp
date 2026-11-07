#include <sdkconfig.h>
#if CONFIG_SC_BOARD_EMULATED
#include "sc_platform/network.hpp"
#include <esp_eth.h>
#include <esp_eth_netif_glue.h>
#include <esp_log.h>
#include <sys/time.h>
#include <ctime>

namespace smoothie_control::platform {
void Network::ethernet_event(void *context, esp_event_base_t base, int32_t event_id, void *data) {
    auto &self = *static_cast<Network *>(context);
    if (base == IP_EVENT && event_id == IP_EVENT_ETH_GOT_IP && data) {
        const auto &event = *static_cast<ip_event_got_ip_t *>(data);
        // Ignore events belonging to another interface, or queued before an explicit stop.
        if (event.esp_netif == self.interface_ && self.ethernet_running_.load() && event.ip_info.ip.addr) {
            self.got_ip(event.ip_info.ip.addr);
            ESP_LOGW("sc_network", "QEMU OpenETH acquired real IP: %s (Wi-Fi radio simulated)", self.status().ip.c_str());
        }
        return;
    }
    if (base == IP_EVENT && event_id == IP_EVENT_ETH_LOST_IP && data) {
        if (static_cast<ip_event_got_ip_t *>(data)->esp_netif != self.interface_) return;
        self.connected_.store(false);
        self.mark([&](NetworkStatus &status) {
            status.state = self.ethernet_running_.load() ? NetworkStatus::State::connecting : NetworkStatus::State::no_credentials;
            status.ip.clear();
            status.has_rssi = false;
            status.internet = NetworkStatus::Internet::unknown;
        });
        return;
    }
    if (base != ETH_EVENT || !data || *static_cast<esp_eth_handle_t *>(data) != self.ethernet_)
        return;
    if (event_id != ETHERNET_EVENT_DISCONNECTED && event_id != ETHERNET_EVENT_STOP)
        return;
    self.connected_.store(false);
    self.mark([&](NetworkStatus &status) {
        status.state = self.ethernet_running_.load() ? NetworkStatus::State::connecting : NetworkStatus::State::no_credentials;
        status.ip.clear();
        status.has_rssi = false;
        status.internet = NetworkStatus::Internet::unknown;
    });
}

Status Network::start_emulated(const std::string &ssid) {
#ifdef SC_EMULATOR_BUILD_EPOCH
    // Never rewind a clock that a test or a later time source already set.
    // This is emulator-only build UTC, not a hardware RTC or time-sync claim.
    if (time(nullptr) < SC_EMULATOR_BUILD_EPOCH) {
        timeval clock{static_cast<time_t>(SC_EMULATOR_BUILD_EPOCH), 0};
        if (settimeofday(&clock, nullptr) != 0)
            return Status::failure("network_clock_failed", "emulator build UTC");
        ESP_LOGW("sc_network", "QEMU UTC seeded from build time for certificate validity checks");
    }
#endif
    // esp_netif_init initializes lwIP once process-wide. ESP-IDF does not support
    // tearing lwIP down between station reconfigurations.
    auto status = idf_status(esp_netif_init(), "emulated network stack init");
    if (!status.ok()) return status;
    auto error = esp_event_loop_create_default();
    if (error != ESP_OK && error != ESP_ERR_INVALID_STATE)
        return idf_status(error, "emulated network event loop");
    event_loop_owned_ = error == ESP_OK;
    const esp_netif_config_t netif_config = ESP_NETIF_DEFAULT_ETH();
    interface_ = esp_netif_new(&netif_config);
    if (!interface_) return Status::failure("resource_limit", "emulated Ethernet interface");
    if (!hostname_.empty()) esp_netif_set_hostname(interface_, hostname_.c_str());
    eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
    ethernet_mac_ = esp_eth_mac_new_openeth(&mac_config);
    eth_phy_config_t phy_config = ETH_PHY_DEFAULT_CONFIG();
    // OpenCores QEMU exposes its DP83848 model at DEFAULT_PHY (address 1).
    phy_config.phy_addr = 1;
    phy_config.reset_gpio_num = -1;
    ethernet_phy_ = esp_eth_phy_new_dp83848(&phy_config);
    if (!ethernet_mac_ || !ethernet_phy_)
        return Status::failure("resource_limit", "emulated Ethernet MAC/PHY");
    const esp_eth_config_t config = ETH_DEFAULT_CONFIG(ethernet_mac_, ethernet_phy_);
    status = idf_status(esp_eth_driver_install(&config, &ethernet_), "emulated Ethernet driver");
    if (!status.ok()) return status;
    // QEMU's OpenETH MAC has no burned-in ESP station address.
    uint8_t mac[] = {0x02, 0x53, 0x43, 0x00, 0x00, 0x01};
    status = idf_status(esp_eth_ioctl(ethernet_, ETH_CMD_S_MAC_ADDR, mac), "emulated Ethernet MAC address");
    if (!status.ok()) return status;
    ethernet_glue_ = esp_eth_new_netif_glue(ethernet_);
    if (!ethernet_glue_) return Status::failure("resource_limit", "emulated Ethernet glue");
    status = idf_status(esp_netif_attach(interface_, ethernet_glue_), "emulated Ethernet attach");
    if (!status.ok()) return status;
    status = idf_status(esp_event_handler_instance_register(ETH_EVENT, ESP_EVENT_ANY_ID, ethernet_event, this, &wifi_handler_), "emulated Ethernet events");
    if (!status.ok()) return status;
    status = idf_status(esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID, ethernet_event, this, &ip_handler_), "emulated address events");
    if (!status.ok()) return status;
    started_.store(true);
    ESP_LOGW("sc_network", "QEMU virtual Ethernet ready; Wi-Fi scans/credentials are simulated");
    if (ssid.empty()) return {};
    ethernet_running_.store(true);
    status = idf_status(esp_eth_start(ethernet_), "emulated Ethernet start");
    if (!status.ok()) ethernet_running_.store(false);
    return status;
}

Status Network::shutdown_emulated() {
    ethernet_running_.store(false);
    if (ethernet_) {
        // IDF 5.5.2 transitions its FSM to STOP before fallible timer/event
        // operations. Even an error here must proceed to uninstall; retrying
        // stop alone would remain ESP_ERR_INVALID_STATE forever. Uninstall
        // itself verifies stopped state and exclusive ownership.
        const auto error = esp_eth_stop(ethernet_);
        if (error != ESP_OK && error != ESP_ERR_INVALID_STATE)
            ESP_LOGW("sc_network", "emulated Ethernet stop reported %s; checking uninstall", esp_err_to_name(error));
    }
    if (wifi_handler_) {
        auto status = idf_status(esp_event_handler_instance_unregister(ETH_EVENT, ESP_EVENT_ANY_ID, wifi_handler_), "emulated Ethernet events detach");
        if (!status.ok()) return status;
        wifi_handler_ = nullptr;
    }
    if (ip_handler_) {
        auto status = idf_status(esp_event_handler_instance_unregister(IP_EVENT, ESP_EVENT_ANY_ID, ip_handler_), "emulated address events detach");
        if (!status.ok()) return status;
        ip_handler_ = nullptr;
    }
    if (ethernet_glue_) {
        auto status = idf_status(esp_eth_del_netif_glue(ethernet_glue_), "emulated Ethernet glue detach");
        if (!status.ok()) return status;
        ethernet_glue_ = nullptr;
    }
    if (ethernet_) {
        auto status = idf_status(esp_eth_driver_uninstall(ethernet_), "emulated Ethernet uninstall");
        if (!status.ok()) return status;
        ethernet_ = nullptr;
    }
    if (ethernet_mac_) {
        auto status = idf_status(ethernet_mac_->del(ethernet_mac_), "emulated MAC delete");
        if (!status.ok()) return status;
        ethernet_mac_ = nullptr;
    }
    if (ethernet_phy_) {
        auto status = idf_status(ethernet_phy_->del(ethernet_phy_), "emulated PHY delete");
        if (!status.ok()) return status;
        ethernet_phy_ = nullptr;
    }
    if (interface_) {
        esp_netif_destroy(interface_);
        interface_ = nullptr;
    }
    if (event_loop_owned_) {
        auto status = idf_status(esp_event_loop_delete_default(), "emulated event loop delete");
        if (!status.ok()) return status;
        event_loop_owned_ = false;
    }
    // All callbacks are detached now; an in-flight GOT_IP cannot republish a
    // connection after the public shutdown call cleared it initially.
    connected_.store(false);
    started_.store(false);
    return {};
}
} // namespace smoothie_control::platform
#endif
