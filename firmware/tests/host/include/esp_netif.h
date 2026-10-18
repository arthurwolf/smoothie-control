#pragma once
#include "network_state.hpp"
struct esp_netif_t {};
inline esp_err_t esp_netif_init(){return network_double::call("netif_init");}
inline esp_netif_t* esp_netif_create_default_wifi_sta(){network_double::call("interface_create");static esp_netif_t interface;return network_double::fail_interface?nullptr:&interface;}
inline void esp_netif_destroy_default_wifi(esp_netif_t*){network_double::call("interface_destroy");}
struct ip_event_got_ip_t {struct {struct {uint32_t addr=0;} ip;} ip_info;};
inline esp_err_t esp_netif_set_hostname(esp_netif_t*,const char* name){network_double::hostname=name;return network_double::call("netif_hostname");}
