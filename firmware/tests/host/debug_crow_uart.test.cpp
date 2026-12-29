#include "sc_platform/debug.hpp"
#include "sc_platform/base.hpp"
#include <driver/uart.h>
#include <esp_heap_caps.h>
#include <algorithm>
#include <cassert>
#include <chrono>
#include <thread>
#if CONFIG_SC_WEB_CONSOLE
#include "sc_platform/http_file.hpp"
#include <future>
#endif
#include <deque>
#include <string>
#ifndef EXPECTED_DEBUG_UART_BAUD
#define EXPECTED_DEBUG_UART_BAUD 115200
#endif
namespace { int tx_pin=-1,rx_pin=-1; bool installed=false,tx_full=false,tx_partial=false; int fail_stage=0; std::deque<uint8_t> rx; std::string tx; }
esp_err_t uart_driver_install(uart_port_t port,int,int tx_buffer_size,int,void*,int){assert(port==UART_NUM_1);assert(tx_buffer_size==0);if(fail_stage==1 || installed)return ESP_FAIL;installed=true;return ESP_OK;}
esp_err_t uart_driver_delete(uart_port_t){installed=false;return ESP_OK;}
esp_err_t uart_param_config(uart_port_t,const uart_config_t* config){assert(config->baud_rate==EXPECTED_DEBUG_UART_BAUD);return fail_stage==2?ESP_FAIL:ESP_OK;}
esp_err_t uart_set_pin(uart_port_t,int out,int in,int,int){tx_pin=out;rx_pin=in;return fail_stage==3?ESP_FAIL:ESP_OK;}
esp_err_t uart_get_buffered_data_len(uart_port_t,size_t* n){*n=rx.size();return ESP_OK;}
int uart_read_bytes(uart_port_t,void* out,size_t n,unsigned){if(!n||rx.empty())return 0;*static_cast<uint8_t*>(out)=rx.front();rx.pop_front();return 1;}
int uart_write_bytes(uart_port_t,const void* in,size_t n){if(tx_full){std::this_thread::sleep_for(std::chrono::milliseconds(1000));return 0;}tx.append(static_cast<const char*>(in),n);return static_cast<int>(n);}
int uart_tx_chars(uart_port_t,const char* in,unsigned n){if(tx_full)return 0;if(tx_partial)n=std::min(n,7u);tx.append(in,n);return static_cast<int>(n);}
using namespace smoothie_control::platform;
int main(){
 unsigned repaints=0;
 debug_start(2,2,[](smoothie_control::InputEvent){return true;},{},[&]{++repaints;});
 assert(installed && tx_pin==43 && rx_pin==44);
#if CONFIG_SC_WEB_CONSOLE
 // A queued request may be withdrawn, but must never run after its owner returns.
 http_file::Download file("/sample");
 unsigned deliveries=0;
 debug_download_provider([&](http_file::Download& current){
  assert(&current==&file && debug_command_from_web());
  ++deliveries;
  return true;
 });
 assert(!debug_remote_download(file,0));
 debug_poll();
 assert(!deliveries);
 auto response=std::async(std::launch::async,[&]{
  std::string reply;
  return debug_remote_download(file,2000) && debug_remote_command("hello",reply,2000)
         && reply.find("OK 1 input=0")==0;
 });
 while(response.wait_for(std::chrono::milliseconds(1))!=std::future_status::ready)debug_poll();
 assert(response.get() && deliveries==1 && !debug_command_from_web());
 // Once admitted, the HTTP task lends the scheduler its stack. Even a
 // failing provider must release it and leave the next command usable.
 debug_download_provider([](http_file::Download&) -> bool {throw std::bad_alloc();});
 auto rejected=std::async(std::launch::async,[&]{
  std::string reply;
  return !debug_remote_download(file,2000) && debug_remote_command("hello",reply,2000)
         && reply.find("OK 1 input=0")==0;
 });
 while(rejected.wait_for(std::chrono::milliseconds(1))!=std::future_status::ready)debug_poll();
 assert(rejected.get() && !debug_command_from_web());
 debug_download_provider({});
#endif
 // Screenshots must not consume five-inch navigation memory outside a lease.
 assert(host_live_allocations==0);
 auto command=[&](const std::string& line){tx.clear();for(char c:line+"\n")rx.push_back(c);for(int i=0;i<100;++i)debug_poll();return tx;};
 host_task task;executor_double::current=&task;
 assert(AllocationBoundary::initialize());
 assert(command("90 capture 1").find("SCDBG1 90 OK")!=std::string::npos);
 assert(host_live_allocations==5);
 assert(command("91 capture 1").find("SCDBG1 91 OK")!=std::string::npos && host_live_allocations==5);
 uint16_t raster[]={0xf800,0x07e0,0x001f,0xffff};
 debug_flush(0,0,1,1,reinterpret_cast<uint8_t*>(raster),true,1);debug_complete();
 assert(command("92 snapshot").find("OK 1 2 2")!=std::string::npos);
 assert(command("93 bmp 1 0 2").find("OK Qk0=")!=std::string::npos);
 assert(command("94 capture 0").find("OK")!=std::string::npos && host_live_allocations==2);
 assert(command("95 bmp 1 0 2").find("ERR stale")!=std::string::npos);
 assert(command("96 capture 0").find("OK")!=std::string::npos && host_live_allocations==2);
 assert(command("97 capture 1").find("OK")!=std::string::npos);
 assert(command("98 snapshot").find("ERR not_ready")!=std::string::npos);
 assert(command("99 pixels 1 0 1").find("ERR stale")!=std::string::npos);
 command("100 capture 0");
 host_largest_free_block=1;
 assert(command("101 capture 1").find("ERR unavailable")!=std::string::npos && host_live_allocations==2);
 host_largest_free_block=8*1024*1024;
 assert(repaints==2);
 assert(command("102 capture 1").find("OK")!=std::string::npos);
 host_time_us+=30000001;debug_poll();assert(host_live_allocations==2);
 assert(command("103 bmp 1 0 2").find("ERR stale")!=std::string::npos);
 assert(command("104 capture 1").find("OK")!=std::string::npos);
 tx_full=true;for(char c:std::string("105 hello\n"))rx.push_back(c);debug_poll();
 host_time_us+=30000001;debug_poll();assert(host_live_allocations==2);
 tx_full=false;for(int i=0;i<100;++i)debug_poll();
 assert(command("106 capture 1").find("OK")!=std::string::npos);
 for(int i=0;i<3;++i){host_time_us+=10000000;command("107 hello");command("108 bmp 999 0 2");}
 host_time_us+=1;debug_poll();assert(host_live_allocations==2);



 for(char c:std::string("1 hello\n"))rx.push_back(c);
 for(int i=0;i<30;++i)debug_poll();
 assert(tx.find("SCDBG1 1 OK")!=std::string::npos);
 debug_console_extension([](const std::vector<std::string>& args){return args.size()==2&&args[1]=="read-probe"?std::string("OK pending"):std::string();});
 tx.clear();for(char c:std::string("80 read-probe\n"))rx.push_back(c);
 for(int i=0;i<50;++i)debug_poll();
 assert(tx.find("SCDBG1 80 OK pending")!=std::string::npos);
 tx.clear();
 for(char c:std::string("2 hello\n"))rx.push_back(c);
 tx_full=true;
 debug_poll();
 assert(tx.empty());
 const auto start=std::chrono::steady_clock::now();
 debug_poll();
 assert(std::chrono::steady_clock::now()-start<std::chrono::milliseconds(500));
 tx_full=false;tx_partial=true;
 for(int i=0;i<100;++i)debug_poll();
 assert(tx.find("SCDBG1 2 OK")!=std::string::npos && !tx.empty() && tx.back()=='\n');
 debug_stop();assert(!installed && host_live_allocations==2);
#if CONFIG_SC_WEB_CONSOLE
 std::string inactive_reply;
 assert(!debug_remote_command("hello",inactive_reply,0));
#endif
 for(int stage: {2,3}){
  fail_stage=stage;debug_start(2,2,[](smoothie_control::InputEvent){return true;});
  assert(!installed && host_live_allocations==2);
 }
 fail_stage=0;installed=true;
 debug_start(2,2,[](smoothie_control::InputEvent){return true;});debug_stop();
 assert(installed && host_live_allocations==2);installed=false;
 // Physical Crow Wi-Fi heap: enough aggregate PSRAM, but no 1.92 MB block.
 // Capture must retain independent live/snapshot/coverage storage in smaller blocks.
 host_largest_free_block=1024*1024;host_enforce_largest_block=true;
 debug_start(800,480,[](smoothie_control::InputEvent){return true;},{},[]{});
 for(int failure=0;failure<3;++failure){
  host_allocations_before_failure=failure;
  assert(command("109 capture 1").find("ERR unavailable")!=std::string::npos);
  assert(host_live_allocations==2&&!AllocationBoundary::is_failed());
  command("109 capture 0");
  const char* stages[]={"live","snapshot","coverage"};
  assert(command("109 info").find(std::string("capture_stage=")+stages[failure])!=std::string::npos);
  host_allocations_before_failure=-1;
  assert(command("109 capture 1").find("OK")!=std::string::npos);
  command("109 capture 0");assert(host_live_allocations==2);
 }
 // Physical measurement: after both 768000-byte images, the largest block is
 // only 311296 bytes. Packed coverage must still acquire and cleanly release.
 host_allocations_before_fragmentation=2;host_fragmented_largest_block=311296;
 assert(command("109 capture 1").find("OK")!=std::string::npos);
 assert(host_largest_free_block==311296&&host_live_allocations==5);
 command("109 capture 0");assert(host_live_allocations==2);
 host_allocations_before_fragmentation=-1;host_largest_free_block=1024*1024;
 host_free_bytes=1000000;
 assert(command("109 capture 1").find("ERR unavailable")!=std::string::npos);
 host_free_bytes=8*1024*1024;
 assert(command("109 capture 1").find("OK")!=std::string::npos);
 assert(command("110 snapshot").find("ERR not_ready")!=std::string::npos);
 command("111 capture 0");assert(host_live_allocations==2);
 debug_stop();assert(host_live_allocations==2);
 host_largest_free_block=8*1024*1024;host_enforce_largest_block=false;
 AllocationBoundary::release();assert(host_live_allocations==0);executor_double::current=nullptr;
}
