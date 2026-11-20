#pragma once
#include "network_state.hpp"
#include <cstdint>
using esp_event_base_t=const char*;
inline constexpr char WIFI_EVENT[]="wifi";
inline constexpr char IP_EVENT[]="ip";
inline constexpr int32_t ESP_EVENT_ANY_ID=-1,IP_EVENT_STA_GOT_IP=10,WIFI_EVENT_STA_DISCONNECTED=11,WIFI_EVENT_SCAN_DONE=12,WIFI_EVENT_STA_CONNECTED=13;
using esp_event_handler_t=void(*)(void*,esp_event_base_t,int32_t,void*);
struct host_event_handler {esp_event_handler_t callback=nullptr;void* context=nullptr;};
using esp_event_handler_instance_t=host_event_handler*;
namespace network_double {inline host_event_handler wifi_handler,ip_handler;}
inline esp_err_t esp_event_loop_create_default(){return network_double::call("loop_create");}
inline esp_err_t esp_event_loop_delete_default(){return network_double::call("loop_delete");}
inline esp_err_t esp_event_handler_instance_register(esp_event_base_t base,int32_t,esp_event_handler_t cb,void* context,esp_event_handler_instance_t* out){
    auto error=network_double::call(base==WIFI_EVENT?"wifi_register":"ip_register");if(error)return error;
    *out=base==WIFI_EVENT?&network_double::wifi_handler:&network_double::ip_handler;**out={cb,context};return ESP_OK;
}
inline esp_err_t esp_event_handler_instance_unregister(esp_event_base_t base,int32_t,esp_event_handler_instance_t handler){
    auto error=network_double::call(base==WIFI_EVENT?"wifi_unregister":"ip_unregister");if(!error)*handler={};return error;
}
namespace network_double {
inline void event(esp_event_base_t base,int32_t id,void* data=nullptr){auto handler=base==WIFI_EVENT?wifi_handler:ip_handler;if(handler.callback)handler.callback(handler.context,base,id,data);}
}
