// Production http_get, the open-notify parsers, the internet probe and the live-data poller,
// against the SDK HTTP and Wi-Fi doubles and fake time.
#include "sc_platform/online.hpp"
#include <esp_http_client.h>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using namespace smoothie_control::platform;
using smoothie_control::JsonValue;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
static void at_ms(uint64_t ms){host_time_us=int64_t(ms)*1000;}
static const JsonValue& member(const JsonValue& value,const char* key){
    static const JsonValue missing;const auto& object=std::get<JsonValue::Object>(value.data);auto it=object.find(key);return it==object.end()?missing:it->second;
}
static HttpResult reply(int code,const std::string& body){HttpResult r;r.code=code;r.body=body;return r;}
static HttpResult failed(const char* code){HttpResult r;r.status=Status::failure(code,"test");return r;}
static const std::string iss_body="{\"timestamp\": 1728950000, \"message\": \"success\", \"iss_position\": {\"longitude\": \"-45.6789\", \"latitude\": \"12.3456\"}}";
static const std::string astros_body="{\"people\": [{\"craft\": \"ISS\", \"name\": \"A\"}, {\"craft\": \"ISS\", \"name\": \"B\"}, {\"craft\": \"Tiangong\", \"name\": \"C\"}], \"number\": 3, \"message\": \"success\"}";

void public_ip_response_accepts_only_a_complete_ipv4_address(){
    CHECK(parse_public_ipv4("198.51.100.42\n") == std::optional<std::string>("198.51.100.42"));
    for (const char *body : {"", "<html>login</html>", "1.2.3", "1.2.3.256", "1.2.3.4 extra", "01.2.3.4", "1.2.3.4\n5.6.7.8"})
        CHECK(!parse_public_ipv4(body));
}

