#pragma once
#include "network_state.hpp"
#include <cstdint>
struct wifi_init_config_t {};
#define WIFI_INIT_CONFIG_DEFAULT() wifi_init_config_t{}
inline constexpr int WIFI_AUTH_OPEN=0,WIFI_AUTH_WPA2_PSK=3,WIFI_STORAGE_RAM=0,WIFI_MODE_STA=1,WIFI_IF_STA=0;
struct wifi_config_t {struct {uint8_t ssid[32]{},password[64]{};struct {int authmode=0;} threshold;} sta;};
namespace network_double {inline wifi_config_t config;}
inline esp_err_t esp_wifi_init(wifi_init_config_t*){return network_double::call("wifi_init");}
inline esp_err_t esp_wifi_set_storage(int){return network_double::call("wifi_storage");}
inline esp_err_t esp_wifi_set_mode(int){return network_double::call("wifi_mode");}
inline esp_err_t esp_wifi_set_config(int,const wifi_config_t* c){network_double::config=*c;return network_double::call("wifi_config");}
inline esp_err_t esp_wifi_start(){return network_double::call("wifi_start");}
inline esp_err_t esp_wifi_connect(){return network_double::call("wifi_connect");}
inline esp_err_t esp_wifi_stop(){return network_double::call("wifi_stop");}
inline esp_err_t esp_wifi_deinit(){return network_double::call("wifi_deinit");}
