// Actual settings codec/recovery policy; NVS persistence is an explicit double.
#include "sc_platform/storage.hpp"
#include "sc_platform/emulated_settings.hpp"
#include "sc_platform/wifi_preferences.hpp"
#include "sc_platform/configuration.hpp"
#include "sc_platform/gesture_preferences.hpp"
#include <mbedtls/sha256.h>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {
std::string sha256_hex(const uint8_t* bytes,size_t count){uint8_t digest[32];if(mbedtls_sha256(bytes,count,digest,0))return {};std::string out;const char* hex="0123456789abcdef";for(auto byte:digest){out+=hex[byte>>4];out+=hex[byte&15];}return out;}
}
void gesture_editor_offers_attached_buttons_and_explains_repeat_conflicts(){
 const std::map<PressButton,std::string> buttons={{PressButton::enter,""},{PressButton::up,""},{PressButton::down,"Hold repeat reserves this button"}};
 GesturePreferenceEditor editor(false,buttons);GestureConfiguration current;
 CHECK(editor.select("up","long").ok());auto view=editor.view(current);CHECK(view.ok);
 const auto& fields=std::get<JsonValue::Object>(view.value.data);CHECK(fields.at("selected_available")==JsonValue(true));
 bool found=false;for(const auto& entry:std::get<JsonValue::Array>(fields.at("slot_entries").data)){
  const auto& row=std::get<JsonValue::Object>(entry.data);if(row.at("key")==JsonValue("up-double"))found=true;
 }CHECK(found);
 CHECK(editor.choose_action(current,"home").ok());const auto candidate=editor.action_candidate(current);CHECK(candidate.ok);
 CHECK(candidate.value.bindings.at(PressButton::up).at(PressGesture::long_press).kind==GestureAction::Kind::home);CHECK(current.bindings.empty());
 CHECK(editor.select("down","long").ok());view=editor.view(current);CHECK(view.ok);
 const auto& disabled=std::get<JsonValue::Object>(view.value.data);CHECK(disabled.at("selected_available")==JsonValue(false));
 CHECK(std::get<std::string>(disabled.at("capability_status").data).find("repeat")!=std::string::npos);
 CHECK(!editor.choose_action(current,"home").ok());
 CHECK(editor.select("back","long").ok());CHECK(!editor.edit(current,"binding",JsonValue::Object{{"kind","home"}}).ok);
 CHECK(std::get<JsonValue::Object>(editor.view(current).value.data).at("selected_available")==JsonValue(false));
}
void gesture_preferences_preserve_and_reopen(){
    Settings settings;CHECK(settings.initialize().ok());GesturePreferences preferences(settings);GestureConfiguration config;
    CHECK(preferences.read(ControlScheme::two_button,config).ok());CHECK(config.timing.long_ms==650);CHECK(config.bindings.at(PressButton::enter).at(PressGesture::double_click).kind==GestureAction::Kind::history_back);
    CHECK(preferences.read(ControlScheme::encoder,config).ok());CHECK(config.bindings.at(PressButton::enter).at(PressGesture::double_click).kind==GestureAction::Kind::previous_screen);
    const std::string text=R"({"version":1,"long_ms":900,"gap_ms":400,"bindings":{"enter":{"long":{"kind":"home"}}}})";const Bytes bytes(text.begin(),text.end());
    CHECK(preferences.write(ControlScheme::two_button,bytes).ok());settings.shutdown();CHECK(settings.initialize().ok());
    CHECK(preferences.read(ControlScheme::two_button,config).ok());CHECK(config.timing.long_ms==900);CHECK(config.bindings.at(PressButton::enter).at(PressGesture::long_press).kind==GestureAction::Kind::home);
    CHECK(preferences.read(ControlScheme::encoder,config).ok());CHECK(config.timing.long_ms==650);
    const auto records=nvs_double::records;CHECK(!preferences.write(ControlScheme::two_button,Bytes{'{'}).ok());CHECK(nvs_double::records==records);
    const std::string future=R"({"version":2,"long_ms":650,"gap_ms":300,"bindings":{}})";CHECK(settings.write("gestures_two",Bytes(future.begin(),future.end())).ok());const auto preserved=nvs_double::records;
    CHECK(!preferences.read(ControlScheme::two_button,config).ok());CHECK(!preferences.write(ControlScheme::two_button,bytes).ok());CHECK(nvs_double::records==preserved);
    CHECK(!preferences.read(static_cast<ControlScheme>(99),config).ok());CHECK(!preferences.write(static_cast<ControlScheme>(99),bytes).ok());
    CHECK(settings.write("gestures_cross",Bytes{'{'}).ok());const auto corrupt=nvs_double::records;CHECK(!preferences.write(ControlScheme::cross,bytes).ok());CHECK(nvs_double::records==corrupt);
    nvs_double::commit_error=ESP_FAIL;CHECK(!preferences.write(ControlScheme::encoder,bytes).ok());nvs_double::commit_error=ESP_OK;
    FavoriteConfiguration favorites;CHECK(preferences.read_favorites(favorites).ok());CHECK(favorites.entries.empty());
    const std::string favorite_text=R"({"version":1,"entries":[{"id":"prepare","label":"Preparation","action":{"kind":"open_screen","path":"prepare.yaml"}},{"id":"park","label":"Park","action":{"kind":"run_macro","macro_id":"park"}}]})";
    const Bytes favorite_bytes(favorite_text.begin(),favorite_text.end());CHECK(preferences.write_favorites(favorite_bytes).ok());settings.shutdown();CHECK(settings.initialize().ok());CHECK(preferences.read_favorites(favorites).ok());CHECK(favorites.entries.size()==2);CHECK(favorites.entries[0].id=="prepare");CHECK(favorites.entries[1].action.macro_id=="park");
    const auto saved_favorites=nvs_double::records;CHECK(!preferences.write_favorites(Bytes{'{'}).ok());CHECK(nvs_double::records==saved_favorites);
    const std::string newer=R"({"version":2,"entries":[]})";CHECK(settings.write("favorites_v1",Bytes(newer.begin(),newer.end())).ok());const auto newer_records=nvs_double::records;CHECK(!preferences.read_favorites(favorites).ok());CHECK(!preferences.write_favorites(favorite_bytes).ok());CHECK(nvs_double::records==newer_records);
    settings.shutdown();nvs_double::records.clear();nvs_double::opens=nvs_double::closes=nvs_double::sets=nvs_double::commits=0;
}
// Favorite editing must preserve stable identities and never turn a draft into an executable action.
void favorite_editor_projects_inert_drafts_and_commits_only_matching_save(){
 FavoriteConfiguration current;FavoritePreferenceEditor editor;
 CHECK(editor.add(current).ok());CHECK(editor.field("label",JsonValue("Preparation")).ok());
 CHECK(editor.field("path",JsonValue("prepare.yaml")).ok());
 auto projection=editor.view(current);CHECK(projection.ok);
 const auto& fields=std::get<JsonValue::Object>(projection.value.data);
 CHECK(fields.at("label")==JsonValue("Preparation"));CHECK(fields.at("path")==JsonValue("prepare.yaml"));
 CHECK(std::get<JsonValue::Array>(fields.at("entries").data).empty());
 auto candidate=editor.candidate(current);CHECK(candidate.ok);CHECK(editor.accept_staged(candidate.value).ok());
 CHECK(editor.field("label",JsonValue("Preparation updated")).ok());
 auto coalesced=editor.candidate(candidate.value);CHECK(coalesced.ok);
 CHECK(coalesced.value.entries.size()==1&&coalesced.value.entries[0].label=="Preparation updated");
 auto collision=candidate.value;collision.entries[0].label="Concurrent favorite";
 CHECK(!editor.candidate(collision).ok);
 FavoritePreferenceSave save(current);CHECK(save.stage(candidate.value,100,600).ok());CHECK(!save.begin(699));
 auto request=save.begin(700);CHECK(request);CHECK(save.active().entries.empty());
 CHECK(!save.finish(request->generation+1,{}));CHECK(save.busy());
 CHECK(!save.finish(request->generation,Status::failure("storage_write_failed","fixture")));
 CHECK(save.active().entries.empty());CHECK(save.stage(candidate.value,800,0).ok());
 request=save.begin(800);CHECK(request);CHECK(save.finish(request->generation,{}));
 CHECK(save.active().entries.size()==1&&save.active().entries[0].id=="favorite-1");
 auto invalid=candidate.value;invalid.entries.push_back(invalid.entries[0]);
 CHECK(!save.stage(invalid,900,0).ok());CHECK(!save.pending());
}
void favorite_editor_preserves_identity_order_and_invalid_drafts(){
 FavoriteConfiguration current;FavoritePreferenceEditor editor;
 CHECK(editor.add(current).ok());CHECK(!editor.candidate(current).ok);
 CHECK(editor.field("label",JsonValue("Prepare")).ok());
 CHECK(editor.field("path",JsonValue("prepare.yaml")).ok());
 auto added=editor.candidate(current);CHECK(added.ok&&added.value.entries.size()==1);
 CHECK(added.value.entries[0].id=="favorite-1");CHECK(added.value.entries[0].label=="Prepare");
 current=added.value;CHECK(editor.select(current,"favorite-1").ok());
 CHECK(editor.field("path",JsonValue("../bad.yaml")).ok());CHECK(!editor.candidate(current).ok);
 CHECK(current.entries[0].action.path=="prepare.yaml");
 CHECK(!editor.select(current,"missing").ok());CHECK(editor.add(current).ok());
 CHECK(editor.field("kind",JsonValue("run_macro")).ok());CHECK(!editor.candidate(current).ok);
 CHECK(editor.field("macro_id",JsonValue("park")).ok());
 added=editor.candidate(current);CHECK(added.ok);current=added.value;
 CHECK(current.entries[1].id=="favorite-2");CHECK(current.entries[1].action.macro_id=="park");
 auto moved=editor.move(current,-1);CHECK(moved.ok&&moved.value.entries[0].id=="favorite-2");
 CHECK(moved.value.entries[1].action.path=="prepare.yaml");
 CHECK(!editor.move(current,2).ok);CHECK(!editor.field("kind",JsonValue("home")).ok());
 auto removed=editor.remove(moved.value);CHECK(removed.ok&&removed.value.entries.size()==1);
 CHECK(removed.value.entries[0].id=="favorite-1");
 CHECK(!editor.candidate(removed.value).ok); // removed selection cannot resurrect an entry
}
// A failed or stale storage completion must never replace the active profile.
void gesture_save_coalesces_and_applies_only_matching_success(){
 GestureConfiguration active;GesturePreferenceSave save(active);
 auto draft=active;draft.timing.long_ms=800;
 CHECK(save.stage(draft,100,600).ok());CHECK(!save.begin(699));
 draft.timing.gap_ms=450;CHECK(save.stage(draft,500,600).ok());
 CHECK(!save.begin(1099));auto first=save.begin(1100);CHECK(first);
 CHECK(first->configuration.timing.long_ms==800&&first->configuration.timing.gap_ms==450);
 CHECK(!save.stage(active,1101,0).ok());CHECK(!save.begin(1200));
 CHECK(!save.finish(first->generation+1,{}));CHECK(save.busy());
 CHECK(!save.finish(first->generation,Status::failure("storage_write_failed","fixture")));
 CHECK(!save.busy());CHECK(save.active().timing.long_ms==650);
 CHECK(save.stage(draft,1300,0).ok());auto retry=save.begin(1300);CHECK(retry);
 CHECK(save.finish(retry->generation,{}));CHECK(save.active().timing.long_ms==800);
 auto invalid=draft;invalid.timing.gap_ms=1;CHECK(!save.stage(invalid,1400,0).ok());
 CHECK(!save.begin(1400));CHECK(save.active().timing.gap_ms==450);
}
// Panel editors save typed drafts; invalid drafts must not change NVS.
void device_editor_validates_before_persistence_and_preserves_other_bindings(){
 Settings settings;CHECK(settings.initialize().ok());GesturePreferences preferences(settings);GestureConfiguration original;
 CHECK(preferences.read(ControlScheme::encoder,original,false).ok());GesturePreferenceEditor editor(false);
 CHECK(editor.select("next","long").ok());
 auto home=editor.edit(original,"binding",JsonValue::Object{{"kind","home"}});CHECK(home.ok);CHECK(home.value.bindings.at(PressButton::enter).at(PressGesture::double_click).kind==GestureAction::Kind::history_back);
 auto target=editor.edit(home.value,"binding",JsonValue::Object{{"kind","open_screen"},{"path","screens/job.yaml"}});CHECK(target.ok);
 CHECK(preferences.write(ControlScheme::encoder,target.value).ok());GestureConfiguration reopened;CHECK(preferences.read(ControlScheme::encoder,reopened,false).ok());CHECK(reopened.bindings.at(PressButton::next).at(PressGesture::long_press).path=="screens/job.yaml");
 CHECK(!editor.select("next","single").ok());CHECK(!editor.select("missing","double").ok());
 auto timing=editor.edit(reopened,"long_ms",975.0);CHECK(timing.ok&&timing.value.timing.long_ms==975);CHECK(timing.value.timing.gap_ms==300);
 CHECK(!editor.edit(reopened,"gap_ms",10.0).ok);CHECK(!editor.edit(reopened,"binding",JsonValue::Object{{"kind","open_screen"},{"path","../escape.yaml"}}).ok);CHECK(!editor.edit(reopened,"unknown",true).ok);
 auto defaults=editor.edit(timing.value,"defaults",true);CHECK(defaults.ok);CHECK(defaults.value.timing.long_ms==650);CHECK(defaults.value.bindings.at(PressButton::enter).at(PressGesture::double_click).kind==GestureAction::Kind::history_back);
 CHECK(preferences.read(ControlScheme::encoder,reopened,false).ok());CHECK(reopened.bindings.at(PressButton::next).at(PressGesture::long_press).path=="screens/job.yaml");
 const auto view=editor.view(reopened);CHECK(view.ok);
 const auto& fields=std::get<JsonValue::Object>(view.value.data);
 CHECK(fields.at("selected_slot")==JsonValue("next-long"));CHECK(fields.at("selected_action")==JsonValue("open_screen"));
 const auto& rows=std::get<JsonValue::Array>(fields.at("slot_entries").data);CHECK(rows.size()==6);
 CHECK(std::get<JsonValue::Object>(rows[0].data).at("text")==JsonValue("Enter / Select long press — Contextual actions"));
 CHECK(std::get<JsonValue::Object>(fields.at("action_parameters").data).at("path")==JsonValue("screens/job.yaml"));
 CHECK(fields.count("action_entries")==1);
 const auto& actions=std::get<JsonValue::Array>(fields.at("action_entries").data);CHECK(actions.size()==22);
 CHECK(std::get<JsonValue::Object>(actions[1].data).at("key")==JsonValue("home"));
 CHECK(std::get<JsonValue::Object>(actions[1].data).at("text")==JsonValue("Home"));
 CHECK(editor.choose_action(reopened,"run_macro").ok());
 CHECK(!editor.action_candidate(reopened).ok);
 const auto draft_view=editor.view(reopened);CHECK(draft_view.ok);
 CHECK(std::get<JsonValue::Object>(draft_view.value.data).at("selected_action")==JsonValue("run_macro"));
 CHECK(editor.action_parameter(reopened,"macro_id",JsonValue("quiet")).ok());
 const auto macro=editor.action_candidate(reopened);CHECK(macro.ok);
 CHECK(macro.value.bindings.at(PressButton::next).at(PressGesture::long_press).macro_id=="quiet");
 CHECK(!editor.action_parameter(reopened,"path",JsonValue("screens/job.yaml")).ok());
 CHECK(!editor.choose_action(reopened,"unknown_action").ok());
 CHECK(editor.select("enter","double").ok());
 const auto selected_view=editor.view(reopened);CHECK(selected_view.ok);
 CHECK(std::get<JsonValue::Object>(selected_view.value.data).at("selected_action")==JsonValue("history_back"));
 GestureConfiguration unchanged;CHECK(preferences.read(ControlScheme::encoder,unchanged,false).ok());
 CHECK(unchanged.bindings.at(PressButton::next).at(PressGesture::long_press).path=="screens/job.yaml");
 auto invalid=reopened;invalid.timing.long_ms=0;CHECK(!editor.view(invalid).ok);
 settings.shutdown();
}
void typed_gesture_preferences_save_and_validate(){
    Settings settings;CHECK(settings.initialize().ok());GesturePreferences preferences(settings);
    GestureConfiguration draft;draft.timing={975,425};
    GestureAction bookmark;bookmark.kind=GestureAction::Kind::open_screen;bookmark.path="screens/job.yaml";
    draft.bindings[PressButton::enter][PressGesture::double_click]=bookmark;
    CHECK(preferences.write(ControlScheme::two_button,draft).ok());
    settings.shutdown();CHECK(settings.initialize().ok());GestureConfiguration restored;
    CHECK(preferences.read(ControlScheme::two_button,restored).ok());
    CHECK(restored.timing.long_ms==975&&restored.timing.gap_ms==425);
    CHECK(restored.bindings.at(PressButton::enter).at(PressGesture::double_click).path=="screens/job.yaml");
    const auto saved=nvs_double::records;
    draft.bindings[PressButton::enter][PressGesture::single]=bookmark;
    CHECK(!preferences.write(ControlScheme::two_button,draft).ok());CHECK(nvs_double::records==saved);
    draft.bindings[PressButton::enter].erase(PressGesture::single);draft.timing.long_ms=0;
    CHECK(!preferences.write(ControlScheme::two_button,draft).ok());CHECK(nvs_double::records==saved);
    FavoriteConfiguration favorites;favorites.entries.push_back({"job","Job \"A\" settings",bookmark});
    CHECK(preferences.write_favorites(favorites).ok());
    settings.shutdown();CHECK(settings.initialize().ok());FavoriteConfiguration restored_favorites;
    CHECK(preferences.read_favorites(restored_favorites).ok());CHECK(restored_favorites.entries.size()==1);
    CHECK(restored_favorites.entries[0].label=="Job \"A\" settings");
    CHECK(restored_favorites.entries[0].action.path=="screens/job.yaml");
    const auto saved_favorites=nvs_double::records;favorites.entries.push_back(favorites.entries[0]);
    CHECK(!preferences.write_favorites(favorites).ok());CHECK(nvs_double::records==saved_favorites);
    settings.shutdown();nvs_double::records.clear();nvs_double::opens=nvs_double::closes=nvs_double::sets=nvs_double::commits=0;
}
void local_host_configuration_missing_only(){
    nvs_double::records.clear();
    nvs_double::opens=nvs_double::closes=nvs_double::sets=nvs_double::commits=0;
    Settings settings;
    HostConfigurationSource source=HostConfigurationSource::unavailable;
    const Status init_failure{"settings_unavailable","Initialization failed in this test"};
    auto failed=load_local_host_configuration(settings,init_failure,source);
    CHECK(!failed.ok && failed.error.code=="settings_unavailable");
    CHECK(source==HostConfigurationSource::unavailable);
    CHECK(nvs_double::sets==0 && nvs_double::records.empty());
    const auto initialized=settings.initialize();
    CHECK(initialized.ok());
    CHECK(!load_host_configuration(settings).ok); // Full mode still rejects absence.
    auto builtin=load_local_host_configuration(settings,initialized,source);
    CHECK(builtin.ok && source==HostConfigurationSource::builtin_local);
    CHECK(builtin.value.version==1 && builtin.value.machine.id=="unconfigured");
    CHECK(!builtin.value.allow_machine && !builtin.value.allow_mutations && !builtin.value.allow_console);
    CHECK(!builtin.value.serial_electrically_confirmed && !builtin.value.allow_cooperative_trusted_plugins);
    CHECK(nvs_double::sets==0 && nvs_double::records.empty());
    auto yaml=[](const std::string& text){return Bytes(text.begin(),text.end());};
    CHECK(settings.write("host_config",yaml("version: 1\nallow_machine: true\n")).ok());
    auto persisted=load_local_host_configuration(settings,initialized,source);
    CHECK(persisted.ok && source==HostConfigurationSource::persisted && persisted.value.allow_machine);
    CHECK(load_host_configuration(settings).ok); // Existing full-mode loader is unchanged.
    CHECK(settings.write("host_config",yaml("version: 2\n")).ok());
    const auto future_record=nvs_double::records.at("1:host_config");
    const auto writes_after_future=nvs_double::sets;
    auto future=load_local_host_configuration(settings,initialized,source);
    CHECK(!future.ok && future.error.code=="settings_future_version");
    CHECK(source==HostConfigurationSource::unavailable);
    CHECK(nvs_double::sets==writes_after_future && nvs_double::records.at("1:host_config")==future_record);
    CHECK(settings.write("host_config",Bytes{'{'}).ok());
    const auto malformed_record=nvs_double::records.at("1:host_config");
    auto malformed=load_local_host_configuration(settings,initialized,source);
    CHECK(!malformed.ok && source==HostConfigurationSource::unavailable);
    CHECK(nvs_double::records.at("1:host_config")==malformed_record);
    auto& record=nvs_double::records.at("1:host_config");
    record.back()^=1;
    const auto corrupt_record=record;
    const auto writes_after_corrupt=nvs_double::sets;
    auto corrupt=load_local_host_configuration(settings,initialized,source);
    CHECK(!corrupt.ok && corrupt.error.code=="settings_checksum_failed");
    CHECK(source==HostConfigurationSource::unavailable);
    CHECK(nvs_double::sets==writes_after_corrupt && record==corrupt_record);
    record=Bytes{1,2};
    auto incomplete=load_local_host_configuration(settings,initialized,source);
    CHECK(!incomplete.ok && incomplete.error.code=="settings_record_invalid");
    CHECK(source==HostConfigurationSource::unavailable);
    settings.shutdown();
    nvs_double::records.clear();
    nvs_double::opens=nvs_double::closes=nvs_double::sets=nvs_double::commits=0;
}
void provisioning_only_creates_missing_machine_disabled_configuration(){
    nvs_double::records.clear();
    nvs_double::sets=nvs_double::commits=0;
    Settings settings;
    CHECK(!provision_missing_machine_disabled_configuration(settings,{"settings_unavailable","init failed"}).ok());
    CHECK(nvs_double::sets==0 && nvs_double::records.empty());
    const auto initialized=settings.initialize(); CHECK(initialized.ok());
    CHECK(settings.write("unrelated",Bytes{7,8,9}).ok());
    const auto unrelated=nvs_double::records.at("1:unrelated");
    CHECK(provision_missing_machine_disabled_configuration(settings,initialized).ok());
    CHECK(nvs_double::records.at("1:unrelated")==unrelated);
    auto loaded=load_host_configuration(settings); CHECK(loaded.ok);
    CHECK(!loaded.value.allow_machine && !loaded.value.allow_mutations && !loaded.value.allow_console);
    const auto saved=nvs_double::records; const auto writes=nvs_double::sets;
    CHECK(provision_missing_machine_disabled_configuration(settings,initialized).ok());
    CHECK(nvs_double::records==saved && nvs_double::sets==writes);
    nvs_double::get_blob_error=ESP_FAIL;
    CHECK(!provision_missing_machine_disabled_configuration(settings,initialized).ok());
    CHECK(nvs_double::records==saved && nvs_double::sets==writes);
    nvs_double::get_blob_error=ESP_OK;
    const std::string existing_text="version: 1\nallow_machine: true\n";
    CHECK(settings.write("host_config",Bytes(existing_text.begin(),existing_text.end())).ok());
    const auto existing=nvs_double::records; const auto existing_writes=nvs_double::sets;
    CHECK(provision_missing_machine_disabled_configuration(settings,initialized).ok());
    CHECK(nvs_double::records==existing && nvs_double::sets==existing_writes);
    const std::string future_text="version: 2\n";
    CHECK(settings.write("host_config",Bytes(future_text.begin(),future_text.end())).ok());
    const auto future=nvs_double::records; const auto future_writes=nvs_double::sets;
    CHECK(!provision_missing_machine_disabled_configuration(settings,initialized).ok());
    CHECK(nvs_double::records==future && nvs_double::sets==future_writes);
    nvs_double::records.at("1:host_config")=Bytes{1,2};
    const auto corrupt=nvs_double::records;
    CHECK(!provision_missing_machine_disabled_configuration(settings,initialized).ok());
    CHECK(nvs_double::records==corrupt && nvs_double::sets==future_writes);
    nvs_double::records.erase("1:host_config");
    const auto missing=nvs_double::records;
    nvs_double::get_blob_error=ESP_FAIL;
    CHECK(!provision_missing_machine_disabled_configuration(settings,initialized).ok());
    CHECK(nvs_double::records==missing && nvs_double::sets==future_writes);
    nvs_double::get_blob_error=ESP_OK;
    nvs_double::commit_error=ESP_FAIL;
    CHECK(!provision_missing_machine_disabled_configuration(settings,initialized).ok());
    CHECK(nvs_double::records.at("1:unrelated")==unrelated);
    nvs_double::commit_error=ESP_OK;
    settings.shutdown(); nvs_double::records.clear();
    nvs_double::opens=nvs_double::closes=nvs_double::sets=nvs_double::commits=0;
}
// Persisted parameter fields are editable without reselecting their action.
void gesture_parameters_start_from_the_selected_saved_binding(){
 GestureConfiguration current;GestureAction action;action.kind=GestureAction::Kind::open_screen;action.path="prepare.yaml";
 current.bindings[PressButton::enter][PressGesture::double_click]=action;
 GesturePreferenceEditor editor(false);CHECK(editor.select("enter","double").ok());
 CHECK(editor.action_parameter(current,"path",JsonValue("job.yaml")).ok());
 auto candidate=editor.action_candidate(current);CHECK(candidate.ok);
 CHECK(candidate.value.bindings.at(PressButton::enter).at(PressGesture::double_click).path=="job.yaml");
 CHECK(current.bindings.at(PressButton::enter).at(PressGesture::double_click).path=="prepare.yaml");
}
// A rejected availability check must not change which pending entry belongs to
// this new draft. Only a successfully staged candidate advances that identity.
void favorite_rejected_target_preserves_the_accepted_coalescing_identity(){
 FavoriteConfiguration current;FavoritePreferenceEditor editor;CHECK(editor.add(current).ok());
 CHECK(editor.field("path",JsonValue("prepare.yaml")).ok());
 const auto accepted=editor.candidate(current);CHECK(accepted.ok);CHECK(editor.accept_staged(accepted.value).ok());
 CHECK(editor.field("path",JsonValue("unavailable.yaml")).ok());
 const auto rejected=editor.candidate(accepted.value);CHECK(rejected.ok);
 // Host validation rejects this candidate, so accept_staged is not called.
 CHECK(editor.field("path",JsonValue("corrected.yaml")).ok());
 const auto corrected=editor.candidate(accepted.value);CHECK(corrected.ok);
 CHECK(corrected.value.entries.size()==1&&corrected.value.entries[0].action.path=="corrected.yaml");
 CHECK(editor.accept_staged(corrected.value).ok());
 auto foreign=corrected.value;foreign.entries[0].label="Concurrent entry";
 CHECK(!editor.candidate(foreign).ok);
}
void wifi_panel_record_roundtrips_without_touching_provisioned_credentials(){
 nvs_double::records.clear(); Settings settings; CHECK(settings.initialize().ok());
 const Bytes legacy{9,8,7}; CHECK(settings.write("wifi_station",legacy,true).ok());
 WifiPreferences initial{true,"fixture-ssid","fixture-password"}, restored; Bytes encoded, readback;
 CHECK(encode_wifi_preferences(initial,encoded).ok()); CHECK(settings.write("wifi_panel",encoded,true).ok());
 settings.shutdown(); CHECK(settings.initialize().ok()); CHECK(settings.read("wifi_panel",readback,true).ok());
 CHECK(decode_wifi_preferences(readback,restored).ok()); CHECK(restored.enabled && restored.ssid==initial.ssid && restored.password==initial.password);
 CHECK(settings.read("wifi_station",readback,true).ok()); CHECK(readback==legacy);
 auto &raw=nvs_double::records["2:wifi_panel"]; raw.back()^=1; const auto corrupt=raw;
 CHECK(settings.read("wifi_panel",readback,true).code=="settings_checksum_failed");
 CHECK(settings.write("wifi_panel",encoded,true).code=="settings_checksum_failed"); CHECK(raw==corrupt);
 settings.shutdown(); nvs_double::records.clear(); nvs_double::opens=nvs_double::closes=nvs_double::sets=nvs_double::commits=0;
}
void configured_control_pin_syntax() {
    const auto decode = [](const std::string &yaml) {
        return decode_host_configuration(Bytes(yaml.begin(), yaml.end()));
    };
    const auto legacy = decode("version: 1\n");
    CHECK(legacy.ok && !legacy.value.controls);
    const auto valid = decode("version: 1\ncontrols:\n  scheme: two_button\n  next_pin: \"P1.14!^\"\n  select_pin: \"GPIO6-v\"\n");
    CHECK(valid.ok && !valid.value.controls_error.ok());
    const auto resolved = decode("version: 1\ncontrols:\n  scheme: two_button\n  next_pin: \"P1.14!^\"\n  select_pin: \"GPIO6v\"\n");
    CHECK(resolved.ok && resolved.value.controls_error.ok() && resolved.value.controls);
    const auto &next = resolved.value.controls->pins.at("next_pin");
    CHECK(next.port == 1 && next.number == 14 && next.inverted && next.pull == ControlPull::up);
    const auto &select = resolved.value.controls->pins.at("select_pin");
    CHECK(select.port == -1 && select.number == 6 && !select.inverted && select.pull == ControlPull::down);
}
static void checked_settings_reuse() {
    Settings settings;
    CHECK(settings.initialize().ok());
    const Bytes big(16384, 0x7d);
    CHECK(settings.write("bounded", big).ok());
    const auto sets = nvs_double::sets;
    const auto commits = nvs_double::commits;
    CHECK(settings.write("bounded", big).ok());
    CHECK(nvs_double::sets == sets && nvs_double::commits == commits + 1);
    nvs_double::commit_error = ESP_FAIL;
    CHECK(!settings.write("bounded", big).ok());
    nvs_double::commit_error = ESP_OK;

    const auto reads = nvs_double::blob_reads;
    CHECK(settings.replace_if_equal("bounded", big, {}).ok());
    CHECK(nvs_double::blob_reads == reads + 2);
    CHECK(nvs_double::sets == sets + 1);
    Bytes value{42};
    nvs_double::extra_reported_bytes = 1;
    CHECK(settings.read("bounded", value).code == "settings_record_invalid");
    CHECK(value == Bytes{42});
    CHECK(settings.write("bounded", big).code == "settings_record_invalid");
    nvs_double::extra_reported_bytes = 0;
    CHECK(!settings.write(std::string("bounded\0x", 9), big).ok());
    CHECK(settings.read("bounded", value).ok() && value.empty());
    CHECK(settings.replace_if_equal("absent", {}, big).code == "settings_not_found");
    settings.shutdown();
    nvs_double::records.clear();
    nvs_double::opens = nvs_double::closes = nvs_double::sets = nvs_double::commits = 0;
}

