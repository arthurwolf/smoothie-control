// Production SettingsStore: typed registry, config.yaml parsing and writing, redaction.
#include "sc_platform/settings_store.hpp"
#include <cmath>
#include <iostream>
#include <thread>
using namespace smoothie_control::platform;
using smoothie_control::JsonValue;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
static JsonValue num(double v){return JsonValue(v);}
static const JsonValue& member(const JsonValue& value,const char* key){
    static const JsonValue missing;const auto& object=std::get<JsonValue::Object>(value.data);auto it=object.find(key);return it==object.end()?missing:it->second;
}
static unsigned count_lines_with(const std::string& text,const std::string& needle){
    unsigned n=0;size_t at=0;while((at=text.find(needle,at))!=std::string::npos){++n;at+=needle.size();}return n;
}
// Reduced-motion changes must survive authoritative reload without erasing display preferences.
void reduced_motion_round_trips_without_resetting_brightness(){
 SettingsStore store;bool changed=false;
 CHECK(store.set("display.brightness",num(45),changed).ok());
 CHECK(store.set("display.reduced_motion",JsonValue(true),changed).ok());CHECK(changed);
 SettingsStore reopened;CHECK(reopened.load(store.serialize())==0);
 CHECK(reopened.get("display.reduced_motion")==JsonValue(true));CHECK(reopened.get("display.brightness")==num(45));
 CHECK(!store.set("display.reduced_motion",JsonValue("true"),changed).ok());
}
void defaults_are_not_written(){
    SettingsStore store;
    CHECK(store.get("display.brightness")==num(100));CHECK(store.get("display.timeout_s")==num(0));CHECK(store.get("sound.enabled")==JsonValue(false));
    CHECK(store.get("sound.volume_percent")==num(100));
    CHECK(store.get("wifi.enabled")==JsonValue(true));CHECK(store.get("wifi.ssid")==JsonValue(""));CHECK(store.get("wifi.password")==JsonValue(""));
    CHECK(store.get("network.hostname")==JsonValue("smoothie-control"));CHECK(store.get("live.enabled")==JsonValue(true));
    CHECK(std::holds_alternative<std::nullptr_t>(store.get("no.such").data));
    for(const auto& spec:SettingsStore::registry())CHECK(!store.is_explicit(spec.key));
    const auto text=store.serialize();CHECK(text.rfind("# Smoothie Control settings",0)==0);CHECK(text.find(": ")==std::string::npos);
    CHECK(text.find("plain text")!=std::string::npos); // the stored-in-the-clear trade-off is stated in the file itself
}
void validation_enforces_type_range_and_length(){
    auto bad=[](const char* key,const JsonValue& value,const char* code){const auto s=SettingsStore::validate(key,value);return s.code==code;};
    CHECK(SettingsStore::validate("display.brightness",num(5)).ok());CHECK(SettingsStore::validate("display.brightness",num(100)).ok());
    CHECK(bad("display.brightness",num(4),"setting_out_of_range"));CHECK(bad("display.brightness",num(101),"setting_out_of_range"));
    CHECK(bad("display.brightness",num(50.5),"setting_out_of_range"));CHECK(bad("display.brightness",num(std::nan("")),"setting_out_of_range"));
    CHECK(bad("display.brightness",num(INFINITY),"setting_out_of_range"));CHECK(bad("display.brightness",JsonValue("50"),"setting_out_of_range"));
    CHECK(bad("display.brightness",JsonValue(true),"setting_out_of_range"));
    CHECK(SettingsStore::validate("display.timeout_s",num(0)).ok());CHECK(SettingsStore::validate("display.timeout_s",num(3600)).ok());
    CHECK(bad("display.timeout_s",num(3601),"setting_out_of_range"));CHECK(bad("display.timeout_s",num(-1),"setting_out_of_range"));
    CHECK(SettingsStore::validate("sound.volume_percent",num(0)).ok());CHECK(SettingsStore::validate("sound.volume_percent",num(100)).ok());
    CHECK(bad("sound.volume_percent",num(-1),"setting_out_of_range"));CHECK(bad("sound.volume_percent",num(101),"setting_out_of_range"));
    CHECK(bad("sound.volume_percent",num(50.5),"setting_out_of_range"));
    CHECK(SettingsStore::validate("sound.enabled",JsonValue(true)).ok());CHECK(bad("sound.enabled",num(1),"setting_invalid"));CHECK(bad("live.enabled",JsonValue("true"),"setting_invalid"));
    CHECK(SettingsStore::validate("wifi.ssid",JsonValue("")).ok());CHECK(SettingsStore::validate("wifi.ssid",JsonValue(std::string(32,'s'))).ok());
    CHECK(bad("wifi.ssid",JsonValue(std::string(33,'s')),"setting_invalid"));CHECK(bad("wifi.ssid",num(7),"setting_invalid"));
    CHECK(bad("wifi.ssid",JsonValue(std::string("a\nb")),"setting_invalid"));CHECK(bad("wifi.ssid",JsonValue(std::string("a\x7f")),"setting_invalid"));
    CHECK(SettingsStore::validate("wifi.password",JsonValue("")).ok());CHECK(SettingsStore::validate("wifi.password",JsonValue(std::string(63,'p'))).ok());
    CHECK(SettingsStore::validate("wifi.password",JsonValue(std::string(64,'a'))).ok());CHECK(bad("wifi.password",JsonValue(std::string(65,'p')),"setting_invalid"));
    CHECK(SettingsStore::validate("network.hostname",JsonValue("panel-1")).ok());CHECK(bad("network.hostname",JsonValue("bad_name"),"setting_invalid"));
    CHECK(bad("network.hostname",JsonValue("-lead"),"setting_invalid"));CHECK(bad("network.hostname",JsonValue("trail-"),"setting_invalid"));
    CHECK(bad("network.hostname",JsonValue("with space"),"setting_invalid"));CHECK(bad("network.hostname",JsonValue(""),"setting_invalid"));
    CHECK(bad("network.scan",JsonValue(true),"setting_unknown")); // the scan command is not a stored setting
    CHECK(bad("display",num(1),"setting_unknown"));CHECK(bad("",num(1),"setting_unknown"));
}
void set_reports_changes_and_marks_explicit(){
    SettingsStore store;bool changed=false;const auto start=store.revision();
    CHECK(store.set("display.brightness",num(100),changed).ok());CHECK(changed); // first explicit write of the default value still has to be persisted
    CHECK(store.is_explicit("display.brightness"));CHECK(store.revision()==start+1);
    CHECK(store.set("display.brightness",num(100),changed).ok());CHECK(!changed);CHECK(store.revision()==start+1);
    CHECK(store.set("display.brightness",num(60),changed).ok());CHECK(changed);CHECK(store.get("display.brightness")==num(60));
    const auto rejected=store.set("display.brightness",num(1),changed);CHECK(rejected.code=="setting_out_of_range");CHECK(!changed);
    CHECK(store.get("display.brightness")==num(60));CHECK(store.set("nope",num(1),changed).code=="setting_unknown");CHECK(!changed);
}
void round_trip_keeps_values_and_awkward_text(){
    SettingsStore store;bool changed=false;
    const std::string ssid="My: \"Net\" #1 \\ home",password="p\"w\\d # not a comment:";
    CHECK(store.set("display.brightness",num(35),changed).ok());CHECK(store.set("display.timeout_s",num(120),changed).ok());
    CHECK(store.set("sound.enabled",JsonValue(true),changed).ok());CHECK(store.set("sound.volume_percent",num(35),changed).ok());CHECK(store.set("wifi.enabled",JsonValue(false),changed).ok());
    CHECK(store.set("wifi.ssid",JsonValue(ssid),changed).ok());CHECK(store.set("wifi.password",JsonValue(password),changed).ok());
    const auto wifi = store.wifi_preferences();CHECK(!wifi.enabled&&wifi.ssid==ssid&&wifi.password==password);
    CHECK(store.set("network.hostname",JsonValue("panel-7"),changed).ok());CHECK(store.set("live.enabled",JsonValue(false),changed).ok());
    CHECK(store.set("display.reduced_motion",JsonValue(true),changed).ok());
    CHECK(store.set("usb.mtp_name",JsonValue("Bench: \"panel\" #2"),changed).ok());
    const auto text=store.serialize();
    SettingsStore loaded;CHECK(loaded.load(text)==0);
    for(const auto& spec:SettingsStore::registry()){
        CHECK(loaded.get(spec.key)==store.get(spec.key));
        CHECK(loaded.is_explicit(spec.key)==store.is_explicit(spec.key));
    }
    CHECK(loaded.serialize()==text); // stable: rewriting an unedited file changes nothing
    // Only keys the user set are written.
    SettingsStore partial;CHECK(partial.set("wifi.ssid",JsonValue("only"),changed).ok());
    const auto partial_text=partial.serialize();CHECK(partial_text.find("wifi.ssid: \"only\"\n")!=std::string::npos);
    CHECK(partial_text.find("display.brightness")==std::string::npos);
    // The empty password of an open network is written as "" and read back as explicit.
    CHECK(partial.set("wifi.password",JsonValue(""),changed).ok());SettingsStore open;CHECK(open.load(partial.serialize())==0);
    CHECK(open.is_explicit("wifi.password"));CHECK(open.get("wifi.password")==JsonValue(""));
    CHECK(partial.set("wifi.password",JsonValue(std::string(64,'a')),changed).ok());SettingsStore key;CHECK(key.load(partial.serialize())==0);
    CHECK(key.get("wifi.password")==JsonValue(std::string(64,'a')));
}
void input_availability_round_trips_and_rejects_invalid_modes(){
    SettingsStore store;
    CHECK(store.load("inputs.keyboard: available\ninputs.touch: unavailable\ninputs.encoder: yes\n")==1);
    CHECK(store.get("inputs.keyboard")==JsonValue("available"));
    CHECK(store.get("inputs.touch")==JsonValue("unavailable"));
    CHECK(store.get("inputs.encoder")==JsonValue("auto"));
    bool changed=false;
    CHECK(!store.set("inputs.keyboard",JsonValue(true),changed).ok());
    CHECK(!changed);
    CHECK(store.set("inputs.keyboard",JsonValue("auto"),changed).ok());
    CHECK(changed);
    SettingsStore reopened;
    CHECK(reopened.load(store.serialize())==0);
    CHECK(reopened.is_explicit("inputs.keyboard"));
    const auto root=reopened.snapshot(true);
    CHECK(member(member(root,"inputs"),"keyboard")==JsonValue("auto"));
    CHECK(member(member(root,"inputs"),"touch")==JsonValue("unavailable"));
}
void hand_written_files_parse_leniently_and_report_bad_lines(){
    SettingsStore store;
    const std::string text="# hand written\r\n\r\n"
        "display.brightness: 70   # bare value with comment\r\n"
        "wifi.ssid:\"Packed\"\n"
        "  wifi.password : \"spaced\" # trailing\n"
        "sound.enabled: true\n"
        "network.hostname: lab-panel\n";
    CHECK(store.load(text)==0);
    CHECK(store.get("display.brightness")==num(70));CHECK(store.get("wifi.ssid")==JsonValue("Packed"));CHECK(store.get("wifi.password")==JsonValue("spaced"));
    CHECK(store.get("sound.enabled")==JsonValue(true));CHECK(store.get("network.hostname")==JsonValue("lab-panel"));
    SettingsStore broken;
    const std::string bad="display.brightness: 500\n"        // out of range
        "wifi.enabled: maybe\n"                              // not a boolean
        "no colon here\n"                                    // not a key
        "display.timeout_s: \"30\"\n"                        // number must not be quoted
        "Bad.Key: 1\n"                                       // key syntax
        "wifi.ssid: \"unterminated\n"                        // quote never closed
        "wifi.password: \"bad \\n escape\"\n"                // only \\ and \" escapes exist
        "wifi.ssid: \"\"\n"                                  // explicit forget survives a reload
        "wifi.password:\n"                                   // empty bare value
        "sound.enabled: true\n";                             // the one good line
    CHECK(broken.load(bad)==8);
    CHECK(broken.get("display.brightness")==num(100));CHECK(!broken.is_explicit("display.brightness"));CHECK(broken.get("wifi.enabled")==JsonValue(true));
    CHECK(broken.is_explicit("wifi.ssid"));CHECK(broken.get("wifi.ssid")==JsonValue(""));CHECK(!broken.is_explicit("wifi.password"));CHECK(broken.is_explicit("sound.enabled"));
    // Later lines win; a rejected later line does not undo an earlier good one.
    SettingsStore twice;CHECK(twice.load("display.brightness: 30\ndisplay.brightness: 40\ndisplay.brightness: 900\n")==1);CHECK(twice.get("display.brightness")==num(40));
    // Missing trailing newline and an empty document.
    SettingsStore tail;CHECK(tail.load("display.timeout_s: 15")==0);CHECK(tail.get("display.timeout_s")==num(15));
    SettingsStore empty;CHECK(empty.load("")==0);CHECK(empty.load("\n\n# only comments\n")==0);
}
void unknown_keys_survive_a_rewrite_within_a_bound(){
    SettingsStore store;bool changed=false;
    CHECK(store.load("future.flag: true\nfuture.name: \"two words\"\nfuture.number: 12\nwifi.ssid: \"Net\"\n")==0);
    CHECK(store.set("display.brightness",num(50),changed).ok());
    const auto text=store.serialize();
    CHECK(text.find("future.flag: true\n")!=std::string::npos);CHECK(text.find("future.name: \"two words\"\n")!=std::string::npos);
    CHECK(text.find("future.number: 12\n")!=std::string::npos);
    SettingsStore again;CHECK(again.load(text)==0);CHECK(again.serialize()==text);
    // A hostile file cannot grow the preserved set without bound.
    std::string many;for(int i=0;i<100;++i)many+="x.k"+std::to_string(i)+": "+std::to_string(i)+"\n";
    SettingsStore capped;CHECK(capped.load(many)==0);
    const auto capped_text=capped.serialize();CHECK(count_lines_with(capped_text,"x.k")==64);
    // A key that is already preserved can still be updated at the cap.
    CHECK(capped.load("x.k3: 999\n")==0);CHECK(capped.serialize().find("x.k3: 999\n")!=std::string::npos);
}
void seeds_fill_defaults_only(){
    SettingsStore store;bool changed=false;
    store.seed("display.brightness",num(40));CHECK(store.get("display.brightness")==num(40));CHECK(!store.is_explicit("display.brightness"));
    CHECK(store.serialize().find("display.brightness")==std::string::npos); // seeded values are never written back
    store.seed("display.brightness",num(2));CHECK(store.get("display.brightness")==num(40)); // invalid seed ignored
    store.seed("display.timeout_s",num(9999));CHECK(store.get("display.timeout_s")==num(0));
    store.seed("not.a.key",num(1));CHECK(std::holds_alternative<std::nullptr_t>(store.get("not.a.key").data));
    CHECK(store.set("display.brightness",num(80),changed).ok());store.seed("display.brightness",num(10));CHECK(store.get("display.brightness")==num(80));
    SettingsStore file;CHECK(file.load("wifi.ssid: \"FromFile\"\n")==0);file.seed("wifi.ssid",JsonValue("FromNvs"));CHECK(file.get("wifi.ssid")==JsonValue("FromFile"));
}
void snapshot_is_the_nested_state_root(){
    SettingsStore store;bool changed=false;CHECK(store.set("wifi.ssid",JsonValue("Net"),changed).ok());CHECK(store.set("wifi.password",JsonValue("pw"),changed).ok());
    auto root=store.snapshot(true);
    CHECK(std::get<bool>(member(root,"available").data));
    CHECK(member(member(root,"display"),"brightness")==num(100));CHECK(member(member(root,"display"),"timeout_s")==num(0));
    CHECK(member(member(root,"sound"),"enabled")==JsonValue(false));CHECK(member(member(root,"wifi"),"enabled")==JsonValue(true));
    CHECK(member(member(root,"wifi"),"ssid")==JsonValue("Net"));CHECK(member(member(root,"wifi"),"password")==JsonValue("pw"));
    CHECK(member(member(root,"network"),"hostname")==JsonValue("smoothie-control"));CHECK(member(member(root,"live"),"enabled")==JsonValue(true));
    CHECK(member(member(root,"usb"),"mtp_name")==JsonValue(""));
    CHECK(member(member(root,"inputs"),"keyboard")==JsonValue("auto"));
    CHECK(std::get<JsonValue::Object>(root.data).size()==8);
    CHECK(!std::get<bool>(member(store.snapshot(false),"available").data));
}
void debug_dump_redacts_the_password(){
    SettingsStore store;bool changed=false;
    CHECK(store.set("wifi.ssid",JsonValue("Net"),changed).ok());CHECK(store.set("wifi.password",JsonValue("hunter22"),changed).ok());
    const auto lines=store.dump();
    CHECK(lines.size()==SettingsStore::registry().size());
    std::string all;for(const auto& line:lines)all+=line+"\n";
    CHECK(all.find("hunter22")==std::string::npos);CHECK(all.find("wifi.password=<8 chars>\n")!=std::string::npos);
    CHECK(all.find("wifi.ssid=Net\n")!=std::string::npos);CHECK(all.find("display.brightness=100 (default)\n")!=std::string::npos);
    CHECK(all.find("wifi.enabled=true (default)\n")!=std::string::npos);
    for(const auto& line:lines)CHECK(line.find('\n')==std::string::npos); // one console line per key
}
void concurrent_access_is_serialized(){
    SettingsStore store;
    std::thread writer([&]{bool changed=false;for(int i=0;i<2000;++i){store.set("display.brightness",num(5+i%96),changed);store.set("wifi.ssid",JsonValue("s"+std::to_string(i%50)),changed);}});
    std::thread reader([&]{for(int i=0;i<2000;++i){(void)store.serialize();(void)store.snapshot(true);(void)store.dump();SettingsStore copy;(void)copy.load(store.serialize());}});
    writer.join();reader.join();
    SettingsStore final_copy;CHECK(final_copy.load(store.serialize())==0);CHECK(final_copy.get("wifi.ssid")==store.get("wifi.ssid"));
}
void parsed_values_outlive_the_file_and_reject_partial_numbers() {
    SettingsStore store;
    std::string config = "display.timeout_s: 25";
    config.push_back('\0');
    config += "6\n wifi.ssid: \"Workshop WiFi\" # comment\r\nfuture.label: \"hello world\"\n";
    CHECK(store.load(config) == 1);
    config.assign(config.size(), 'x');
    CHECK(!store.is_explicit("display.timeout_s"));
    CHECK(store.get("display.timeout_s") == num(0));
    CHECK(store.get("wifi.ssid") == JsonValue("Workshop WiFi"));
    CHECK(store.serialize().find("future.label: \"hello world\"") != std::string::npos);
    for (const auto& spec : SettingsStore::registry()) {
        SettingsStore copy;
        bool changed = false;
        CHECK(copy.set(std::string(spec.key), spec.fallback, changed).ok() && changed);
        SettingsStore reopened;
        CHECK(reopened.load(copy.serialize()) == 0);
        CHECK(reopened.is_explicit(spec.key));
        CHECK(reopened.get(spec.key) == spec.fallback);
    }
}
void panel_wifi_is_independent_of_card_edits() {
    SettingsStore store;
    bool changed = false;
    CHECK(store.load("wifi.ssid: card\nwifi.enabled: false\n") == 0);
    CHECK(store.set_panel_wifi("wifi.enabled", true, changed).ok() && changed);
    CHECK(store.set_panel_wifi("wifi.ssid", "panel", changed).ok() && changed);
    CHECK(store.set_panel_wifi("wifi.password", "panel-only", changed).ok() && changed);
    CHECK(store.set_panel_wifi("wifi.password", "second", changed).ok() && changed);
    CHECK(!store.set_panel_wifi("display.brightness", num(95), changed).ok() && !changed);
    CHECK(store.set("display.brightness", num(76), changed).ok());
    CHECK(store.wifi_preferences().password == "second");
    CHECK(store.wifi_preferences().ssid == "panel");
    const auto card = store.serialize();
    SettingsStore reopened;
    CHECK(reopened.load(card) == 0);
    CHECK(!reopened.is_explicit("wifi.password"));
    CHECK(reopened.wifi_preferences().ssid == "card" && !reopened.wifi_preferences().enabled);
    CHECK(reopened.get("display.brightness") == num(76));
    CHECK(!store.provision_wifi("replacement", std::string(65,'x')).ok());
    CHECK(store.serialize() == card && store.wifi_preferences().ssid == "panel");
    CHECK(store.provision_wifi("provisioned", "paired").ok());
    SettingsStore next;
    CHECK(next.load(store.serialize()) == 0);
    CHECK(next.wifi_preferences().ssid == "provisioned" && next.wifi_preferences().password == "paired");
    CHECK(!next.wifi_preferences().enabled);
    CHECK(store.set_panel_wifi("wifi.password", "changed-again", changed).ok());
    CHECK(store.serialize() == next.serialize());
}

int main(){panel_wifi_is_independent_of_card_edits();parsed_values_outlive_the_file_and_reject_partial_numbers();
    reduced_motion_round_trips_without_resetting_brightness();
    input_availability_round_trips_and_rejects_invalid_modes();
    defaults_are_not_written();validation_enforces_type_range_and_length();set_reports_changes_and_marks_explicit();round_trip_keeps_values_and_awkward_text();
    hand_written_files_parse_leniently_and_report_bad_lines();unknown_keys_survive_a_rewrite_within_a_bound();seeds_fill_defaults_only();
    snapshot_is_the_nested_state_root();debug_dump_redacts_the_password();concurrent_access_is_serialized();
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_settings_store\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
