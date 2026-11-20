#pragma once
#include "network_state.hpp"
#include <algorithm>
#include <cstdint>
#include <functional>
struct wifi_init_config_t {};
#define WIFI_INIT_CONFIG_DEFAULT() wifi_init_config_t{}
inline constexpr int WIFI_AUTH_OPEN=0,WIFI_AUTH_WPA2_PSK=3,WIFI_REASON_MIC_FAILURE=14,WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT=15,WIFI_REASON_NO_AP_FOUND=201,WIFI_REASON_AUTH_FAIL=202,WIFI_REASON_HANDSHAKE_TIMEOUT=204,WIFI_REASON_CONNECTION_FAIL=205,WIFI_STORAGE_RAM=0,WIFI_MODE_STA=1,WIFI_IF_STA=0;
inline constexpr esp_err_t ESP_ERR_WIFI_NOT_CONNECT = 0x3007;
inline constexpr esp_err_t ESP_ERR_WIFI_TIMEOUT = 0x300c;
inline constexpr esp_err_t ESP_ERR_WIFI_STATE = 0x3006;
struct wifi_config_t {struct {uint8_t ssid[32]{},password[64]{};struct {int authmode=0;} threshold;} sta;};
namespace network_double {inline wifi_config_t config; inline std::function<void()> during_config, during_scan, during_connect, during_ap_info;}
inline esp_err_t esp_wifi_init(wifi_init_config_t*){return network_double::call("wifi_init");}
inline esp_err_t esp_wifi_set_storage(int){return network_double::call("wifi_storage");}
inline esp_err_t esp_wifi_set_mode(int){return network_double::call("wifi_mode");}
inline esp_err_t esp_wifi_set_config(int,const wifi_config_t* c){if(network_double::during_config)network_double::during_config();network_double::config=*c;return network_double::call("wifi_config");}
inline esp_err_t esp_wifi_start(){return network_double::call("wifi_start");}
inline esp_err_t esp_wifi_connect(){if(network_double::during_connect)network_double::during_connect();return network_double::call("wifi_connect");}
inline esp_err_t esp_wifi_stop(){return network_double::call("wifi_stop");}
inline esp_err_t esp_wifi_deinit(){return network_double::call("wifi_deinit");}
struct wifi_event_sta_disconnected_t {uint8_t reason=0;};
struct wifi_event_sta_connected_t {uint8_t ssid[32]{},ssid_len=0;};
struct wifi_event_sta_scan_done_t {uint32_t status=0; uint8_t number=0, scan_id=0;};
struct wifi_scan_config_t {};
struct wifi_ap_record_t {uint8_t ssid[33]{};int8_t rssi=0;int authmode=0;};
namespace network_double {
inline std::vector<wifi_ap_record_t> scan_results;
inline wifi_ap_record_t station_record;
inline unsigned scan_listed=0;
inline bool enforce_scan_list_cleanup=false, scan_list_retained=false, scan_was_blocking=false;
}
inline esp_err_t esp_wifi_disconnect(){return network_double::call("wifi_disconnect");}
inline esp_err_t esp_wifi_scan_start(const wifi_scan_config_t*,bool blocking){network_double::scan_was_blocking=blocking;if(network_double::during_scan)network_double::during_scan();if(network_double::enforce_scan_list_cleanup && network_double::scan_list_retained)return ESP_FAIL;auto e=network_double::call("wifi_scan_start");if(!e && network_double::enforce_scan_list_cleanup)network_double::scan_list_retained=true;return e;}
inline esp_err_t esp_wifi_scan_stop(){return network_double::call("wifi_scan_stop");}
inline esp_err_t esp_wifi_scan_get_ap_num(uint16_t* n){auto e=network_double::call("wifi_scan_count");*n=uint16_t(network_double::scan_results.size());return e;}
inline esp_err_t esp_wifi_scan_get_ap_records(uint16_t* n,wifi_ap_record_t* out){auto e=network_double::call("wifi_scan_records");if(e)return e;uint16_t c=std::min<size_t>(*n,network_double::scan_results.size());for(uint16_t i=0;i<c;++i)out[i]=network_double::scan_results[i];*n=c;network_double::scan_list_retained=false;return ESP_OK;}
inline esp_err_t esp_wifi_clear_ap_list(){auto e=network_double::call("wifi_clear_list");if(!e)network_double::scan_list_retained=false;return e;}
inline esp_err_t esp_wifi_sta_get_ap_info(wifi_ap_record_t* r){auto e=network_double::call("wifi_ap_info");*r=network_double::station_record;if(network_double::during_ap_info)network_double::during_ap_info();return e;}
