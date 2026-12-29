// Production Network class against the explicit Wi-Fi driver doubles and fake time.
#include "sc_platform/network.hpp"
#include <cstring>
#include <chrono>
#include <condition_variable>
#include <future>
#include <iostream>
#include <mutex>
#include <thread>
using namespace smoothie_control::platform;
using smoothie_control::JsonValue;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
static void at_ms(uint64_t ms){host_time_us=int64_t(ms)*1000;}
struct ScanQueue {
    std::vector<std::function<void()>> jobs;
    void attach(Network& network){network.set_scan_submit([this](auto work,auto){jobs.push_back(std::move(work));return true;});}
    void run(){CHECK(!jobs.empty());auto job=std::move(jobs.front());jobs.erase(jobs.begin());job();}
};
void scan_request_returns_when_driver_stalls(){
    network_double::reset();Network network;CHECK(network.start("","").ok());
    wifi_ap_record_t stale{};std::memcpy(stale.ssid,"stale",5);network_double::scan_results={stale};
    std::thread worker;
    network.set_scan_submit([&](auto work,auto){worker=std::thread(std::move(work));return true;});
    std::mutex mutex;std::condition_variable changed;bool entered=false,release=false;
    network_double::during_scan=[&]{
        std::unique_lock<std::mutex> lock(mutex);entered=true;changed.notify_one();
        changed.wait(lock,[&]{return release;});
    };
    auto request=std::async(std::launch::async,[&]{return network.scan();});
    bool driver_entered=false;
    {std::unique_lock<std::mutex> lock(mutex);driver_entered=changed.wait_for(lock,std::chrono::seconds(3),[&]{return entered;});}
    const bool returned=request.wait_for(std::chrono::milliseconds(500))==std::future_status::ready;
    network.tick(61000);
    const auto status=network.status();
    const auto overlap=network.scan();
    {std::lock_guard<std::mutex> lock(mutex);release=true;}changed.notify_one();
    const auto result=request.get();
    if(worker.joinable())worker.join();
    network_double::during_scan={};
    CHECK(driver_entered);CHECK(returned);CHECK(result.ok());CHECK(!status.scanning);CHECK(!status.scan_error.empty());
    CHECK(overlap.code=="network_busy");CHECK(network.status().networks.empty());CHECK(!network.status().scan_error.empty());
    CHECK(network.scan().ok());if(worker.joinable())worker.join();CHECK(network.status().networks.size()==1);
    CHECK(network.shutdown().ok());network_double::scan_results.clear();
}
static wifi_ap_record_t record(const char* ssid,int rssi,bool secure){
    wifi_ap_record_t r{};std::memcpy(r.ssid,ssid,std::min<size_t>(std::strlen(ssid),32));r.rssi=int8_t(rssi);r.authmode=secure?WIFI_AUTH_WPA2_PSK:WIFI_AUTH_OPEN;return r;
}
static void associate(const char* ssid){
    wifi_event_sta_connected_t data{};data.ssid_len=std::min<size_t>(std::strlen(ssid),sizeof(data.ssid));
    std::memcpy(data.ssid,ssid,data.ssid_len);network_double::event(WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&data);
}
static void address_event(uint32_t a,uint32_t b,uint32_t c,uint32_t d){
    ip_event_got_ip_t data;data.ip_info.ip.addr=a|(b<<8)|(c<<16)|(d<<24);network_double::event(IP_EVENT,IP_EVENT_STA_GOT_IP,&data);
}
static void got_ip(uint32_t a,uint32_t b,uint32_t c,uint32_t d){
    const auto* ssid=reinterpret_cast<const char*>(network_double::config.sta.ssid);
    const std::string name(ssid,strnlen(ssid,sizeof(network_double::config.sta.ssid)));
    associate(name.c_str());address_event(a,b,c,d);
}
static const JsonValue& member(const JsonValue& value,const char* key){
    static const JsonValue missing;const auto& object=std::get<JsonValue::Object>(value.data);auto it=object.find(key);return it==object.end()?missing:it->second;
}
void failed_shutdown_does_not_report_an_active_connection(){
    network_double::reset();Network network;CHECK(network.start("home","secret").ok());
    got_ip(192,168,1,20);CHECK(network.connected());
    network_double::failures["wifi_unregister"]=ESP_FAIL;
    CHECK(!network.shutdown().ok());CHECK(!network.connected());
    CHECK(network.status().state!=NetworkStatus::State::connected);CHECK(network.status().ip.empty());
    network_double::failures.erase("wifi_unregister");CHECK(network.shutdown().ok());
}
void failed_interface_retains_loop_owner(){
    network_double::reset();Network network;network_double::fail_interface=true;
    CHECK(!network.start("test-only","").ok());
    CHECK(network.status().state==NetworkStatus::State::failed);
    CHECK(!network.status().error.empty());
    network_double::fail_interface=false;
    CHECK(network.start("test-only","").code=="network_busy");
    CHECK(network.shutdown().ok());CHECK(network_double::count("loop_delete")==1);
}
void failed_start_can_be_stopped_after_partial_initialization(){
    network_double::reset(); Network network;
    network_double::failures["wifi_start"]=ESP_FAIL;
    CHECK(!network.start("test-only", "").ok());
    CHECK(!network.radio_started());
    CHECK(network_double::wifi_handler.callback); CHECK(network_double::ip_handler.callback);
    network_double::failures["wifi_unregister"]=ESP_FAIL;
    CHECK(!network.shutdown().ok());
    network_double::failures.erase("wifi_unregister");
    CHECK(network.shutdown().ok());
    CHECK(!network_double::wifi_handler.callback); CHECK(!network_double::ip_handler.callback);
    CHECK(network_double::count("wifi_deinit")==1); CHECK(network_double::count("loop_delete")==1);
    const auto connects=network_double::count("wifi_connect"); network.tick(100000);
    CHECK(network_double::count("wifi_connect")==connects);
}
void reconfigure_recovers_partial_start_and_reports_configuration_failure(){
    network_double::reset(); Network network; network_double::fail_interface=true;
    CHECK(!network.start("first", "pw").ok());
    network_double::fail_interface=false;
    CHECK(network.reconfigure("first", "pw").ok());
    CHECK(network_double::count("loop_delete")==1);
    got_ip(10,0,0,1);
    network_double::failures["wifi_config"]=ESP_FAIL;
    CHECK(!network.reconfigure("second", "pw2").ok());
    CHECK(network.status().ssid=="first");
    CHECK(network.status().state==NetworkStatus::State::failed);
    CHECK(!network.status().error.empty());
    network_double::failures.erase("wifi_config");
    CHECK(network.reconfigure("second", "pw2").ok());
    CHECK(network.status().ssid=="second");
    CHECK(network.shutdown().ok());
}
void backoff_is_bounded_exponential(){
    CHECK(Network::backoff_ms(0)==1000);CHECK(Network::backoff_ms(1)==2000);CHECK(Network::backoff_ms(2)==4000);
    CHECK(Network::backoff_ms(3)==8000);CHECK(Network::backoff_ms(4)==16000);CHECK(Network::backoff_ms(5)==30000);
    CHECK(Network::backoff_ms(6)==30000);CHECK(Network::backoff_ms(1000000)==30000);
}
void reconnect_does_not_run_during_radio_reconfiguration(){
    network_double::reset();at_ms(10000);Network network;
    CHECK(network.start("first","pw").ok());
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    const auto before=network_double::count("wifi_connect");
    network_double::during_config=[&]{std::thread scheduler([&]{network.tick(12000);});scheduler.join();};
    CHECK(network.reconfigure("second","pw2").ok());
    network_double::during_config={};
    CHECK(network_double::count("wifi_connect")==before);
    network.tick(12001);CHECK(network_double::count("wifi_connect")==before+1);
    CHECK(network.shutdown().ok());
}
void credential_change_hides_old_connection_before_driver_reconfiguration(){
    network_double::reset();Network network;CHECK(network.start("home","old-password").ok());
    got_ip(10,0,0,7);CHECK(network.connected());
    network_double::during_config=[&]{
        address_event(10,0,0,7);
        CHECK(!network.connected());CHECK(network.status().ip.empty());
    };
    CHECK(network.reconfigure("home","new-password").ok());network_double::during_config={};
    CHECK(network.shutdown().ok());
}
void credential_change_reports_disconnect_failure(){
    network_double::reset();Network network;CHECK(network.start("home","old-password").ok());
    got_ip(10,0,0,7);network_double::failures["wifi_disconnect"]=ESP_FAIL;
    CHECK(!network.reconfigure("home","new-password").ok());
    CHECK(!network.connected());CHECK(network.status().ip.empty());
    CHECK(network.status().state==NetworkStatus::State::failed);
    network_double::failures.erase("wifi_disconnect");CHECK(network.shutdown().ok());
}
void stale_same_network_events_before_new_attempt_are_ignored(){
    network_double::reset();at_ms(10000);Network network;CHECK(network.start("home","old-password").ok());
    got_ip(10,0,0,7);CHECK(network.reconfigure("home","new-password").ok());
    associate("home");address_event(10,0,0,7);
    CHECK(!network.connected());CHECK(network.status().ip.empty());
    network.tick(10000);associate("home");address_event(10,0,0,8);
    CHECK(network.connected());CHECK(network.status().ip=="10.0.0.8");CHECK(network.shutdown().ok());
}
void late_old_disconnect_does_not_discard_new_success(){
    network_double::reset();at_ms(10000);Network network;CHECK(network.start("home","old-password").ok());
    got_ip(10,0,0,7);CHECK(network.reconfigure("home","new-password").ok());
    network.tick(10000);network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    associate("home");address_event(10,0,0,8);
    CHECK(network.connected());CHECK(network.status().ip=="10.0.0.8");CHECK(network.shutdown().ok());
}
void reconnect_accepts_a_reused_address(){
    network_double::reset();at_ms(10000);Network network;CHECK(network.start("home","old-password").ok());
    got_ip(10,0,0,7);CHECK(network.reconfigure("home","new-password").ok());
    network.tick(10000);associate("home");address_event(10,0,0,7);
    CHECK(network.connected());CHECK(network.status().ip=="10.0.0.7");CHECK(network.shutdown().ok());
}
void scan_busy_is_reported_and_can_be_retried(){
    network_double::reset();Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("first","pw").ok());
    network_double::during_config=[&]{std::thread requester([&]{CHECK(network.scan().ok());});requester.join();};
    CHECK(network.reconfigure("second","pw2").ok());network_double::during_config={};
    CHECK(network.scan().code=="network_busy");queue.run();CHECK(!network.status().scanning);
    CHECK(network.shutdown().ok());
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
    const auto reasons="\"disconnect_reasons\":[0,"+std::to_string(WIFI_REASON_NO_AP_FOUND)+","+std::to_string(WIFI_REASON_AUTH_FAIL)+"]";
    CHECK(network_debug_json(network.status()).find(reasons)!=std::string::npos);
    network.tick(16999);CHECK(network_double::count("wifi_connect")==3);network.tick(17000);CHECK(network_double::count("wifi_connect")==4);
    CHECK(network.status().state==NetworkStatus::State::connecting);
    // No cliff: every further failure still schedules another attempt, capped at 30 s.
    uint64_t now=17000;
    for(unsigned i=0;i<12;++i){
        at_ms(now);network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
        now+=30000;network.tick(now);CHECK(network_double::count("wifi_connect")==5+i);
    }
    CHECK(network.status().state==NetworkStatus::State::connecting);
    CHECK(network_debug_json(network.status()).find("\"disconnect_reasons\":[0,0,0,0,0,0,0,0]")!=std::string::npos);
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
void successful_ip_during_initial_connect_wins_over_late_error(){
    network_double::reset();at_ms(5000);Network network;network_double::failures["wifi_connect"]=ESP_FAIL;
    network_double::during_connect=[&]{got_ip(192,168,1,20);};
    const auto result=network.start("home","secret");network_double::during_connect={};
    CHECK(result.ok());CHECK(network.connected());CHECK(network.status().state==NetworkStatus::State::connected);
    CHECK(network.status().ip=="192.168.1.20");CHECK(network.status().error.empty());
    network_double::failures.erase("wifi_connect");network.tick(100000);
    CHECK(network_double::count("wifi_connect")==1);CHECK(network.shutdown().ok());
}
void connect_failure_at_start_is_retried(){
    network_double::reset();at_ms(5000);Network network;network_double::failures["wifi_connect"]=ESP_FAIL;
    const auto result=network.start("home","");CHECK(result.code=="network_connect_retrying");
    CHECK(network.status().state==NetworkStatus::State::failed);CHECK(network.status().error=="connect_failed");
    got_ip(192,168,1,20);CHECK(network.status().state==NetworkStatus::State::connected);
    CHECK(result.code=="network_connect_retrying"); // Later callbacks must not change the worker's completion result.
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    network_double::failures.erase("wifi_connect");
    network.tick(5999);CHECK(network_double::count("wifi_connect")==1);
    network.tick(6000);CHECK(network_double::count("wifi_connect")==2);
    CHECK(network_double::config.sta.threshold.authmode==WIFI_AUTH_OPEN);
    CHECK(network.shutdown().ok());
}
void repeated_immediate_retry_failures_publish_failed_state(){
    network_double::reset();at_ms(5000);Network network;CHECK(network.start("home","secret").ok());
    CHECK(network.reconfigure("other","secret").ok());CHECK(network.take_dirty());
    network_double::failures["wifi_connect"]=ESP_FAIL;
    network.tick(5000);CHECK(network_double::count("wifi_connect")==2);CHECK(network.status().state==NetworkStatus::State::connecting);
    network.tick(5999);CHECK(network_double::count("wifi_connect")==2);
    network.tick(6000);CHECK(network_double::count("wifi_connect")==3);CHECK(network.status().state==NetworkStatus::State::connecting);
    network.tick(7999);CHECK(network_double::count("wifi_connect")==3);
    network.tick(8000);CHECK(network_double::count("wifi_connect")==4);CHECK(network.status().state==NetworkStatus::State::failed);
    CHECK(network.status().error=="connect_failed");CHECK(network.take_dirty());
    network_double::failures.erase("wifi_connect");network.tick(11999);CHECK(network_double::count("wifi_connect")==4);
    network.tick(12000);CHECK(network_double::count("wifi_connect")==5);got_ip(192,168,1,20);
    CHECK(network.status().state==NetworkStatus::State::connected);CHECK(network.status().error.empty());
    CHECK(network.shutdown().ok());
}
void successful_ip_event_wins_over_a_late_immediate_connect_error(){
    network_double::reset();at_ms(5000);Network network;CHECK(network.start("home","secret").ok());
    CHECK(network.reconfigure("other","secret").ok());network_double::failures["wifi_connect"]=ESP_FAIL;
    network_double::during_connect=[&]{got_ip(192,168,1,20);};network.tick(5000);network_double::during_connect={};
    CHECK(network.connected());CHECK(network.status().state==NetworkStatus::State::connected);
    CHECK(network.status().ip=="192.168.1.20");CHECK(network.status().error.empty());
    network_double::failures.erase("wifi_connect");CHECK(network.shutdown().ok());
}
void idle_without_credentials_still_scans(){
    network_double::reset();at_ms(2000);Network network;ScanQueue queue;queue.attach(network);
    CHECK(network.scan().code=="network_off"); // radio never started
    network.tick(100000); // no-op, no crash
    CHECK(network.start("","").ok());CHECK(network.status().state==NetworkStatus::State::no_credentials);
    CHECK(network_double::count("wifi_connect")==0);
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);network.tick(100000);CHECK(network_double::count("wifi_connect")==0);
    CHECK(network.status().state==NetworkStatus::State::no_credentials);
    CHECK(network.scan().ok());queue.run();CHECK(network_double::count("wifi_scan_start")==1);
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
    const auto generation = network.link().generation;
    CHECK(network.set_internet(NetworkStatus::Internet::online, generation));
    CHECK(!network.set_internet(NetworkStatus::Internet::offline, generation - 1));
    CHECK(network.link().internet == NetworkStatus::Internet::online);
    CHECK(network.reconfigure("second","pw2").ok());
    CHECK(network_double::count("wifi_start")==1);CHECK(network_double::count("wifi_disconnect")==1);
    CHECK(!network.connected());CHECK(network.status().ssid=="second");CHECK(network.status().ip.empty());
    CHECK(network.status().state==NetworkStatus::State::connecting);CHECK(network.status().internet==NetworkStatus::Internet::unknown);
    // A queued address from the old connection cannot establish the new one.
    address_event(10,0,0,7);CHECK(!network.connected());CHECK(network.status().ip.empty());
    associate("first");address_event(10,0,0,7);CHECK(!network.connected());CHECK(network.status().ip.empty());
    CHECK(std::string(reinterpret_cast<const char*>(network_double::config.sta.ssid))=="second");
    CHECK(std::string(reinterpret_cast<const char*>(network_double::config.sta.password))=="pw2");
    const auto before=network_double::count("wifi_connect");
    network.tick(20000);CHECK(network_double::count("wifi_connect")==before+1); // reconnects at once
    associate("second");address_event(10,0,0,8);CHECK(network.connected());CHECK(network.status().ip=="10.0.0.8");
    CHECK(network.reconfigure(std::string(40,'x'),"").code=="network_config_invalid");CHECK(network.status().ssid=="second");
    // Clearing the SSID idles the radio without tearing it down.
    CHECK(network.reconfigure("","").ok());CHECK(network.status().state==NetworkStatus::State::no_credentials);
    network.tick(30000);CHECK(network_double::count("wifi_connect")==before+1);
    CHECK(network.shutdown().ok());
}
void disconnect_preserves_selection_and_stops_retries(){
    network_double::reset();at_ms(10000);Network network;
    CHECK(network.start("fixture-network","fixture-password").ok());got_ip(10,0,0,2);
    CHECK(network.disconnect().ok());CHECK(network.status().state==NetworkStatus::State::disconnected);
    CHECK(network.status().ssid=="fixture-network");CHECK(network.status().ip.empty());CHECK(!network.connected());
    const auto connects=network_double::count("wifi_connect");
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);network.tick(100000);
    CHECK(network_double::count("wifi_connect")==connects);
    got_ip(10,0,0,3); // A queued old DHCP event must not undo explicit disconnect.
    CHECK(!network.connected());CHECK(network.status().state==NetworkStatus::State::disconnected);CHECK(network.status().ip.empty());
    CHECK(network.reconfigure("fixture-network","fixture-password").ok());network.tick(100001);
    CHECK(network_double::count("wifi_connect")==connects+1);CHECK(network.shutdown().ok());
}
void fast_scan_completion_is_collected_after_start(){
    network_double::reset();network_double::scan_results={record("fixture-ap",-42,true)};
    Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    CHECK(network.scan().ok());CHECK(network.status().scanning);queue.run();CHECK(network_double::scan_was_blocking);
    CHECK(!network.status().scanning);CHECK(network.status().networks.size()==1);
    CHECK(network.status().networks[0].ssid=="fixture-ap");CHECK(network.shutdown().ok());
}
void scan_without_completion_event_times_out(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);
    CHECK(network.start("","").ok());CHECK(network.scan().ok());
    network.tick(2000);CHECK(network.status().scanning);
    network.tick(61000);CHECK(!network.status().scanning);CHECK(!network.status().scan_error.empty());
    CHECK(network.scan().code=="network_busy");network_double::event(WIFI_EVENT,WIFI_EVENT_SCAN_DONE);queue.run();
    CHECK(!network.status().scan_error.empty());CHECK(network.scan().ok());queue.run();
    CHECK(network.status().scan_error.empty());CHECK(network.shutdown().ok());
}
void scan_cancellation_and_rejection_are_visible(){
    network_double::reset();Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    CHECK(network.scan().ok());network.cancel_scan();CHECK(!network.status().scanning);queue.run();
    CHECK(network.status().networks.empty());CHECK(!network.status().scan_error.empty());
    network.set_scan_submit([](auto,auto){return false;});CHECK(!network.scan().ok());
    CHECK(!network.status().scanning);CHECK(!network.status().scan_error.empty());CHECK(network.shutdown().ok());
}
void pending_scan_precedes_reconnect(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);
    CHECK(network.start("fixture", "pw").ok());network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    const auto before=network_double::count("wifi_connect");CHECK(network.scan().ok());
    network.tick(3000);CHECK(network_double::count("wifi_connect")==before);
    queue.run();network.tick(3001);CHECK(network_double::count("wifi_connect")==before+1);CHECK(network.shutdown().ok());
}
void scan_retries_after_driver_reports_connecting(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);
    CHECK(network.start("fixture", "pw").ok());network_double::scan_results={record("fixture-ap",-42,true)};
    network_double::failures["wifi_scan_start"]=ESP_ERR_WIFI_STATE;CHECK(network.scan().ok());queue.run();
    CHECK(network.status().scanning);network_double::failures.clear();at_ms(2000);network.tick(2000);queue.run();
    CHECK(!network.status().scanning);CHECK(network.status().networks.size()==1);CHECK(network.shutdown().ok());
    network_double::scan_results.clear();
}
void scan_retry_gap_allows_reconnect_and_cancellation(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);
    CHECK(network.start("fixture", "pw").ok());network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    network_double::failures["wifi_scan_start"]=ESP_ERR_WIFI_STATE;CHECK(network.scan().ok());queue.run();
    const auto before=network_double::count("wifi_connect");at_ms(2000);network.tick(2000);
    CHECK(network_double::count("wifi_connect")==before+1);CHECK(queue.jobs.empty());
    network.cancel_scan();CHECK(network.status().scan_error=="Scan cancelled");
    network.tick(3000);CHECK(queue.jobs.empty());network_double::failures.clear();CHECK(network.scan().ok());queue.run();
    CHECK(network.shutdown().ok());
}
void due_reconnect_precedes_new_scans(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);
    CHECK(network.start("fixture", "pw").ok());network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    at_ms(2000);const auto before=network_double::count("wifi_connect");CHECK(network.scan().ok());
    CHECK(queue.jobs.empty());network.tick(2000);CHECK(network_double::count("wifi_connect")==before+1);
    network.tick(2001);queue.run();CHECK(!network.status().scanning);CHECK(network.shutdown().ok());
}
void deferred_scan_survives_connect_failure_or_cancellation(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);
    CHECK(network.start("fixture", "pw").ok());network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    at_ms(2000);CHECK(network.scan().ok());CHECK(queue.jobs.empty());network.cancel_scan();network.tick(2000);
    CHECK(queue.jobs.empty());CHECK(!network.status().scanning);
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);at_ms(4000);
    network_double::failures["wifi_connect"]=ESP_FAIL;CHECK(network.scan().ok());CHECK(queue.jobs.empty());
    network.tick(4000);network.tick(4001);queue.run();CHECK(!network.status().scanning);
    network_double::failures.clear();CHECK(network.shutdown().ok());
}
void scan_retry_gap_times_out_without_a_stranded_worker(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    network_double::failures["wifi_scan_start"]=ESP_ERR_WIFI_STATE;CHECK(network.scan().ok());queue.run();
    at_ms(31000);network.tick(31000);CHECK(!network.status().scanning);CHECK(network.status().scan_error=="Scan timed out");
    CHECK(queue.jobs.empty());network_double::failures.clear();CHECK(network.scan().ok());queue.run();CHECK(network.shutdown().ok());
}
void scan_retry_rejected_by_worker_reports_failure(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    network_double::failures["wifi_scan_start"]=ESP_ERR_WIFI_STATE;CHECK(network.scan().ok());queue.run();
    network.set_scan_submit([](auto,auto){return false;});at_ms(2000);network.tick(2000);
    CHECK(!network.status().scanning);CHECK(network.status().scan_error=="Scan worker failed");CHECK(network.shutdown().ok());
}
void driver_timeout_requires_display_restart(){
    network_double::reset();Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    network_double::failures["wifi_scan_start"]=ESP_ERR_WIFI_TIMEOUT;
    CHECK(network.scan().ok());queue.run();CHECK(!network.status().scan_error.empty());
    network_double::failures.clear();CHECK(network.scan().code=="network_busy");
    CHECK(network.shutdown().ok());CHECK(network.start("","").ok());CHECK(network.scan().code=="network_busy");
    CHECK(network.shutdown().ok());
}
void queued_scan_does_not_outlive_network(){
    network_double::reset();ScanQueue queue;
    { Network network;queue.attach(network);CHECK(network.start("","").ok());CHECK(network.scan().ok()); }
    queue.run();CHECK(network_double::count("wifi_scan_start")==0);
}
void scan_collects_sorted_unique_printable_results(){
    network_double::reset();at_ms(1000);Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    network_double::scan_results={record("Alpha",-40,true),record("Beta",-70,false),record("Alpha",-80,true),record("",-30,true),
                                  record("\xff\xfe",-20,true),record("Gamma",-55,true),record("Tab\tName",-10,true)};
    CHECK(network.scan().ok());CHECK(network.status().scanning);CHECK(network.scan().code=="network_busy");queue.run();
    const auto status=network.status();CHECK(!status.scanning);CHECK(status.networks.size()==3);
    CHECK(status.networks[0].ssid=="Alpha");CHECK(status.networks[0].rssi==-40);CHECK(status.networks[0].secure);
    CHECK(status.networks[1].ssid=="Gamma");CHECK(status.networks[2].ssid=="Beta");CHECK(!status.networks[2].secure);
    network_double::scan_results.clear();for(int i=0;i<20;++i)network_double::scan_results.push_back(record(("net"+std::to_string(i)).c_str(),-90+i,i%2==0));
    CHECK(network.scan().ok());queue.run();CHECK(network.status().networks.size()==Network::max_scan_results);
    CHECK(network.status().networks.front().ssid=="net19");CHECK(network.status().networks.back().ssid=="net4");
    network_double::failures["wifi_scan_start"]=ESP_FAIL;CHECK(network.scan().ok());queue.run();
    CHECK(!network.status().scan_error.empty());CHECK(network.status().networks.empty());
    network_double::failures.clear();CHECK(network.scan().ok());queue.run();CHECK(network.status().scan_error.empty());
    CHECK(network.shutdown().ok());network_double::scan_results.clear();
}
void scan_excludes_invalid_unicode_but_preserves_valid_names(){
    network_double::reset();Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    network_double::scan_results={record("\xc0\x80",-20,true),record("\xed\xa0\x80",-21,true),
        record("\xf4\x90\x80\x80",-22,true),record("Caf\xc3\xa9",-30,true)};
    CHECK(network.scan().ok());queue.run();const auto status=network.status();
    CHECK(status.networks.size()==1);CHECK(status.networks[0].ssid=="Caf\xc3\xa9");
    CHECK(network.shutdown().ok());network_double::scan_results.clear();
}
void scan_recovers_after_result_read_failure(){
    for(const auto* failure : {"wifi_scan_count", "wifi_scan_records"}){
        network_double::reset();network_double::scan_results={record("fixture-ap",-42,true)};
        network_double::enforce_scan_list_cleanup=true;network_double::scan_list_retained=false;
        Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());CHECK(network.scan().ok());
        network_double::failures[failure]=ESP_FAIL;queue.run();
        CHECK(!network.status().scan_error.empty());CHECK(network.status().networks.empty());
        network_double::failures.clear();CHECK(network.scan().ok());queue.run();
        CHECK(network.status().scan_error.empty());CHECK(network.status().networks.size()==1);
        CHECK(network.status().networks[0].ssid=="fixture-ap");CHECK(network.shutdown().ok());
        network_double::enforce_scan_list_cleanup=false;network_double::scan_list_retained=false;
    }
    network_double::scan_results.clear();
}
void repeated_scans_release_driver_results(){
    network_double::reset();network_double::scan_results={record("fixture-ap",-42,true)};
    network_double::enforce_scan_list_cleanup=true;network_double::scan_list_retained=false;
    Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    for(int i=0;i<20;++i){CHECK(network.scan().ok());queue.run();CHECK(!network.status().scanning);CHECK(network.status().networks.size()==1);}
    CHECK(network.shutdown().ok());network_double::enforce_scan_list_cleanup=false;network_double::scan_list_retained=false;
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
void signal_strength_read_does_not_restore_signal_after_disconnect(){
    network_double::reset();at_ms(10000);Network network;CHECK(network.start("home", "").ok());got_ip(10,0,0,2);
    network_double::station_record.rssi=-60;
    network_double::during_ap_info=[&]{network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);};
    network.tick(10000);network_double::during_ap_info={};
    CHECK(!network.connected());CHECK(!network.status().has_rssi);CHECK(network.shutdown().ok());
}
void signal_strength_read_does_not_cross_reconnection(){
    network_double::reset();at_ms(10000);Network network;CHECK(network.start("home", "").ok());got_ip(10,0,0,2);
    network_double::station_record.rssi=-60;
    network_double::during_ap_info=[&]{network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);got_ip(10,0,0,3);};
    network.tick(10000);network_double::during_ap_info={};
    CHECK(network.connected());CHECK(network.status().ip=="10.0.0.3");CHECK(!network.status().has_rssi);
    network_double::station_record.rssi=-45;network.tick(10001);
    CHECK(network.status().has_rssi);CHECK(network.status().rssi==-45);CHECK(network.shutdown().ok());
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
void debug_reports_scan_failure_without_misrepresenting_an_empty_scan(){
    network_double::reset();Network network;
    CHECK(network.scan(false).code=="network_off");
    const auto failed=network_debug_json(network.status());
    CHECK(failed.find("\"scan_error\":\"Wi-Fi is off\"")!=std::string::npos);
    NetworkStatus empty;
    CHECK(network_debug_json(empty).find("\"scan_error\"")==std::string::npos);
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
void disabled_scan_reports_error_and_discards_pending_results(){
    network_double::reset();Network network;ScanQueue queue;queue.attach(network);
    CHECK(network.start("","").ok());
    network_double::scan_results={record("stale",-45,true)};
    CHECK(network.scan().ok());
    CHECK(network.scan(false).code=="network_off");
    CHECK(!network.status().scanning);CHECK(network.status().networks.empty());
    CHECK(network.status().scan_error=="Wi-Fi is off");
    queue.run();CHECK(network.status().networks.empty());CHECK(network.status().scan_error=="Wi-Fi is off");
    CHECK(network.shutdown().ok());CHECK(network.status().scan_error=="Wi-Fi is off");
    CHECK(network.start("","").ok());CHECK(network.scan().ok());queue.run();
    CHECK(network.status().scan_error.empty());CHECK(network.shutdown().ok());network_double::scan_results.clear();
}
void disabled_scan_discards_an_inflight_completion(){
    network_double::reset();Network network;CHECK(network.start("","").ok());
    network_double::scan_results={record("stale",-45,true)};
    std::thread worker;network.set_scan_submit([&](auto work,auto){worker=std::thread(std::move(work));return true;});
    std::mutex mutex;std::condition_variable changed;bool entered=false,release=false;
    network_double::during_scan=[&]{std::unique_lock<std::mutex> lock(mutex);entered=true;changed.notify_one();changed.wait(lock,[&]{return release;});};
    CHECK(network.scan().ok());
    bool driver_entered=false;{std::unique_lock<std::mutex> lock(mutex);driver_entered=changed.wait_for(lock,std::chrono::seconds(3),[&]{return entered;});}
    const auto disabled=network.scan(false);const auto disabled_status=network.status();
    {std::lock_guard<std::mutex> lock(mutex);release=true;}changed.notify_one();
    if(worker.joinable())worker.join();
    network_double::during_scan={};
    CHECK(driver_entered);CHECK(disabled.code=="network_off");CHECK(!disabled_status.scanning);
    CHECK(disabled_status.scan_error=="Wi-Fi is off");CHECK(network.status().networks.empty());
    CHECK(network.status().scan_error=="Wi-Fi is off");CHECK(network.shutdown().ok());network_double::scan_results.clear();
}
void empty_scan_can_be_rescanned(){
    network_double::reset();Network network;ScanQueue queue;queue.attach(network);CHECK(network.start("","").ok());
    network_double::scan_results.clear();CHECK(network.scan().ok());queue.run();
    CHECK(!network.status().scanning);CHECK(network.status().networks.empty());CHECK(network.status().scan_error.empty());
    network_double::scan_results={record("later",-55,true)};CHECK(network.scan().ok());queue.run();
    CHECK(network.status().networks.size()==1);CHECK(network.status().networks[0].ssid=="later");
    CHECK(network.status().scan_error.empty());CHECK(network.shutdown().ok());network_double::scan_results.clear();
}
void generic_driver_failure_preserves_specific_reason_within_attempt(){
    network_double::reset();at_ms(10000);Network network;CHECK(network.start("home","wrong").ok());
    wifi_event_sta_disconnected_t handshake{WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT};
    wifi_event_sta_disconnected_t generic{WIFI_REASON_CONNECTION_FAIL};
    wifi_event_sta_disconnected_t missing{WIFI_REASON_NO_AP_FOUND};
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&handshake);
    CHECK(network.status().error=="handshake_timeout");
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&generic);
    CHECK(network.status().error=="handshake_timeout");
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&missing);
    CHECK(network.status().error=="network_not_found");
    got_ip(192,168,1,20);CHECK(network.status().error.empty());
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&generic);
    CHECK(network.status().error=="disconnected");
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&handshake);
    for(int i=0;i<3;++i){network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&generic);CHECK(network.status().error=="handshake_timeout");}
    CHECK(network.reconfigure("home","replacement").ok());CHECK(network.status().error.empty());
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&generic);
    CHECK(network.status().error=="disconnected");CHECK(network.shutdown().ok());
}
void handshake_timeout_is_not_reported_as_proven_bad_credentials(){
    network_double::reset();at_ms(10000);Network network;CHECK(network.start("home","secret").ok());
    wifi_event_sta_disconnected_t timeout{WIFI_REASON_HANDSHAKE_TIMEOUT};
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&timeout);
    CHECK(network.status().error=="handshake_timeout");
    network.tick(11000);
    wifi_event_sta_disconnected_t generic{WIFI_REASON_CONNECTION_FAIL};
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&generic);
    CHECK(network.status().error=="disconnected");CHECK(network.shutdown().ok());
}
int main(){
    handshake_timeout_is_not_reported_as_proven_bad_credentials();
    scan_excludes_invalid_unicode_but_preserves_valid_names();
    signal_strength_read_does_not_restore_signal_after_disconnect();
    signal_strength_read_does_not_cross_reconnection();
    generic_driver_failure_preserves_specific_reason_within_attempt();
    reconnect_accepts_a_reused_address();
    late_old_disconnect_does_not_discard_new_success();
    stale_same_network_events_before_new_attempt_are_ignored();
    credential_change_reports_disconnect_failure();
    credential_change_hides_old_connection_before_driver_reconfiguration();
    failed_shutdown_does_not_report_an_active_connection();
    successful_ip_during_initial_connect_wins_over_late_error();
    disabled_scan_discards_an_inflight_completion();empty_scan_can_be_rescanned();
    disabled_scan_reports_error_and_discards_pending_results();
    scan_request_returns_when_driver_stalls();
    failed_interface_retains_loop_owner();failed_start_can_be_stopped_after_partial_initialization();reconfigure_recovers_partial_start_and_reports_configuration_failure();backoff_is_bounded_exponential();reconnect_follows_backoff_without_a_retry_cliff();
    reconnect_does_not_run_during_radio_reconfiguration();scan_busy_is_reported_and_can_be_retried();connect_failure_at_start_is_retried();repeated_immediate_retry_failures_publish_failed_state();successful_ip_event_wins_over_a_late_immediate_connect_error();idle_without_credentials_still_scans();start_rejects_oversize_credentials();
    reconfigure_switches_credentials_on_a_running_radio();disconnect_preserves_selection_and_stops_retries();fast_scan_completion_is_collected_after_start();scan_without_completion_event_times_out();scan_cancellation_and_rejection_are_visible();pending_scan_precedes_reconnect();scan_retries_after_driver_reports_connecting();scan_retry_gap_allows_reconnect_and_cancellation();due_reconnect_precedes_new_scans();deferred_scan_survives_connect_failure_or_cancellation();scan_retry_gap_times_out_without_a_stranded_worker();scan_retry_rejected_by_worker_reports_failure();driver_timeout_requires_display_restart();queued_scan_does_not_outlive_network();scan_collects_sorted_unique_printable_results();scan_recovers_after_result_read_failure();repeated_scans_release_driver_results();signal_strength_refreshes_in_steps();
    hostname_reaches_the_interface();state_root_shape();debug_reports_scan_failure_without_misrepresenting_an_empty_scan();detach_failures_preserve_callback_owner();restart_after_shutdown_resets_state();
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_network\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
