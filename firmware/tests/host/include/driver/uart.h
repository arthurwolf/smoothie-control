#pragma once
// Explicit UART driver double: no device or file descriptor is opened.
#include <esp_err.h>
#include <freertos/FreeRTOS.h>
#include <algorithm>
#include <cstring>
#include <deque>
#include <string>
using uart_port_t=int;
using QueueHandle_t=void*;
inline constexpr int UART_NUM_1=1,UART_DATA_8_BITS=8,UART_PARITY_DISABLE=0,UART_STOP_BITS_1=1,UART_HW_FLOWCTRL_DISABLE=0,UART_SCLK_DEFAULT=0,UART_PIN_NO_CHANGE=-1;
inline constexpr int UART_FIFO_OVF=1,UART_BUFFER_FULL=2,UART_PARITY_ERR=3,UART_FRAME_ERR=4,UART_BREAK=5;
struct uart_config_t{unsigned baud_rate;int data_bits,parity,stop_bits,flow_ctrl,source_clk;};
struct uart_event_t{int type;};
namespace transport_double {
inline unsigned uart_installs=0,uart_deletes=0;
inline esp_err_t uart_install_error=ESP_OK,uart_delete_error=ESP_OK;
inline std::deque<int> uart_events;
inline std::string uart_received,uart_sent;
inline int uart_write_limit=128;
inline void reset_uart(){uart_installs=uart_deletes=0;uart_install_error=uart_delete_error=ESP_OK;uart_events.clear();uart_received.clear();uart_sent.clear();uart_write_limit=128;}
}
inline esp_err_t uart_param_config(uart_port_t,const uart_config_t*){return ESP_OK;}
inline esp_err_t uart_set_pin(uart_port_t,int,int,int,int){return ESP_OK;}
inline esp_err_t uart_driver_install(uart_port_t,int,int,int,QueueHandle_t* queue,int){++transport_double::uart_installs;*queue=reinterpret_cast<void*>(1);return transport_double::uart_install_error;}
inline esp_err_t uart_driver_delete(uart_port_t){++transport_double::uart_deletes;return transport_double::uart_delete_error;}
inline int uart_tx_chars(uart_port_t,const char* bytes,size_t size){if(transport_double::uart_write_limit<0)return -1;auto count=std::min(size,size_t(transport_double::uart_write_limit));transport_double::uart_sent.append(bytes,count);return int(count);}
inline int uart_read_bytes(uart_port_t,void* bytes,size_t size,unsigned){auto count=std::min(size,transport_double::uart_received.size());std::memcpy(bytes,transport_double::uart_received.data(),count);transport_double::uart_received.erase(0,count);return int(count);}
inline BaseType_t xQueueReceive(QueueHandle_t,uart_event_t* event,unsigned){if(transport_double::uart_events.empty())return 0;event->type=transport_double::uart_events.front();transport_double::uart_events.pop_front();return pdTRUE;}
