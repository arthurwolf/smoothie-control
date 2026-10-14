#pragma once
// Callback capture and deterministic send/cleanup outcomes, never a socket.
#include <esp_event.h>
#include <cstddef>
inline constexpr int WEBSOCKET_EVENT_ANY=-1,WEBSOCKET_EVENT_CONNECTED=1,WEBSOCKET_EVENT_DISCONNECTED=2,WEBSOCKET_EVENT_CLOSED=3,WEBSOCKET_EVENT_ERROR=4,WEBSOCKET_EVENT_DATA=5;
struct esp_websocket_event_data_t{const char* data_ptr=nullptr;int data_len=0,payload_len=0,payload_offset=0,op_code=1;bool fin=true;};
struct esp_websocket_client_config_t{const char* uri=nullptr;bool disable_auto_reconnect=false,enable_close_reconnect=false;int network_timeout_ms=0,buffer_size=0,task_stack=0;esp_err_t(*crt_bundle_attach)(void*)=nullptr;};
struct host_websocket{esp_event_handler_t callback=nullptr;void* context=nullptr;};
using esp_websocket_client_handle_t=host_websocket*;
namespace transport_double {
inline host_websocket websocket;
inline unsigned websocket_stops=0,websocket_destroys=0;
inline int websocket_send_count=-2;
inline esp_err_t websocket_stop_error=ESP_OK,websocket_destroy_error=ESP_OK;
inline void websocket_event(int event,esp_websocket_event_data_t* data=nullptr){if(websocket.callback)websocket.callback(websocket.context,"test-websocket",event,data);}
inline void reset_websocket(){websocket={};websocket_stops=websocket_destroys=0;websocket_send_count=-2;websocket_stop_error=websocket_destroy_error=ESP_OK;}
}
inline esp_websocket_client_handle_t esp_websocket_client_init(const esp_websocket_client_config_t*){return &transport_double::websocket;}
inline esp_err_t esp_websocket_register_events(esp_websocket_client_handle_t client,int,esp_event_handler_t callback,void* context){*client={callback,context};return ESP_OK;}
inline esp_err_t esp_websocket_client_start(esp_websocket_client_handle_t){return ESP_OK;}
inline int esp_websocket_client_send_text(esp_websocket_client_handle_t,const char*,size_t size,unsigned){return transport_double::websocket_send_count==-2?int(size):transport_double::websocket_send_count;}
inline esp_err_t esp_websocket_client_stop(esp_websocket_client_handle_t){++transport_double::websocket_stops;return transport_double::websocket_stop_error;}
inline esp_err_t esp_websocket_client_destroy(esp_websocket_client_handle_t client){++transport_double::websocket_destroys;if(!transport_double::websocket_destroy_error)*client={};return transport_double::websocket_destroy_error;}