static void warm_reset_roundtrip() {
    namespace warm = smoothie_control::platform::emulated_settings;
    // The test double checks byte coverage. Firmware supplies the ROM CRC function.
    auto checksum = [](const uint8_t* data, uint32_t length) {
        uint32_t sum = 0;
        for (uint32_t i = 0; i < length; ++i) sum += data[i];
        return sum;
    };
    warm::Store source, restored;
    source[1]["a"] = Bytes{0, 0xff};
    source[2]["a"] = Bytes{42};
    warm::Image image{};
    CHECK(warm::save(image, source, checksum));
    CHECK(image.length == 17 && image.magic == 0x53434e31);
    CHECK(warm::load(image, restored, checksum) && restored == source);
    image.data[3] ^= 1;
    CHECK(!warm::load(image, restored, checksum));
    image.data[3] ^= 1;
    std::memset(image.data + 12, 0xff, 4);
    image.crc = checksum(image.data, image.length);
    restored[1]["a"] = Bytes{7};
    CHECK(!warm::load(image, restored, checksum));
    CHECK(restored[1]["a"] == Bytes{7});
    source[2]["a"].resize(sizeof(image.data) - 16);
    CHECK(warm::save(image, source, checksum) && image.length == sizeof(image.data));
    CHECK(warm::load(image, restored, checksum) && restored == source);
    source[2]["a"].push_back(0);
    CHECK(!warm::save(image, source, checksum));
    CHECK(!warm::load(image, restored, checksum));
}

