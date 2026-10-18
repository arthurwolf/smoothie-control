// Production Network class against the explicit Wi-Fi driver doubles and fake time.
#include "sc_platform/network.hpp"
#include <cstring>
#include <iostream>
using namespace smoothie_control::platform;
using smoothie_control::JsonValue;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
static void at_ms(uint64_t ms){host_time_us=int64_t(ms)*1000;}
static wifi_ap_record_t record(const char* ssid,int rssi,bool secure){
    wifi_ap_record_t r{};std::memcpy(r.ssid,ssid,std::min<size_t>(std::strlen(ssid),32));r.rssi=int8_t(rssi);r.authmode=secure?WIFI_AUTH_WPA2_PSK:WIFI_AUTH_OPEN;return r;
}
static void got_ip(uint32_t a,uint32_t b,uint32_t c,uint32_t d){
    ip_event_got_ip_t data;data.ip_info.ip.addr=a|(b<<8)|(c<<16)|(d<<24);network_double::event(IP_EVENT,IP_EVENT_STA_GOT_IP,&data);
}
static const JsonValue& member(const JsonValue& value,const char* key){
    static const JsonValue missing;const auto& object=std::get<JsonValue::Object>(value.data);auto it=object.find(key);return it==object.end()?missing:it->second;
}
void failed_interface_retains_loop_owner(){
    network_double::reset();Network network;network_double::fail_interface=true;
    CHECK(!network.start("test-only","").ok());
    network_double::fail_interface=false;
    CHECK(network.start("test-only","").code=="network_busy");
    CHECK(network.shutdown().ok());CHECK(network_double::count("loop_delete")==1);
}
void backoff_is_bounded_exponential(){
    CHECK(Network::backoff_ms(0)==1000);CHECK(Network::backoff_ms(1)==2000);CHECK(Network::backoff_ms(2)==4000);
    CHECK(Network::backoff_ms(3)==8000);CHECK(Network::backoff_ms(4)==16000);CHECK(Network::backoff_ms(5)==30000);
    CHECK(Network::backoff_ms(6)==30000);CHECK(Network::backoff_ms(1000000)==30000);
}
void reconnect_follows_backoff_without_a_retry_cliff(){
    network_double::reset();at_ms(10000);Network network;
    CHECK(network.start("home","secret").ok());CHECK(network_double::count("wifi_connect")==1);
    CHECK(network.status().state==NetworkStatus::State::connecting);CHECK(network.status().ssid=="home");
    CHECK(network.take_dirty());CHECK(!network.take_dirty());
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    CHECK(network.status().error=="disconnected");
    network.tick(10000);network.tick(10999);CHECK(network_double::count("wifi_connect")==1);
    network.tick(11000);CHECK(network_double::count("wifi_connect")==2);
    network.tick(11001);CHECK(network_double::count("wifi_connect")==2); // one reconnect per scheduled retry
    at_ms(11000);wifi_event_sta_disconnected_t missing{WIFI_REASON_NO_AP_FOUND};
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&missing);
    CHECK(network.status().error=="network_not_found");CHECK(network.status().state==NetworkStatus::State::connecting);
    network.tick(12999);CHECK(network_double::count("wifi_connect")==2);network.tick(13000);CHECK(network_double::count("wifi_connect")==3);
    at_ms(13000);wifi_event_sta_disconnected_t rejected{WIFI_REASON_AUTH_FAIL};
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&rejected);
    CHECK(network.status().state==NetworkStatus::State::failed);CHECK(network.status().error=="authentication_failed");
    network.tick(16999);CHECK(network_double::count("wifi_connect")==3);network.tick(17000);CHECK(network_double::count("wifi_connect")==4);
    // No cliff: every further failure still schedules another attempt, capped at 30 s.
    uint64_t now=17000;
    for(unsigned i=0;i<12;++i){
        at_ms(now);network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
        now+=30000;network.tick(now);CHECK(network_double::count("wifi_connect")==5+i);
    }
    CHECK(network.status().state==NetworkStatus::State::failed);
    // A successful link clears the failure history, so the next loss waits only the first delay.
    got_ip(192,168,1,20);CHECK(network.connected());CHECK(network.status().state==NetworkStatus::State::connected);
    CHECK(network.status().ip=="192.168.1.20");CHECK(network.status().error.empty());CHECK(network.ip_generation()==1);
    const auto connects=network_double::count("wifi_connect");
    at_ms(now);network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    CHECK(!network.connected());CHECK(network.status().ip.empty());CHECK(network.status().internet==NetworkStatus::Internet::unknown);
    network.tick(now+999);CHECK(network_double::count("wifi_connect")==connects);
    network.tick(now+1000);CHECK(network_double::count("wifi_connect")==connects+1);
    CHECK(network.shutdown().ok());
}
void connect_failure_at_start_is_retried(){
    network_double::reset();at_ms(5000);Network network;network_double::failures["wifi_connect"]=ESP_FAIL;
    CHECK(!network.start("home","").ok());CHECK(network.status().state==NetworkStatus::State::failed);CHECK(network.status().error=="connect_failed");
    network_double::failures.erase("wifi_connect");
    network.tick(5999);CHECK(network_double::count("wifi_connect")==1);
    network.tick(6000);CHECK(network_double::count("wifi_connect")==2);
    CHECK(network_double::config.sta.threshold.authmode==WIFI_AUTH_OPEN);
    CHECK(network.shutdown().ok());
}
void idle_without_credentials_still_scans(){
    network_double::reset();at_ms(2000);Network network;
    CHECK(network.scan().code=="network_off"); // radio never started
    network.tick(100000); // no-op, no crash
    CHECK(network.start("","").ok());CHECK(network.status().state==NetworkStatus::State::no_credentials);
    CHECK(network_double::count("wifi_connect")==0);
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);network.tick(100000);CHECK(network_double::count("wifi_connect")==0);
    CHECK(network.status().state==NetworkStatus::State::no_credentials);
    CHECK(network.scan().ok());CHECK(network_double::count("wifi_scan_start")==1);
    CHECK(network.shutdown().ok());CHECK(network.status().state==NetworkStatus::State::off);
    network.tick(200000);CHECK(network_double::count("wifi_connect")==0);
}
void start_rejects_oversize_credentials(){
    network_double::reset();Network network;
    CHECK(network.start(std::string(33,'a'),"").code=="network_config_invalid");
    CHECK(network.start("ok",std::string(65,'a')).code=="network_config_invalid");
    CHECK(network_double::count("wifi_init")==0);
}
void reconfigure_switches_credentials_on_a_running_radio(){
    network_double::reset();at_ms(20000);Network network;
    CHECK(network.reconfigure("first","pw1").ok()); // not started: starts
    CHECK(network_double::count("wifi_start")==1);CHECK(network.status().ssid=="first");
    got_ip(10,0,0,7);CHECK(network.connected());
    network.set_internet(NetworkStatus::Internet::online);
    CHECK(network.reconfigure("second","pw2").ok());
    CHECK(network_double::count("wifi_start")==1);CHECK(network_double::count("wifi_disconnect")==1);
    CHECK(!network.connected());CHECK(network.status().ssid=="second");CHECK(network.status().ip.empty());
    CHECK(network.status().state==NetworkStatus::State::connecting);CHECK(network.status().internet==NetworkStatus::Internet::unknown);
    CHECK(std::string(reinterpret_cast<const char*>(network_double::config.sta.ssid))=="second");
    CHECK(std::string(reinterpret_cast<const char*>(network_double::config.sta.password))=="pw2");
    const auto before=network_double::count("wifi_connect");
    network.tick(20000);CHECK(network_double::count("wifi_connect")==before+1); // reconnects at once
    CHECK(network.reconfigure(std::string(40,'x'),"").code=="network_config_invalid");CHECK(network.status().ssid=="second");
    // Clearing the SSID idles the radio without tearing it down.
    CHECK(network.reconfigure("","").ok());CHECK(network.status().state==NetworkStatus::State::no_credentials);
    network.tick(30000);CHECK(network_double::count("wifi_connect")==before+1);
    CHECK(network.shutdown().ok());
}
void scan_collects_sorted_unique_printable_results(){
    network_double::reset();network_double::scan_results.clear();at_ms(1000);Network network;
    CHECK(network.start("","").ok());
    network_double::scan_results={record("Alpha",-40,true),record("Beta",-70,false),record("Alpha",-80,true),record("",-30,true),
                                  record("\xff\xfe",-20,true),record("Gamma",-55,true),record("Tab\tName",-10,true)};
    CHECK(network.scan().ok());CHECK(network.status().scanning);CHECK(network_double::count("wifi_scan_start")==1);
    CHECK(network.scan().ok());CHECK(network_double::count("wifi_scan_start")==1); // already scanning
    network.tick(1100);CHECK(network.status().networks.empty());CHECK(network.status().scanning); // not finished yet
    network_double::event(WIFI_EVENT,WIFI_EVENT_SCAN_DONE);network.tick(1200);
    const auto status=network.status();
    CHECK(!status.scanning);CHECK(status.networks.size()==3);
    CHECK(status.networks[0].ssid=="Alpha");CHECK(status.networks[0].rssi==-40);CHECK(status.networks[0].secure);
    CHECK(status.networks[1].ssid=="Gamma");CHECK(status.networks[1].rssi==-55);
    CHECK(status.networks[2].ssid=="Beta");CHECK(!status.networks[2].secure);
    CHECK(network.take_dirty());
    // A later scan replaces the list; more than 16 distinct networks are cut to the strongest 16.
    network_double::scan_results.clear();
    for(int i=0;i<20;++i)network_double::scan_results.push_back(record(("net"+std::to_string(i)).c_str(),-90+i,i%2==0));
    CHECK(network.scan().ok());network_double::event(WIFI_EVENT,WIFI_EVENT_SCAN_DONE);network.tick(1300);
    CHECK(network.status().networks.size()==Network::max_scan_results);CHECK(network.status().networks.front().ssid=="net19");
    CHECK(network.status().networks.back().ssid=="net4");
    // A failing driver leaves scanning false.
    network_double::failures["wifi_scan_start"]=ESP_FAIL;CHECK(!network.scan().ok());CHECK(!network.status().scanning);
    network_double::failures.clear();
    CHECK(network.shutdown().ok());CHECK(network.status().networks.empty());
    network_double::scan_results.clear();
}
void signal_strength_refreshes_in_steps(){
    network_double::reset();at_ms(10000);Network network;
    CHECK(network.start("home","").ok());got_ip(10,0,0,2);
    network_double::station_record.rssi=-60;network.tick(10000);
    CHECK(network.status().has_rssi);CHECK(network.status().rssi==-60);
    network_double::station_record.rssi=-62;network.tick(15000);CHECK(network.status().rssi==-60); // below the 4 dB step
    network_double::station_record.rssi=-70;network.tick(20000);CHECK(network.status().rssi==-70);
    CHECK(network.shutdown().ok());CHECK(!network.status().has_rssi);
}
void hostname_reaches_the_interface(){
    network_double::reset();Network network;
    network.set_hostname("panel-one");CHECK(network_double::hostname.empty()); // no interface yet
    CHECK(network.start("home","").ok());CHECK(network_double::hostname=="panel-one");
    network.set_hostname("panel-two");CHECK(network_double::hostname=="panel-two");
    CHECK(network.shutdown().ok());
}
void state_root_shape(){
    NetworkStatus idle;
    auto root=network_root(idle);
    CHECK(std::get<std::string>(member(root,"state").data)=="off");CHECK(std::get<std::string>(member(root,"internet").data)=="unknown");
    CHECK(std::get<bool>(member(root,"scanning").data)==false);CHECK(std::get<JsonValue::Array>(member(root,"networks").data).empty());
    CHECK(std::holds_alternative<std::nullptr_t>(member(root,"rssi").data));CHECK(std::holds_alternative<std::nullptr_t>(member(root,"error").data));
    NetworkStatus full;full.state=NetworkStatus::State::connected;full.internet=NetworkStatus::Internet::online;full.ssid="home \"lab\"";full.ip="10.0.0.9";
    full.has_rssi=true;full.rssi=-48;full.scanning=true;full.error="x";full.networks={{"Alpha",-40,true},{"Beta",-70,false}};
    root=network_root(full);
    CHECK(std::get<std::string>(member(root,"state").data)=="connected");CHECK(std::get<std::string>(member(root,"ip").data)=="10.0.0.9");
    CHECK(std::get<double>(member(root,"rssi").data)==-48);CHECK(std::get<std::string>(member(root,"error").data)=="x");
    const auto& list=std::get<JsonValue::Array>(member(root,"networks").data);
    CHECK(list.size()==2);CHECK(std::get<std::string>(member(list[0],"ssid").data)=="Alpha");CHECK(std::get<bool>(member(list[0],"secure").data));
    CHECK(std::get<double>(member(list[1],"rssi").data)==-70);
    CHECK(network_debug_json(idle)=="{\"state\":\"off\",\"ssid\":\"\",\"ip\":\"\",\"internet\":\"unknown\",\"scanning\":false,\"networks\":0}");
    const auto debug=network_debug_json(full);
    CHECK(debug=="{\"state\":\"connected\",\"ssid\":\"home \\\"lab\\\"\",\"ip\":\"10.0.0.9\",\"internet\":\"online\",\"rssi\":-48,\"error\":\"x\",\"scanning\":true,\"networks\":2}");
    CHECK(debug.find('\n')==std::string::npos);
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
void restart_after_shutdown_resets_state(){
    network_double::reset();at_ms(3000);Network network;
    CHECK(network.start("one","").ok());got_ip(10,0,0,3);CHECK(network.connected());
    CHECK(network.shutdown().ok());CHECK(!network.connected());CHECK(!network_double::wifi_handler.callback);CHECK(!network_double::ip_handler.callback);
    CHECK(network.status().state==NetworkStatus::State::off);CHECK(network.status().ip.empty());
    CHECK(network.start("two","test-password").ok());CHECK(network.status().state==NetworkStatus::State::connecting);
    CHECK(network_double::config.sta.threshold.authmode==WIFI_AUTH_WPA2_PSK);
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);network.tick(3999);CHECK(network_double::count("wifi_connect")==2);
    network.tick(4000);CHECK(network_double::count("wifi_connect")==3);
    CHECK(network.shutdown().ok());
}
int main(){
    failed_interface_retains_loop_owner();backoff_is_bounded_exponential();reconnect_follows_backoff_without_a_retry_cliff();
    connect_failure_at_start_is_retried();idle_without_credentials_still_scans();start_rejects_oversize_credentials();
    reconfigure_switches_credentials_on_a_running_radio();scan_collects_sorted_unique_printable_results();signal_strength_refreshes_in_steps();
    hostname_reaches_the_interface();state_root_shape();detach_failures_preserve_callback_owner();restart_after_shutdown_resets_state();
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_network\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
