#include "sc_platform/network.hpp"
#include <iostream>
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
void failed_interface_retains_loop_owner(){
    network_double::reset();Network network;network_double::fail_interface=true;
    CHECK(!network.start("test-only","").ok());
    network_double::fail_interface=false;
    CHECK(network.start("test-only","").code=="network_busy");
    CHECK(network.shutdown().ok());CHECK(network_double::count("loop_delete")==1);
}
void restart_resets_bounded_recovery(){
    network_double::reset();Network network;
    CHECK(network.start("test-only","").ok());CHECK(!network.connected());
    for(unsigned i=0;i<6;++i)network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    CHECK(network_double::count("wifi_connect")==4);
    network_double::event(IP_EVENT,IP_EVENT_STA_GOT_IP);CHECK(network.connected());
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);CHECK(!network.connected());CHECK(network_double::count("wifi_connect")==5);
    CHECK(network.shutdown().ok());CHECK(!network_double::wifi_handler.callback);CHECK(!network_double::ip_handler.callback);
    CHECK(network.start("test-only","test-password").ok());
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);CHECK(network_double::count("wifi_connect")==7);
    CHECK(network_double::config.sta.threshold.authmode==WIFI_AUTH_WPA2_PSK);CHECK(network.shutdown().ok());
}
void detach_failures_preserve_callback_owner(){
    network_double::reset();network_double::failures["loop_create"]=ESP_ERR_INVALID_STATE;
    Network network;CHECK(network.start("test-only","").ok());
    network_double::failures["wifi_unregister"]=ESP_FAIL;CHECK(!network.shutdown().ok());
    CHECK(network_double::wifi_handler.callback);CHECK(network_double::count("wifi_stop")==0);
    network_double::failures.erase("wifi_unregister");CHECK(network.shutdown().ok());
    CHECK(network_double::count("loop_delete")==0);CHECK(network.shutdown().ok());
    CHECK(network_double::count("interface_destroy")==1);
}
int main(){failed_interface_retains_loop_owner();restart_resets_bounded_recovery();detach_failures_preserve_callback_owner();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_network\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
