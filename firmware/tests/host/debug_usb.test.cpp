#include "sc_platform/debug.hpp"
#include <driver/usb_serial_jtag.h>
#include <esp_heap_caps.h>
#include <cassert>
#include <deque>
#include <iostream>
#include <string>
#include <vector>
namespace {bool installed=false,fail_install=false;std::deque<uint8_t> rx;std::string tx;size_t write_limit=4096;unsigned input_count=0,cancel_attempts=0;bool allow_cancel=false;std::vector<smoothie_control::InputEvent> events;}
esp_err_t usb_serial_jtag_driver_install(usb_serial_jtag_driver_config_t*){if(installed||fail_install)return ESP_FAIL;installed=true;return ESP_OK;}
esp_err_t usb_serial_jtag_driver_uninstall(){installed=false;return ESP_OK;}
static unsigned reads=0;
int usb_serial_jtag_read_bytes(void* buffer,uint32_t n,uint32_t wait){
 assert(wait==0);
 ++reads;
 const size_t count=std::min<size_t>(n,rx.size());
 for(size_t i=0;i<count;++i){static_cast<uint8_t*>(buffer)[i]=rx.front();rx.pop_front();}
 return int(count);
}
int usb_serial_jtag_write_bytes(const void* buffer,size_t n,uint32_t wait){assert(wait==0);n=std::min(n,write_limit);tx.append(static_cast<const char*>(buffer),n);return int(n);}
size_t usb_serial_jtag_get_read_bytes_available(){return rx.size();}
namespace smoothie_control::platform { std::string host_boot_trace_error; }
using namespace smoothie_control::platform;
using smoothie_control::InputEvent;
void feed(const std::string& s){for(uint8_t c:s)rx.push_back(c);for(size_t i=0;i<s.size()+8;++i)debug_poll();}
int main(){
 debug_start(2,2,[](InputEvent e){++input_count;return e.kind==InputEvent::Kind::activate;});assert(installed);
 debug_poll();assert(host_boot_trace_error=="usb_debug_polled");
 rx.push_back(2);debug_poll();assert(host_boot_trace_error=="usb_debug_received");
 // One maximum request with STX and newline fits one turn and five reads.
 const std::string framed=std::string(1,char(2))+"82 hello"+std::string(248,' ')+"\n";
 for(uint8_t byte:framed)rx.push_back(byte);
 reads=0;debug_poll();
 assert(reads==5 && rx.empty() && tx.find("SCDBG1 82 OK")!=std::string::npos);
 tx.clear();
 for(uint8_t byte:std::string("88 hello\n89 hello\n"))rx.push_back(byte);
 reads=0;debug_poll();
 assert(reads==1 && tx.find("SCDBG1 88 OK")!=std::string::npos && tx.find("SCDBG1 89")==std::string::npos);
 debug_poll();
 assert(reads==1 && tx.find("SCDBG1 89 OK")!=std::string::npos);
 tx.clear();
 feed("83 network\n84 health\n90 settings\n");assert(tx.find("SCDBG1 83 ERR unsupported")!=std::string::npos&&tx.find("SCDBG1 84 ERR unsupported")!=std::string::npos&&tx.find("SCDBG1 90 ERR unsupported")!=std::string::npos);
 debug_status_providers([]{return std::string("{\"scanning\":true}");},[]{return std::string("masked");},[]{return std::string("trial_health=0 boot_health_configuration=0");});
 tx.clear();feed("81 network\n82 health\n85 network extra\n86 settings\n87 maintenance 1\n88 input activate\n");
 assert(tx.find("SCDBG1 81 OK {\"scanning\":true}")!=std::string::npos);
 assert(tx.find("SCDBG1 82 OK trial_health=0 boot_health_configuration=0")!=std::string::npos);
 assert(tx.find("SCDBG1 86 OK masked")!=std::string::npos);
 assert(tx.find("SCDBG1 85 ERR unsupported")!=std::string::npos&&tx.find("SCDBG1 87 ERR unsupported")!=std::string::npos&&tx.find("SCDBG1 88 ERR disabled")!=std::string::npos);
 tx.clear();feed("89 info\n");assert(tx.find("SCDBG1 89 OK uptime_us=")!=std::string::npos&&tx.find(" int8_free=")!=std::string::npos&&tx.find(" int8_min=")!=std::string::npos);
 feed("1 hello\n2 enable 1\n3 input activate\n");assert(input_count==1);assert(tx.find("SCDBG1 3 OK")!=std::string::npos);assert(host_boot_trace_error=="usb_debug_transmitted");
 debug_console_extension([](const std::vector<std::string>& args){return args.size()==2&&args[1]=="read-probe"?std::string("OK pending"):std::string();});
 tx.clear();feed("80 read-probe\n");assert(tx.find("SCDBG1 80 OK pending")!=std::string::npos);
 tx.clear();write_limit=2;feed("4 hello\n");for(unsigned i=0;i<100;++i)debug_poll();assert(tx.find("SCDBG1 4 OK")!=std::string::npos);
 tx.clear();write_limit=0;feed("5 hello\n6 input activate\n");assert(input_count==1);write_limit=4096;for(unsigned i=0;i<100;++i)debug_poll();assert(input_count==2);
 tx.clear();feed(std::string(300,'x')+"\n7 hello\n");assert(tx.find("line_too_long")!=std::string::npos&&tx.find("SCDBG1 7 OK")!=std::string::npos);
 tx.clear();feed("8 input ");host_time_us+=3000000;debug_poll();feed("activate\n9 hello\n");assert(input_count==2);assert(tx.find("SCDBG1 9 OK")!=std::string::npos);
 tx.clear();feed("10 input ");feed(std::string(1,char(2))+"11 hello\n");assert(input_count==2);assert(tx.find("SCDBG1 11 OK")!=std::string::npos);
 tx.clear();feed("12 input act\rivate\n13 hello\r\n");
 assert(input_count==2&&tx.find("SCDBG1 13 OK")!=std::string::npos);
 // Crossing the native driver's high watermark quarantines the line even
 // while output is blocked, and disables subsequent injected actions.
 tx.clear();write_limit=0;feed("14 hello\n");
 for(uint8_t c:std::string(390,'x')+"\n15 input activate\n")rx.push_back(c);
 for(unsigned i=0;i<12;++i)debug_poll();
 write_limit=4096;for(unsigned i=0;i<100;++i)debug_poll();
 assert(input_count==2&&tx.find("disabled")!=std::string::npos);
 debug_stop();assert(!installed&&host_live_allocations==0);
 debug_start(2,2,[](InputEvent e){events.push_back(e);if(e.kind==InputEvent::Kind::pointer_cancel){++cancel_attempts;return allow_cancel;}return true;});
 feed("20 enable 1\n21 input down 0 0\n");
 write_limit=0;feed("22 enable 0\n");assert(cancel_attempts>0);
 const auto attempts=cancel_attempts;debug_poll();assert(cancel_attempts>attempts);
 allow_cancel=true;debug_poll();write_limit=4096;
 feed("23 enable 1\n24 input key Enter   \n");
 assert(events.back().kind==InputEvent::Kind::key&&events.back().pressed&&events.back().key=="Enter");
 debug_stop();assert(!installed&&host_live_allocations==0);

 installed=true;host_boot_trace_error.clear();debug_start(2,2,[](InputEvent){return true;});debug_stop();assert(installed&&host_live_allocations==0);assert(host_boot_trace_error=="usb_serial_jtag_install_failed");installed=false;
 std::cout<<"debug USB adapter regression cases passed\n";
}