void http_get_returns_bounded_plain_responses(){
    transport_double::reset_http();transport_double::http_body="hello";
    auto r=http_get("http://example.test/a?b=1");
    CHECK(r.status.ok());CHECK(r.code==200);CHECK(r.body=="hello");CHECK(transport_double::http_url=="http://example.test/a?b=1");
    CHECK(transport_double::http_allocations==1&&transport_double::http_cleanups==1&&transport_double::http_opens==1&&transport_double::http_closes==1);
    CHECK(transport_double::http.config.disable_auto_redirect);CHECK(transport_double::http.config.timeout_ms==5000);CHECK(transport_double::http.config.crt_bundle_attach==nullptr);
    transport_double::reset_http();transport_double::http_status=204;transport_double::http_body.clear();
    r=http_get("http://probe.test/generate_204");CHECK(r.status.ok());CHECK(r.code==204);CHECK(r.body.empty());
    transport_double::reset_http();transport_double::http_status=404;transport_double::http_body="missing";
    r=http_get("http://example.test/none");CHECK(r.status.ok());CHECK(r.code==404);CHECK(r.body=="missing"); // the caller judges the code
    transport_double::reset_http();transport_double::http_body=std::string(3000,'x'); // several 512-byte reads
    r=http_get("http://example.test/long");CHECK(r.status.ok());CHECK(r.body.size()==3000);
    r=http_get("http://example.test/timeout",4096,1234);CHECK(transport_double::http.config.timeout_ms==1234);
}
void http_get_authenticates_https(){
    transport_double::reset_http();transport_double::http_body="secure";
    const auto r=http_get("https://example.test/status");
    CHECK(r.status.ok());CHECK(r.code==200);CHECK(r.body=="secure");
    CHECK(transport_double::http.config.crt_bundle_attach!=nullptr);
    CHECK(transport_double::http_cleanups==1);
}
void http_get_rejects_unsafe_or_oversize_requests(){
    transport_double::reset_http();
    for(const std::string& url:{std::string(),std::string("http://"),std::string("https://"),std::string("ftp://example.test/"),
                                std::string("example.test"),std::string("HTTP://example.test/"),"http://"+std::string(250,'a')}){
        const auto r=http_get(url);CHECK(r.status.code=="http_url_invalid");CHECK(r.body.empty());
    }
    CHECK(transport_double::http_allocations==0); // nothing was opened
    CHECK(http_get("http://"+std::string(249,'a')).status.ok()); // 256 characters is the limit
    transport_double::reset_http();transport_double::http_allocation_failure=true;
    CHECK(http_get("http://example.test/").status.code=="resource_limit");CHECK(transport_double::http_cleanups==0);
    transport_double::reset_http();transport_double::http_open_error=ESP_FAIL;
    auto r=http_get("http://example.test/");CHECK(r.status.code=="platform_io_error");CHECK(transport_double::http_cleanups==1);CHECK(r.body.empty());
    // Declared length above the bound fails before any body is read.
    transport_double::reset_http();transport_double::http_body="small";transport_double::http_length=5000;
    r=http_get("http://example.test/");CHECK(r.status.code=="http_response_too_large");CHECK(r.body.empty());
    // Unknown length (chunked): the streamed body is still bounded, exactly at the limit is fine.
    transport_double::reset_http();transport_double::http_length=-1;transport_double::http_body=std::string(4096,'a');
    r=http_get("http://example.test/");CHECK(r.status.ok());CHECK(r.body.size()==4096);
    transport_double::http_body=std::string(4097,'a');transport_double::http.offset=0;
    r=http_get("http://example.test/");CHECK(r.status.code=="http_response_too_large");CHECK(r.body.empty());
    transport_double::reset_http();transport_double::http_length=-1;transport_double::http_body="0123456789ab";
    r=http_get("http://example.test/",10);CHECK(r.status.code=="http_response_too_large");
    transport_double::reset_http();transport_double::http_read_failure=true;
    r=http_get("http://example.test/");CHECK(r.status.code=="http_read_failed");CHECK(r.body.empty());CHECK(transport_double::http_cleanups==1);
    transport_double::reset_http();transport_double::http_complete=false;
    r=http_get("http://example.test/");CHECK(r.status.code=="http_incomplete");CHECK(r.body.empty());
    transport_double::reset_http();
}
void iss_parser_accepts_the_real_document_and_rejects_the_rest(){
    auto p=parse_iss_position(iss_body);
    CHECK(p&&p->lat==12.3456&&p->lon==-45.6789&&p->time==1728950000);
    p=parse_iss_position("{\"message\":\"success\",\"timestamp\":5,\"iss_position\":{\"latitude\":-90,\"longitude\":180}}");
    CHECK(p&&p->lat==-90&&p->lon==180&&p->time==5); // numbers and compact form
    p=parse_iss_position("{\n \"message\" :\n \"success\",\n \"timestamp\" : 7 ,\n \"iss_position\": { \"latitude\" : \"1.5\", \"longitude\" : \"2.5\" }\n}");
    CHECK(p&&p->lat==1.5&&p->lon==2.5);
    CHECK(!parse_iss_position(""));CHECK(!parse_iss_position("not json"));CHECK(!parse_iss_position("{}"));
    CHECK(!parse_iss_position("{\"message\":\"failure\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"1\",\"longitude\":\"1\"}}"));
    CHECK(!parse_iss_position("{\"timestamp\":1,\"iss_position\":{\"latitude\":\"1\",\"longitude\":\"1\"}}")); // no message
    CHECK(!parse_iss_position("{\"message\":\"success\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"90.1\",\"longitude\":\"1\"}}"));
    CHECK(!parse_iss_position("{\"message\":\"success\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"1\",\"longitude\":\"-180.5\"}}"));
    CHECK(!parse_iss_position("{\"message\":\"success\",\"timestamp\":-1,\"iss_position\":{\"latitude\":\"1\",\"longitude\":\"1\"}}"));
    CHECK(!parse_iss_position("{\"message\":\"success\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"nan\",\"longitude\":\"1\"}}"));
    CHECK(!parse_iss_position("{\"message\":\"success\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"12abc\",\"longitude\":\"1\"}}"));
    CHECK(!parse_iss_position("{\"message\":\"success\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"1\"}}")); // longitude missing
    CHECK(!parse_iss_position("{\"message\":\"success\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"\",\"longitude\":\"1\"}}"));
    CHECK(!parse_iss_position("{\"message\":\"succ\\u0065ss\",\"timestamp\":1}")); // escapes are refused, not guessed
    CHECK(!parse_iss_position("{\"message\":\"success\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"1\",\"longitude\":"));
}
void astros_parser_counts_people_and_distinct_craft(){
    auto a=parse_astros(astros_body);CHECK(a&&a->people==3&&a->crafts==2);
    a=parse_astros("{\"message\":\"success\",\"number\":0,\"people\":[]}");CHECK(a&&a->people==0&&a->crafts==0);
    a=parse_astros("{\"message\":\"success\",\"number\":12,\"people\":[{\"craft\":\"ISS\",\"name\":\"X\"}]}");CHECK(a&&a->people==12&&a->crafts==1);
    CHECK(!parse_astros(""));CHECK(!parse_astros("{\"message\":\"success\"}"));CHECK(!parse_astros("{\"message\":\"error\",\"number\":3}"));
    CHECK(!parse_astros("{\"message\":\"success\",\"number\":101,\"people\":[]}"));CHECK(!parse_astros("{\"message\":\"success\",\"number\":2.5,\"people\":[]}"));
    CHECK(!parse_astros("{\"message\":\"success\",\"number\":-1,\"people\":[]}"));CHECK(!parse_astros("{\"message\":\"success\",\"number\":\"many\"}"));
}
void live_state_root_reports_data_only_when_present(){
    LiveData data;auto root=live_root(data);
    CHECK(std::get<std::string>(member(root,"status").data)=="idle");CHECK(std::get<JsonValue::Object>(root.data).size()==1);
    data.state=LiveData::State::loading;CHECK(std::get<std::string>(member(live_root(data),"status").data)=="loading");
    data.state=LiveData::State::error;CHECK(std::get<std::string>(member(live_root(data),"status").data)=="error");CHECK(std::get<JsonValue::Object>(live_root(data).data).size()==1);
    data.state=LiveData::State::ok;data.has_data=true;data.iss_lat=1.5;data.iss_lon=-2.5;data.iss_time=1000;data.people_in_space=7;data.craft_count=2;data.updated_ms=4242;
    root=live_root(data);
    CHECK(std::get<std::string>(member(root,"status").data)=="ok");CHECK(std::get<double>(member(root,"iss_lat").data)==1.5);CHECK(std::get<double>(member(root,"iss_lon").data)==-2.5);
    CHECK(std::get<double>(member(root,"iss_time").data)==1000);CHECK(std::get<double>(member(root,"people_in_space").data)==7);
    CHECK(std::get<double>(member(root,"craft_count").data)==2);CHECK(std::get<double>(member(root,"updated_ms").data)==4242);
}
struct Fixture{
    Network network;std::vector<std::function<void()>> jobs;std::vector<std::string> requests;std::map<std::string,HttpResult> replies;
    std::function<void(const std::string&)> on_request;bool accept_jobs=true;
    OnlineServices online{network,
        [this](const std::string& url){requests.push_back(url);if(on_request)on_request(url);auto it=replies.find(url);return it==replies.end()?failed("platform_io_error"):it->second;},
        [this](std::function<void()> job){if(!accept_jobs)return false;jobs.push_back(std::move(job));return true;}};
    Fixture(){
        network_double::reset();at_ms(100000);
        replies[OnlineServices::probe_url]=reply(204,"");replies[OnlineServices::iss_url]=reply(200,iss_body);replies[OnlineServices::astros_url]=reply(200,astros_body);
    }
    void associate(){wifi_event_sta_connected_t data{};data.ssid_len=4;std::memcpy(data.ssid,"home",4);network_double::event(WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&data);}
    void connect(){CHECK(network.start("home","").ok());associate();ip_event_got_ip_t data;data.ip_info.ip.addr=0x0100a8c0;network_double::event(IP_EVENT,IP_EVENT_STA_GOT_IP,&data);}
    // One scheduler turn at `now` followed by the worker running whatever was submitted.
    size_t turn(uint64_t now){at_ms(now);online.tick(now);const auto n=jobs.size();for(auto& job:jobs)job();jobs.clear();return n;}
    ~Fixture(){network.shutdown();}
};
void public_ip_test_reports_real_response_and_clears_it_on_failure(){
    Fixture f; f.connect(); f.online.live_enabled(false);
    f.replies[OnlineServices::public_ip_url]=reply(200,"198.51.100.42\n");
    f.online.request_public_ip();
    CHECK(f.online.live().ip_test==LiveData::IpTest::checking);
    CHECK(f.turn(100000)==1);
    CHECK(f.requests.back()==OnlineServices::public_ip_url);
    auto state=f.online.live();
    CHECK(state.ip_test==LiveData::IpTest::success&&state.public_ip=="198.51.100.42");
    f.replies[OnlineServices::public_ip_url]=reply(200,"<html>captive portal</html>");
    f.online.request_public_ip();CHECK(f.turn(100001)==1);
    state=f.online.live();CHECK(state.ip_test==LiveData::IpTest::failure&&state.public_ip.empty());
    f.replies[OnlineServices::public_ip_url]=failed("time_sync_failed");
    f.online.request_public_ip();CHECK(f.turn(100002)==1);
    state=f.online.live();CHECK(state.ip_test==LiveData::IpTest::failure&&state.public_ip.empty()&&state.ip_test_error=="Time sync failed");
    f.replies[OnlineServices::public_ip_url]=failed("time_sync_timeout");
    f.online.request_public_ip();CHECK(f.turn(100003)==1);
    state=f.online.live();CHECK(state.ip_test==LiveData::IpTest::failure&&state.public_ip.empty()&&state.ip_test_error=="Time sync timed out");
    f.replies[OnlineServices::public_ip_url]=failed("time_sync_unavailable");
    f.online.request_public_ip();CHECK(f.turn(100004)==1);
    state=f.online.live();CHECK(state.ip_test==LiveData::IpTest::failure&&state.public_ip.empty()&&state.ip_test_error=="Time sync unavailable");
}
void nothing_runs_without_a_link(){
    Fixture f;f.online.request_public_ip();
    CHECK(f.online.live().ip_test==LiveData::IpTest::failure);CHECK(f.online.live().ip_test_error=="Not connected");CHECK(f.online.live().public_ip.empty());
    f.online.tick(100000);CHECK(f.jobs.empty());CHECK(f.requests.empty());CHECK(f.online.live().state==LiveData::State::idle);
    CHECK(f.network.start("","").ok());f.online.tick(100000);CHECK(f.jobs.empty()); // radio up, no network joined
    CHECK(f.network.status().internet==NetworkStatus::Internet::unknown);
}
void probe_then_live_poll_follow_their_intervals(){
    Fixture f;f.connect();
    f.online.tick(100000);CHECK(f.jobs.size()==1);CHECK(f.online.busy());CHECK(f.network.status().internet==NetworkStatus::Internet::checking);
    f.online.tick(100000);CHECK(f.jobs.size()==1); // one blocking job in flight at a time
    f.jobs[0]();f.jobs.clear();
    CHECK(f.requests==std::vector<std::string>{OnlineServices::probe_url});CHECK(f.network.status().internet==NetworkStatus::Internet::online);CHECK(!f.online.busy());
    // First live poll right after the probe succeeded.
    CHECK(f.turn(100000)==1);
    CHECK(f.requests.size()==3&&f.requests[1]==OnlineServices::iss_url&&f.requests[2]==OnlineServices::astros_url);
    auto live=f.online.live();
    CHECK(live.state==LiveData::State::ok&&live.has_data);CHECK(live.iss_lat==12.3456&&live.iss_lon==-45.6789&&live.iss_time==1728950000);
    CHECK(live.people_in_space==3&&live.craft_count==2&&live.updated_ms==100000);CHECK(f.online.take_live_dirty());CHECK(!f.online.take_live_dirty());
    // Live every 10 s, probe every 30 s; the probe wins a tie.
    CHECK(f.turn(109999)==0);CHECK(f.turn(110000)==1);CHECK(f.requests.size()==5);
    CHECK(f.turn(119999)==0);CHECK(f.turn(120000)==1);CHECK(f.requests.size()==7);
    CHECK(f.turn(129999)==0);
    CHECK(f.turn(130000)==1);CHECK(f.requests.back()==OnlineServices::probe_url);
    CHECK(f.turn(130000)==1);CHECK(f.requests.back()==OnlineServices::astros_url);
}
void captive_portal_and_failures_mean_offline_with_no_live_polls(){
    Fixture f;f.connect();f.replies[OnlineServices::probe_url]=reply(200,"<html>login</html>");
    CHECK(f.turn(100000)==1);CHECK(f.network.status().internet==NetworkStatus::Internet::offline);
    CHECK(f.turn(100001)==0);CHECK(f.online.live().state==LiveData::State::idle);CHECK(f.requests.size()==1);
    CHECK(f.turn(129999)==0);
    f.replies[OnlineServices::probe_url]=reply(302,"");CHECK(f.turn(130000)==1);CHECK(f.network.status().internet==NetworkStatus::Internet::offline);
    f.replies[OnlineServices::probe_url]=failed("http_read_failed");CHECK(f.turn(160000)==1);CHECK(f.network.status().internet==NetworkStatus::Internet::offline);
    for(const auto& url:f.requests)CHECK(url==OnlineServices::probe_url);
    // Internet appears: the next probe turns online and live polling starts at once.
    f.replies[OnlineServices::probe_url]=reply(204,"");CHECK(f.turn(190000)==1);CHECK(f.network.status().internet==NetworkStatus::Internet::online);
    CHECK(f.turn(190000)==1);CHECK(f.online.live().state==LiveData::State::ok);
    // Losing the link stops everything and the live state goes idle (old data stays).
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    CHECK(f.turn(190500)==0);CHECK(f.online.live().state==LiveData::State::idle);CHECK(f.online.live().has_data);
    CHECK(f.network.status().internet==NetworkStatus::Internet::unknown);
}
void a_probe_result_from_a_replaced_link_is_ignored(){
    {
    Fixture f;f.connect();
    f.online.tick(100000);CHECK(f.jobs.size()==1);
    ip_event_got_ip_t data;data.ip_info.ip.addr=0x0200a8c0;network_double::event(IP_EVENT,IP_EVENT_STA_GOT_IP,&data); // renewed address while the probe runs
    f.jobs[0]();f.jobs.clear();
    CHECK(f.network.status().internet==NetworkStatus::Internet::checking); // the old link's answer must not label the new one
    CHECK(f.turn(100001)==1);CHECK(f.network.status().internet==NetworkStatus::Internet::online);
    }
    // Link lost while the probe runs: result dropped, and the next link is probed again.
    Fixture g;g.connect();g.online.tick(100000);CHECK(g.jobs.size()==1);
    network_double::event(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    g.jobs[0]();g.jobs.clear();CHECK(g.network.status().internet==NetworkStatus::Internet::unknown);
    g.associate();ip_event_got_ip_t again;again.ip_info.ip.addr=0x0300a8c0;network_double::event(IP_EVENT,IP_EVENT_STA_GOT_IP,&again);
    CHECK(g.turn(100002)==1);CHECK(g.network.status().internet==NetworkStatus::Internet::online);
}
void live_poll_reports_loading_errors_and_keeps_old_data(){
    Fixture f;f.connect();CHECK(f.turn(100000)==1);
    // First poll: loading while the request runs.
    LiveData::State seen=LiveData::State::idle;f.on_request=[&](const std::string& url){if(url==OnlineServices::iss_url)seen=f.online.live().state;};
    f.replies[OnlineServices::iss_url]=reply(500,"oops");
    CHECK(f.turn(100000)==1);CHECK(seen==LiveData::State::loading);CHECK(f.online.live().state==LiveData::State::error);CHECK(!f.online.live().has_data);
    CHECK(f.requests.back()==OnlineServices::iss_url); // astros not requested after the position failed
    CHECK(f.turn(109999)==0);
    // Recovery.
    f.replies[OnlineServices::iss_url]=reply(200,iss_body);CHECK(f.turn(110000)==1);CHECK(f.online.live().state==LiveData::State::ok);CHECK(f.online.live().has_data);
    // Later failures keep the last good numbers and are not shown as loading.
    seen=LiveData::State::idle;f.replies[OnlineServices::astros_url]=reply(200,"{\"message\":\"failure\"}");
    CHECK(f.turn(120000)==1);CHECK(seen==LiveData::State::ok);
    auto live=f.online.live();CHECK(live.state==LiveData::State::error&&live.has_data&&live.iss_lat==12.3456&&live.people_in_space==3&&live.updated_ms==110000);
    // A position that parses but a crew document that does not never half-updates the data.
    f.replies[OnlineServices::iss_url]=reply(200,"{\"message\":\"success\",\"timestamp\":1,\"iss_position\":{\"latitude\":\"5\",\"longitude\":\"6\"}}");
    CHECK(f.turn(130000)==1); // probe due first
    CHECK(f.turn(130000)==1);CHECK(f.online.live().iss_lat==12.3456);
    f.replies[OnlineServices::astros_url]=reply(200,astros_body);CHECK(f.turn(140000)==1);CHECK(f.online.live().iss_lat==5);CHECK(f.online.live().state==LiveData::State::ok);
    f.replies[OnlineServices::iss_url]=failed("http_incomplete");CHECK(f.turn(150000)==1);CHECK(f.online.live().state==LiveData::State::error);
}
void live_polling_can_be_disabled(){
    Fixture f;f.connect();CHECK(f.turn(100000)==1);CHECK(f.turn(100000)==1);CHECK(f.online.live().state==LiveData::State::ok);
    f.online.live_enabled(false);CHECK(f.turn(110000)==0);CHECK(f.online.live().state==LiveData::State::idle);CHECK(f.online.live().has_data);
    CHECK(f.turn(125000)==0); // still no live requests, only probes
    CHECK(f.turn(130000)==1);CHECK(f.requests.back()==OnlineServices::probe_url);CHECK(f.network.status().internet==NetworkStatus::Internet::online);
    f.online.live_enabled(true);const auto before=f.requests.size();CHECK(f.turn(130001)==1);CHECK(f.requests.size()==before+2);CHECK(f.online.live().state==LiveData::State::ok);
}
void a_refused_job_does_not_wedge_the_poller(){
    Fixture f;f.connect();f.accept_jobs=false;
    f.online.tick(100000);CHECK(!f.online.busy());CHECK(f.jobs.empty());
    f.online.tick(100100);CHECK(!f.online.busy());
    f.accept_jobs=true;CHECK(f.turn(100200)==1);CHECK(f.network.status().internet==NetworkStatus::Internet::online);
}
void queued_live_work_observes_link_and_preference_changes() {
    Fixture f;
    f.connect();
    CHECK(f.turn(100000) == 1);
    f.online.tick(100001);
    CHECK(f.jobs.size() == 1);
    f.online.live_enabled(false);
    f.online.live_enabled(true);
    f.jobs.front()();
    f.jobs.clear();
    CHECK(!f.online.busy() && f.requests.size() == 1);
    CHECK(f.online.live().state == LiveData::State::idle);
    f.on_request = [&](const std::string& url) {
        if (url == OnlineServices::iss_url)
            network_double::event(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED);
    };
    CHECK(f.turn(100002) == 1);
    CHECK(f.requests.size() == 2 && f.requests.back() == OnlineServices::iss_url);
    CHECK(!f.online.live().has_data && f.online.live().state == LiveData::State::idle);
    CHECK(!f.online.busy());
}

void a_renewed_address_retires_an_inflight_probe() {
    Fixture f;
    f.connect();
    f.on_request = [&](const std::string& url) {
        if (url == OnlineServices::probe_url) {
            ip_event_got_ip_t changed{};
            changed.ip_info.ip.addr = 0x0200a8c0;
            network_double::event(IP_EVENT, IP_EVENT_STA_GOT_IP, &changed);
        }
    };
    CHECK(f.turn(100000) == 1);
    CHECK(f.network.link().internet == NetworkStatus::Internet::checking);
    CHECK(!f.online.busy());
    f.on_request = {};
    CHECK(f.turn(100001) == 1);
    CHECK(f.network.link().internet == NetworkStatus::Internet::online);
    CHECK(f.requests.size() == 2);
}

void stale_public_address_checks_do_not_use_the_radio() {
    Fixture f;
    f.connect();
    f.online.request_public_ip();
    f.online.tick(100000);
    CHECK(f.jobs.size() == 1);
    network_double::event(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED);
    f.jobs.front()();
    f.jobs.clear();
    CHECK(f.requests.empty() && !f.online.busy());
    CHECK(f.online.live().ip_test == LiveData::IpTest::failure);
    CHECK(f.online.live().ip_test_error == "Connection changed");
}

int main(){
    queued_live_work_observes_link_and_preference_changes();
    a_renewed_address_retires_an_inflight_probe();
    stale_public_address_checks_do_not_use_the_radio();
    public_ip_response_accepts_only_a_complete_ipv4_address();
    public_ip_test_reports_real_response_and_clears_it_on_failure();
    http_get_returns_bounded_plain_responses();http_get_authenticates_https();http_get_rejects_unsafe_or_oversize_requests();iss_parser_accepts_the_real_document_and_rejects_the_rest();
    astros_parser_counts_people_and_distinct_craft();live_state_root_reports_data_only_when_present();nothing_runs_without_a_link();
    probe_then_live_poll_follow_their_intervals();captive_portal_and_failures_mean_offline_with_no_live_polls();a_probe_result_from_a_replaced_link_is_ignored();
    live_poll_reports_loading_errors_and_keeps_old_data();live_polling_can_be_disabled();a_refused_job_does_not_wedge_the_poller();
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_online\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
