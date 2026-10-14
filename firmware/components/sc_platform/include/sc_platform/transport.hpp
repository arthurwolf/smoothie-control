#pragma once
#include "executor.hpp"
#include "endpoint.hpp"
#include "board.hpp"
#include <driver/uart.h>
#include <esp_http_client.h>
#include <esp_websocket_client.h>
#include "network.hpp"
namespace smoothie_control::platform {
// IDF 5.5.2 cleanup consumes every non-null client and returns ESP_OK.
// Own it before any allocating response/header/content work can throw.
struct HttpClientOwner {
    esp_http_client_handle_t value=nullptr;
    explicit HttpClientOwner(esp_http_client_handle_t client):value(client){}
    ~HttpClientOwner(){if(value)esp_http_client_cleanup(value);}
    HttpClientOwner(const HttpClientOwner&)=delete;
    operator esp_http_client_handle_t()const{return value;}
    void close(){if(value){esp_http_client_cleanup(value);value=nullptr;}}
};
using MachineSink=std::function<bool(MachineEvent)>;
class Transport {
    Board& board_;Network& network_;Executor& executor_;MachineSink sink_;
    TransportConfig config_;TransportLimits limits_;bool serial_confirmed_=false;
    uart_port_t uart_=UART_NUM_1;bool uart_owned_=false;unsigned uart_pins_owned_=0;QueueHandle_t uart_events_=nullptr;
    esp_websocket_client_handle_t websocket_=nullptr;
    std::mutex mutex_;RequestKey connection_key_{};
    Bytes websocket_message_;size_t websocket_expected_=0,websocket_offset_=0;
    bool websocket_binary_=false,websocket_fragmented_=false,websocket_frame_active_=false;
    std::atomic<bool> connected_{false},overflow_{false},closing_{false},terminal_reported_{false},opened_reported_{false};
    void emit(MachineEvent);
    static void websocket_event(void*,esp_event_base_t,int32_t,void*);
    Status close_now();
    bool schedule(RequestKey,std::function<void(const std::shared_ptr<Operation>&)>);
public:
    Transport(Board& b,Network& n,Executor& e,MachineSink sink,TransportLimits limits,bool serial_confirmed=false)
        :board_(b),network_(n),executor_(e),sink_(std::move(sink)),limits_(limits),serial_confirmed_(serial_confirmed){}
    ~Transport(){retain_until_detached([this]{return close_now();});}
    void open(const OpenTransport&);
    void write(const WriteBytes&);
    void websocket_send(const WebsocketSend&);
    void http(const HttpRequest&);
    void close(const CloseTransport&);
    void cancel(RequestKey);
    void poll();
    Status shutdown();
};
}
