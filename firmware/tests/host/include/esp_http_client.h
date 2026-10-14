#pragma once
// Deterministic HTTP boundary; production request/response logic remains linked.
#include <esp_err.h>
#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <vector>
inline constexpr int HTTP_EVENT_ON_HEADER=1;
enum esp_http_client_method_t{HTTP_METHOD_GET,HTTP_METHOD_POST,HTTP_METHOD_PUT,HTTP_METHOD_DELETE};
struct esp_http_client_event_t{int event_id;void* user_data;const char* header_key;const char* header_value;};
struct esp_http_client_config_t{const char* url=nullptr;esp_err_t(*event_handler)(esp_http_client_event_t*)=nullptr;void* user_data=nullptr;int timeout_ms=0;bool disable_auto_redirect=false;esp_err_t(*crt_bundle_attach)(void*)=nullptr;int buffer_size=0;};
struct host_http{esp_http_client_config_t config;size_t offset=0;};
using esp_http_client_handle_t=host_http*;
namespace transport_double {
inline host_http http;
inline std::string http_url,http_body="ok",http_sent;
inline std::vector<std::pair<std::string,std::string>> http_headers;
inline unsigned http_allocations=0,http_cleanups=0,http_opens=0,http_closes=0;
inline int http_write_limit=4096,http_status=200;
inline bool http_complete=true,http_allocation_failure=false,http_read_failure=false;
inline esp_err_t http_method_error=ESP_OK,http_open_error=ESP_OK;
inline int64_t http_length=-2;
inline void reset_http(){http={};http_url.clear();http_body="ok";http_sent.clear();http_headers.clear();http_allocations=http_cleanups=http_opens=http_closes=0;http_write_limit=4096;http_status=200;http_complete=true;http_allocation_failure=http_read_failure=false;http_method_error=http_open_error=ESP_OK;http_length=-2;}
}
inline esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* config){++transport_double::http_allocations;if(transport_double::http_allocation_failure)return nullptr;transport_double::http={*config,0};transport_double::http_url=config->url;return &transport_double::http;}
inline esp_err_t esp_http_client_cleanup(esp_http_client_handle_t){++transport_double::http_cleanups;return ESP_OK;}
inline esp_err_t esp_http_client_close(esp_http_client_handle_t){++transport_double::http_closes;return ESP_OK;}
inline esp_err_t esp_http_client_set_method(esp_http_client_handle_t,esp_http_client_method_t){return transport_double::http_method_error;}
inline esp_err_t esp_http_client_set_header(esp_http_client_handle_t,const char*,const char*){return ESP_OK;}
inline esp_err_t esp_http_client_open(esp_http_client_handle_t,int){++transport_double::http_opens;return transport_double::http_open_error;}
inline int esp_http_client_write(esp_http_client_handle_t,const char* bytes,size_t size){if(transport_double::http_write_limit<0)return -1;auto count=std::min(size,size_t(transport_double::http_write_limit));transport_double::http_sent.append(bytes,count);return int(count);}
inline int64_t esp_http_client_fetch_headers(esp_http_client_handle_t client){for(const auto& header:transport_double::http_headers){esp_http_client_event_t event{HTTP_EVENT_ON_HEADER,client->config.user_data,header.first.c_str(),header.second.c_str()};if(client->config.event_handler(&event)!=ESP_OK)return -1;}return transport_double::http_length==-2?int64_t(transport_double::http_body.size()):transport_double::http_length;}
inline int esp_http_client_get_status_code(esp_http_client_handle_t){return transport_double::http_status;}
inline int esp_http_client_read(esp_http_client_handle_t client,char* bytes,size_t size){if(transport_double::http_read_failure)return -1;auto count=std::min(size,transport_double::http_body.size()-client->offset);std::memcpy(bytes,transport_double::http_body.data()+client->offset,count);client->offset+=count;return int(count);}
inline bool esp_http_client_is_complete_data_received(esp_http_client_handle_t){return transport_double::http_complete;}
