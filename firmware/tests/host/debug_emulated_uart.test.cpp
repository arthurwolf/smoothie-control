#include "sc_platform/debug.hpp"
#include <driver/uart.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <cassert>
#include <deque>
#include <string>

namespace {
std::deque<uint8_t> debug_bytes;
std::string response;
size_t raw_uart_bytes = 500; // An SD reply, not debug input.
}

esp_err_t uart_get_buffered_data_len(uart_port_t, size_t* size) { *size = raw_uart_bytes; return ESP_OK; }
esp_err_t uart_driver_delete(uart_port_t) { return ESP_OK; }
namespace smoothie_control::platform {
bool emulated_link_open() { return true; }
size_t emulated_link_debug_pending() { return debug_bytes.size(); }
int emulated_link_read(uint8_t* out, size_t count) {
    if (!count || debug_bytes.empty()) return 0;
    *out = debug_bytes.front(); debug_bytes.pop_front(); return 1;
}
int emulated_link_write(const void* data, size_t count) {
    response.append(static_cast<const char*>(data), count); return int(count);
}
}

int main() {
    using namespace smoothie_control::platform;
    debug_start(2, 2, [](smoothie_control::InputEvent) { return true; });
    for (char byte : std::string("1 hello\n")) debug_bytes.push_back(byte);
    for (int i = 0; i < 30; ++i) debug_poll();
    assert(response.find("SCDBG1 1 OK") != std::string::npos);
    response.clear();
    for (char byte : std::string(400, 'x') + "\n2 hello\n") debug_bytes.push_back(byte);
    for (int i = 0; i < 30; ++i) debug_poll();
    assert(response.find("SCDBG1 2 OK") != std::string::npos);
    response.clear();
    for (char byte : std::string("\x02" "3 hello") + std::string(60, ' ') + "\n") debug_bytes.push_back(byte);
    debug_poll();
    host_time_us += 3000000;
    for (int i = 0; i < 30; ++i) debug_poll();
    assert(response.find("SCDBG1 3 OK") != std::string::npos);
    debug_stop();
    assert(host_live_allocations == 0);
}
