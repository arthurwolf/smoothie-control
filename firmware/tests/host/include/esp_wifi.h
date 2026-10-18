#pragma once
#include "network_state.hpp"
#include <algorithm>
#include <cstdint>
struct wifi_init_config_t {};
#define WIFI_INIT_CONFIG_DEFAULT() wifi_init_config_t{}
inline constexpr int WIFI_AUTH_OPEN=0,WIFI_AUTH_WPA2_PSK=3,WIFI_REASON_MIC_FAILURE=14,WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT=15,WIFI_REASON_NO_AP_FOUND=201,WIFI_REASON_AUTH_FAIL=202,WIFI_REASON_HANDSHAKE_TIMEOUT=204,WIFI_STORAGE_RAM=0,WIFI_MODE_STA=1,WIFI_IF_STA=0;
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
struct wifi_event_sta_disconnected_t {uint8_t reason=0;};
struct wifi_scan_config_t {};
struct wifi_ap_record_t {uint8_t ssid[33]{};int8_t rssi=0;int authmode=0;};
namespace network_double {
inline std::vector<wifi_ap_record_t> scan_results;
inline wifi_ap_record_t station_record;
inline unsigned scan_listed=0;
}
inline esp_err_t esp_wifi_disconnect(){return network_double::call("wifi_disconnect");}
inline esp_err_t esp_wifi_scan_start(const wifi_scan_config_t*,bool){return network_double::call("wifi_scan_start");}
inline esp_err_t esp_wifi_scan_get_ap_num(uint16_t* n){auto e=network_double::call("wifi_scan_count");*n=uint16_t(network_double::scan_results.size());return e;}
inline esp_err_t esp_wifi_scan_get_ap_records(uint16_t* n,wifi_ap_record_t* out){auto e=network_double::call("wifi_scan_records");if(e)return e;uint16_t c=std::min<size_t>(*n,network_double::scan_results.size());for(uint16_t i=0;i<c;++i)out[i]=network_double::scan_results[i];*n=c;return ESP_OK;}
inline esp_err_t esp_wifi_clear_ap_list(){return network_double::call("wifi_clear_list");}
inline esp_err_t esp_wifi_sta_get_ap_info(wifi_ap_record_t* r){auto e=network_double::call("wifi_ap_info");*r=network_double::station_record;return e;}
