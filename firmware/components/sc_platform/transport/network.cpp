#include "sc_platform/network.hpp"
#include <cstring>
namespace smoothie_control::platform {
void Network::event(void* p,esp_event_base_t base,int32_t event,void*){
    auto*self=static_cast<Network*>(p);
    if(base==IP_EVENT&&event==IP_EVENT_STA_GOT_IP){self->connected_.store(true);self->retries_.store(0);}
    if(base==WIFI_EVENT&&event==WIFI_EVENT_STA_DISCONNECTED){
        self->connected_.store(false);
        // Only link recovery. Transport sessions/commands are never replayed.
        if(self->retries_.fetch_add(1)<3)esp_wifi_connect();
    }
}
Status Network::start(const std::string& ssid,const std::string& password){
    if(ssid.empty()||ssid.size()>32||password.size()>64)return Status::failure("network_config_invalid","SSID/password bounds");
    if(initialized_||interface_||event_loop_owned_||wifi_handler_||ip_handler_)return {"network_busy","Explicit shutdown required before station reconfiguration"};
    connected_.store(false);retries_.store(0);
    auto s=idf_status(esp_netif_init(),"network interface library");if(!s.ok())return s;
    auto error=esp_event_loop_create_default();if(error!=ESP_OK&&error!=ESP_ERR_INVALID_STATE)return idf_status(error,"event loop");
    event_loop_owned_=error==ESP_OK;
    interface_=esp_netif_create_default_wifi_sta();if(!interface_)return Status::failure("resource_limit","Wi-Fi interface");
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();s=idf_status(esp_wifi_init(&init),"Wi-Fi init");if(!s.ok())return s;initialized_=true;
    s=idf_status(esp_event_handler_instance_register(WIFI_EVENT,ESP_EVENT_ANY_ID,&Network::event,this,&wifi_handler_),"Wi-Fi handler");if(!s.ok())return s;
    s=idf_status(esp_event_handler_instance_register(IP_EVENT,IP_EVENT_STA_GOT_IP,&Network::event,this,&ip_handler_),"IP handler");if(!s.ok())return s;
    wifi_config_t config{};memcpy(config.sta.ssid,ssid.data(),ssid.size());memcpy(config.sta.password,password.data(),password.size());
    config.sta.threshold.authmode=password.empty()?WIFI_AUTH_OPEN:WIFI_AUTH_WPA2_PSK;
    s=idf_status(esp_wifi_set_storage(WIFI_STORAGE_RAM),"Wi-Fi RAM settings");if(!s.ok())return s;
    s=idf_status(esp_wifi_set_mode(WIFI_MODE_STA),"Wi-Fi station mode");if(!s.ok())return s;
    s=idf_status(esp_wifi_set_config(WIFI_IF_STA,&config),"Wi-Fi configuration");if(!s.ok())return s;
    s=idf_status(esp_wifi_start(),"Wi-Fi start");if(!s.ok())return s;started_=true;
    return idf_status(esp_wifi_connect(),"Wi-Fi connect");
}
Status Network::shutdown(){
    connected_.store(false);retries_.store(100);
    if(wifi_handler_){auto s=idf_status(esp_event_handler_instance_unregister(WIFI_EVENT,ESP_EVENT_ANY_ID,wifi_handler_),"Wi-Fi handler detach");if(!s.ok())return s;wifi_handler_=nullptr;}
    if(ip_handler_){auto s=idf_status(esp_event_handler_instance_unregister(IP_EVENT,IP_EVENT_STA_GOT_IP,ip_handler_),"IP handler detach");if(!s.ok())return s;ip_handler_=nullptr;}
    if(started_){auto s=idf_status(esp_wifi_stop(),"Wi-Fi stop");if(!s.ok())return s;started_=false;}
    if(initialized_){auto s=idf_status(esp_wifi_deinit(),"Wi-Fi deinit");if(!s.ok())return s;initialized_=false;}
    if(interface_){esp_netif_destroy_default_wifi(interface_);interface_=nullptr;}
    if(event_loop_owned_){auto s=idf_status(esp_event_loop_delete_default(),"event loop delete");if(!s.ok())return s;event_loop_owned_=false;}
    return {};
}
}
