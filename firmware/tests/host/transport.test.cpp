// Production transport/executor, with explicit SDK driver and network doubles.
// No socket, serial device, controller or machine protocol is exercised here.
#include "sc_platform/transport.hpp"
#include <cstring>
#include <future>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::_Exit(1);}}while(false)
namespace smoothie_control::platform {Status Board::shutdown(){return {};}}
struct Fixture {
    Board board{[] {BoardProfile p;p.uart_tx=17;p.uart_rx=18;return p;}()};
    Network network;Executor executor;std::vector<MachineEvent> events;std::mutex events_mutex;
    Transport transport{board,network,executor,[this](MachineEvent event){std::lock_guard<std::mutex> lock(events_mutex);events.push_back(std::move(event));return true;},TransportLimits{},true};
    Fixture(){network_double::reset();transport_double::reset_uart();transport_double::reset_http();transport_double::reset_websocket();CHECK(network.start("test-only","").ok());wifi_event_sta_connected_t connected{};connected.ssid_len=9;std::memcpy(connected.ssid,"test-only",9);network_double::event(WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&connected);ip_event_got_ip_t address{};address.ip_info.ip.addr=0x0100a8c0;network_double::event(IP_EVENT,IP_EVENT_STA_GOT_IP,&address);CHECK(network.connected());CHECK(executor.start("transport-test").ok());}
    ~Fixture(){executor.shutdown();CHECK(transport.shutdown().ok());executor_double::join();}
    void flush(){std::promise<void> completed;auto future=completed.get_future();CHECK(executor.submit(std::make_shared<Operation>(OperationId{99,1},now_ms()+10000),[&]{completed.set_value();}));CHECK(future.wait_for(std::chrono::seconds(5))==std::future_status::ready);}
    void open(TransportConfig::Kind kind){TransportConfig config;config.kind=kind;config.port_id="uart1";config.base_url="http://test.invalid";config.url="ws://test.invalid/socket";transport.open({{7,1},config});flush();if(kind==TransportConfig::Kind::websocket)transport_double::websocket_event(WEBSOCKET_EVENT_CONNECTED);CHECK(std::holds_alternative<TransportOpened>(events.back().data));}
    template<class T> const T& last(){CHECK(!events.empty());CHECK(std::holds_alternative<T>(events.back().data));return std::get<T>(events.back().data);}
};
void serial_delivery_and_error_retention(){
    Fixture f;f.open(TransportConfig::Kind::serial);CHECK(transport_double::uart_installs==1);
    f.transport.write({{7,2},{'G','0','\n'}});f.flush();CHECK(f.last<TransportWriteCompleted>().accepted_bytes==3);CHECK(f.last<TransportWriteCompleted>().delivery_state==DeliveryState::sent_unacknowledged);
    f.transport.write({{8,2},{'x'}});f.flush();CHECK(f.last<TransportError>().delivery_state==DeliveryState::not_sent);
    transport_double::uart_received="ok\n";f.transport.poll();CHECK(f.last<TransportData>().bytes==Bytes({'o','k','\n'}));
    transport_double::uart_events.push_back(UART_PARITY_ERR);f.transport.poll();CHECK(f.last<TransportError>().error.code=="serial_stream_error");
    transport_double::uart_delete_error=ESP_FAIL;CHECK(!f.transport.shutdown().ok());CHECK(transport_double::uart_deletes==1);
    transport_double::uart_delete_error=ESP_OK;CHECK(f.transport.shutdown().ok());CHECK(transport_double::uart_deletes==2);CHECK(f.transport.shutdown().ok());CHECK(transport_double::uart_deletes==2);
}
void websocket_fragments_and_terminal_once(){
    Fixture f;f.open(TransportConfig::Kind::websocket);auto count=f.events.size();transport_double::websocket_event(WEBSOCKET_EVENT_CONNECTED);CHECK(f.events.size()==count);
    esp_websocket_event_data_t part{"ab",2,4,0,1,false};transport_double::websocket_event(WEBSOCKET_EVENT_DATA,&part);CHECK(f.events.size()==count);
    part={"cd",2,4,2,1,false};transport_double::websocket_event(WEBSOCKET_EVENT_DATA,&part);CHECK(f.events.size()==count);
    // Neither ping nor pong should enter the partially assembled text.
    constexpr char control[125] = {'!'};
    for (int opcode : {9, 10}) {
        for (int length : {0, 1, 125}) {
            part = {length ? control : nullptr, length, length, 0, opcode, true};
            transport_double::websocket_event(WEBSOCKET_EVENT_DATA, &part);
            CHECK(f.events.size() == count);
        }
    }
    part={"ef",2,2,0,0,true};transport_double::websocket_event(WEBSOCKET_EVENT_DATA,&part);CHECK(f.last<TransportData>().bytes==Bytes({'a','b','c','d','e','f'}));
    part={"x",1,1,0,2,true};transport_double::websocket_event(WEBSOCKET_EVENT_DATA,&part);CHECK(f.last<TransportError>().error.code=="unsupported_transport_frame");
    part={"x",1,1,1,1,true};transport_double::websocket_event(WEBSOCKET_EVENT_DATA,&part);f.transport.poll();CHECK(f.last<TransportError>().error.code=="transport_overflow");
    transport_double::websocket_event(WEBSOCKET_EVENT_DISCONNECTED);CHECK(std::holds_alternative<TransportClosed>(f.events.back().data));count=f.events.size();transport_double::websocket_event(WEBSOCKET_EVENT_ERROR);transport_double::websocket_event(WEBSOCKET_EVENT_CLOSED);CHECK(f.events.size()==count);
    transport_double::websocket_destroy_error=ESP_FAIL;CHECK(!f.transport.shutdown().ok());CHECK(transport_double::websocket.callback!=nullptr);transport_double::websocket_destroy_error=ESP_OK;CHECK(f.transport.shutdown().ok());CHECK(transport_double::websocket.callback==nullptr);
}
void websocket_message_bounds() {
    using Result = WebsocketMessage::Result;
    WebsocketMessage message;
    // At every gap, continue the callback, start another callback in the
    // same frame, or start a continuation frame. Eight bytes give 3^7 cases.
    constexpr char payload[] = "abcdefgh";
    for (int layout = 0; layout < 2187; ++layout) {
        int gaps[8]{};
        int code = layout;
        for (int i = 0; i < 7; ++i, code /= 3) gaps[i] = code % 3;
        gaps[7] = 2;
        for (int opcode : {1, 2}) {
            int frame = 0;
            for (int end = 0; end < 8; ++end) {
                if (gaps[end] != 2) continue;
                int start = frame;
                for (int i = frame; i <= end; ++i) {
                    if (!gaps[i]) continue;
                    const auto result = message.append({payload + start, i + 1 - start, end + 1 - frame,
                                                        start - frame, frame ? 0 : opcode, end == 7}, 8);
                    CHECK(result == (i < 7 ? Result::pending : opcode == 1 ? Result::text : Result::unsupported_binary));
                    start = i + 1;
                }
                frame = end + 1;
            }
            if (opcode == 1) CHECK(message.take_text() == Bytes(payload, payload + 8));
            else CHECK(message.take_text().empty());
        }
    }
    CHECK(message.append({"z", 1, 1, 0, 1, false}, 1) == Result::pending);
    CHECK(message.append({nullptr, 0, 0, 0, 0, true}, 1) == Result::text);
    CHECK(message.take_text() == Bytes({'z'}));
    for (int opcode : {1, 2}) {
        CHECK(message.append({"ab", 2, 2, 0, opcode, false}, 4) == Result::pending);
        CHECK(message.append({"c", 1, 3, 0, 0, true}, 4) == Result::invalid);
        CHECK(message.append({"a", 1, 2, 0, opcode, false}, 4) == Result::pending);
        CHECK(message.append({"b", 1, 2, 1, opcode, false}, 4) == Result::pending);
        const auto result = message.append({"cd", 2, 2, 0, 0, true}, 4);
        CHECK(result == (opcode == 1 ? Result::text : Result::unsupported_binary));
        if (opcode == 1) CHECK(message.take_text() == Bytes({'a','b','c','d'}));
    }
    CHECK(message.append({"x", 1, 1, 0, 1, true}, 4) == Result::text);
    CHECK(message.take_text() == Bytes({'x'}));
    CHECK(message.append({nullptr, 0, 0, 0, 1, true}, 0) == Result::text);
    CHECK(message.take_text().empty());
    CHECK(message.append({nullptr, 1, 1, 0, 1, true}, 4) == Result::invalid);
    CHECK(message.append({"x", 1, 1, 0, 0, true}, 4) == Result::invalid);
    CHECK(message.append({"x", 1, 5, 0, 1, true}, 4) == Result::invalid);
}
void websocket_send_classifies_local_acceptance(){
    Fixture f;f.open(TransportConfig::Kind::websocket);f.transport.websocket_send({{7,2},{'x','y'}});f.flush();CHECK(f.last<TransportWriteCompleted>().delivery_state==DeliveryState::sent_unacknowledged);
    transport_double::websocket_send_count=1;f.transport.websocket_send({{7,3},{'x','y'}});f.flush();CHECK(f.last<TransportWriteCompleted>().delivery_state==DeliveryState::partially_sent);
    transport_double::websocket_send_count=-1;f.transport.websocket_send({{7,4},{'x','y'}});f.flush();CHECK(f.last<TransportError>().delivery_state==DeliveryState::outcome_unknown);
}
void http_response_and_failure_ownership(){
    Fixture f;f.open(TransportConfig::Kind::http);transport_double::http_headers={{"Content-Type","text/plain"},{"X-Test","one"},{"x-test","two"}};
    HttpRequest request{{7,2},"POST","/command",{}, {'G','0','\n'}};f.transport.http(request);f.flush();auto response=f.last<TransportResponseEvent>().response;CHECK(response.status==200);CHECK(response.headers.at("x-test")=="one, two");CHECK(response.body==Bytes({'o','k'}));CHECK(response.delivery_state==DeliveryState::sent_unacknowledged);CHECK(transport_double::http_sent=="G0\n");CHECK(transport_double::http_allocations==transport_double::http_cleanups);
    transport_double::http_complete=false;f.transport.http(request);f.flush();CHECK(f.last<TransportError>().error.code=="http_body_truncated");CHECK(f.last<TransportError>().delivery_state==DeliveryState::outcome_unknown);CHECK(transport_double::http_allocations==transport_double::http_cleanups);
    transport_double::http_complete=true;transport_double::http_headers={{"x-bad","one\r\ntwo"}};f.transport.http(request);f.flush();CHECK(f.last<TransportError>().error.code=="http_header_invalid");CHECK(transport_double::http_allocations==transport_double::http_cleanups);
    request.headers={{"bad\r\nname","value"}};auto opens=transport_double::http_opens;f.transport.http(request);f.flush();CHECK(f.last<TransportError>().delivery_state==DeliveryState::not_sent);CHECK(transport_double::http_opens==opens);CHECK(transport_double::http_allocations==transport_double::http_cleanups);
    request.headers.clear();request.method="PATCH";f.transport.http(request);f.flush();CHECK(f.last<TransportError>().error.code=="http_method_unsupported");CHECK(transport_double::http_opens==opens);CHECK(transport_double::http_allocations==transport_double::http_cleanups);
    request.method="POST";transport_double::http_method_error=ESP_FAIL;f.transport.http(request);f.flush();CHECK(f.last<TransportError>().delivery_state==DeliveryState::not_sent);CHECK(transport_double::http_opens==opens);CHECK(transport_double::http_allocations==transport_double::http_cleanups);
}
int main(){serial_delivery_and_error_retention();websocket_fragments_and_terminal_once();websocket_message_bounds();websocket_send_classifies_local_acceptance();http_response_and_failure_ownership();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_transport\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