int main(){checked_settings_reuse();warm_reset_roundtrip();configured_control_pin_syntax();wifi_panel_record_roundtrips_without_touching_provisioned_credentials();gesture_editor_offers_attached_buttons_and_explains_repeat_conflicts();gesture_parameters_start_from_the_selected_saved_binding();favorite_rejected_target_preserves_the_accepted_coalescing_identity();favorite_editor_projects_inert_drafts_and_commits_only_matching_save();favorite_editor_preserves_identity_order_and_invalid_drafts();gesture_save_coalesces_and_applies_only_matching_success();gesture_preferences_preserve_and_reopen();typed_gesture_preferences_save_and_validate();device_editor_validates_before_persistence_and_preserves_other_bindings();local_host_configuration_missing_only();provisioning_only_creates_missing_machine_disabled_configuration();Settings settings;CHECK(settings.initialize().ok());CHECK(nvs_double::opens==2);Bytes out;CHECK(settings.read("missing",out).code=="settings_not_found");const Bytes value{0,1,2,255};CHECK(settings.write("config",value).ok());CHECK(settings.read("config",out).ok());CHECK(out==value);CHECK(settings.read("config",out,true).code=="settings_not_found");CHECK(settings.write("config",Bytes{42},true).ok());CHECK(settings.read("config",out,true).ok());CHECK(out==Bytes{42});
    settings.shutdown();CHECK(nvs_double::closes==2);CHECK(settings.initialize().ok());CHECK(settings.read("config",out).ok());CHECK(out==value);
    auto& stored=nvs_double::records["1:config"];auto original=stored;stored.back()^=1;const auto before=nvs_double::sets;CHECK(settings.read("config",out).code=="settings_checksum_failed");CHECK(settings.write("config",Bytes{3}).code=="settings_checksum_failed");CHECK(nvs_double::sets==before);CHECK(stored!=original);
    stored=original;uint32_t future=2;std::memcpy(stored.data(),&future,sizeof(future));auto future_record=stored;CHECK(settings.read("config",out).code=="settings_future_version");CHECK(settings.write("config",Bytes{3}).code=="settings_future_version");CHECK(stored==future_record);CHECK(nvs_double::sets==before);
    stored=Bytes{1,2};CHECK(settings.read("config",out).code=="settings_record_invalid");CHECK(settings.write("config",Bytes{3}).code=="settings_record_invalid");CHECK(nvs_double::sets==before);
    stored=original;nvs_double::commit_error=ESP_FAIL;CHECK(!settings.write("new",value).ok());nvs_double::commit_error=ESP_OK;
    CHECK(settings.write("rollback",Bytes{7}).ok());
    CHECK(!settings.erase_if_equal("rollback",Bytes{8}).ok());
    CHECK(settings.read("rollback",out).ok());CHECK(out==Bytes{7});
    CHECK(settings.erase_if_equal("rollback",Bytes{7}).ok());
    CHECK(settings.read("rollback",out).code=="settings_not_found");
    CHECK(settings.write("rollback",Bytes{7}).ok());
    CHECK(!settings.replace_if_equal("rollback",Bytes{8},Bytes{3}).ok());
    CHECK(settings.read("rollback",out).ok());CHECK(out==Bytes{7});
    CHECK(settings.replace_if_equal("rollback",Bytes{7},Bytes{3}).ok());
    CHECK(settings.read("rollback",out).ok());CHECK(out==Bytes{3});
    auto& rollback_record=nvs_double::records["1:rollback"];rollback_record.back()^=1;
    const auto rollback_corrupt=rollback_record;
    CHECK(settings.erase_if_equal("rollback",Bytes{3}).code=="settings_checksum_failed");
    CHECK(settings.replace_if_equal("rollback",Bytes{3},Bytes{7}).code=="settings_checksum_failed");
    CHECK(rollback_record==rollback_corrupt);
    CHECK(settings.erase_if_equal("missing",Bytes{3}).code=="settings_not_found");
    CHECK(!settings.write("",value).ok());CHECK(!settings.write(std::string(16,'a'),value).ok());CHECK(!settings.write("too_large",Bytes(16385)).ok());
    settings.shutdown();const auto opens=nvs_double::opens;nvs_double::initialization=ESP_FAIL;CHECK(!settings.initialize().ok());CHECK(nvs_double::opens==opens);nvs_double::initialization=ESP_OK;
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_settings\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
