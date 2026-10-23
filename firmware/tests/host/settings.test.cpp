// Actual settings codec/recovery policy; NVS persistence is an explicit double.
#include "sc_platform/storage.hpp"
#include "sc_platform/gesture_preferences.hpp"
#include "sc_platform/demo_validation.hpp"
#include <mbedtls/sha256.h>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {
std::string sha256_hex(const uint8_t* bytes,size_t count){uint8_t digest[32];if(mbedtls_sha256(bytes,count,digest,0))return {};std::string out;const char* hex="0123456789abcdef";for(auto byte:digest){out+=hex[byte>>4];out+=hex[byte&15];}return out;}
}
void validation_cache_identity_and_corruption(){
    Settings settings;CHECK(settings.initialize().ok());const Bytes executable(32,42);
    DemoValidationCache cache(settings,"builtin-1",std::string(64,'a'),executable);
    CHECK(!cache.valid());CHECK(cache.remember().ok());CHECK(cache.valid());
    DemoValidationCache changed_code(settings,"builtin-1",std::string(64,'a'),Bytes(32,43));CHECK(!changed_code.valid());
    DemoValidationCache changed_content(settings,"builtin-1",std::string(64,'b'),executable);CHECK(!changed_content.valid());
    DemoValidationCache invalid(settings,"builtin-1",std::string(64,'a'),Bytes(32,0));CHECK(!invalid.valid());CHECK(!invalid.remember().ok());
    auto& record=nvs_double::records["1:demo_validated"];const auto original=record;
    record.back()^=1;CHECK(!cache.valid());record=original;CHECK(cache.valid());
    settings.shutdown();Settings reopened;CHECK(reopened.initialize().ok());DemoValidationCache persisted(reopened,"builtin-1",std::string(64,'a'),executable);CHECK(persisted.valid());reopened.shutdown();
    nvs_double::records.clear();nvs_double::opens=nvs_double::closes=nvs_double::sets=nvs_double::commits=0;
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
int main(){validation_cache_identity_and_corruption();gesture_preferences_preserve_and_reopen();Settings settings;CHECK(settings.initialize().ok());CHECK(nvs_double::opens==2);Bytes out;CHECK(settings.read("missing",out).code=="settings_not_found");const Bytes value{0,1,2,255};CHECK(settings.write("config",value).ok());CHECK(settings.read("config",out).ok());CHECK(out==value);CHECK(settings.read("config",out,true).code=="settings_not_found");CHECK(settings.write("config",Bytes{42},true).ok());CHECK(settings.read("config",out,true).ok());CHECK(out==Bytes{42});
    settings.shutdown();CHECK(nvs_double::closes==2);CHECK(settings.initialize().ok());CHECK(settings.read("config",out).ok());CHECK(out==value);
    auto& stored=nvs_double::records["1:config"];auto original=stored;stored.back()^=1;const auto before=nvs_double::sets;CHECK(settings.read("config",out).code=="settings_checksum_failed");CHECK(settings.write("config",Bytes{3}).code=="settings_checksum_failed");CHECK(nvs_double::sets==before);CHECK(stored!=original);
    stored=original;uint32_t future=2;std::memcpy(stored.data(),&future,sizeof(future));auto future_record=stored;CHECK(settings.read("config",out).code=="settings_future_version");CHECK(settings.write("config",Bytes{3}).code=="settings_future_version");CHECK(stored==future_record);CHECK(nvs_double::sets==before);
    stored=Bytes{1,2};CHECK(settings.read("config",out).code=="settings_record_invalid");CHECK(settings.write("config",Bytes{3}).code=="settings_record_invalid");CHECK(nvs_double::sets==before);
    stored=original;nvs_double::commit_error=ESP_FAIL;CHECK(!settings.write("new",value).ok());nvs_double::commit_error=ESP_OK;
    CHECK(!settings.write("",value).ok());CHECK(!settings.write(std::string(16,'a'),value).ok());CHECK(!settings.write("too_large",Bytes(16385)).ok());
    settings.shutdown();const auto opens=nvs_double::opens;nvs_double::initialization=ESP_FAIL;CHECK(!settings.initialize().ok());CHECK(nvs_double::opens==opens);nvs_double::initialization=ESP_OK;
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_settings\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
