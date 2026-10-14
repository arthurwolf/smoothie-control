// Actual settings codec/recovery policy; NVS persistence is an explicit double.
#include "sc_platform/storage.hpp"
#include <mbedtls/sha256.h>
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {
std::string sha256_hex(const uint8_t* bytes,size_t count){uint8_t digest[32];if(mbedtls_sha256(bytes,count,digest,0))return {};std::string out;const char* hex="0123456789abcdef";for(auto byte:digest){out+=hex[byte>>4];out+=hex[byte&15];}return out;}
}
int main(){Settings settings;CHECK(settings.initialize().ok());CHECK(nvs_double::opens==2);Bytes out;CHECK(settings.read("missing",out).code=="settings_not_found");const Bytes value{0,1,2,255};CHECK(settings.write("config",value).ok());CHECK(settings.read("config",out).ok());CHECK(out==value);CHECK(settings.read("config",out,true).code=="settings_not_found");CHECK(settings.write("config",Bytes{42},true).ok());CHECK(settings.read("config",out,true).ok());CHECK(out==Bytes{42});
    settings.shutdown();CHECK(nvs_double::closes==2);CHECK(settings.initialize().ok());CHECK(settings.read("config",out).ok());CHECK(out==value);
    auto& stored=nvs_double::records["1:config"];auto original=stored;stored.back()^=1;const auto before=nvs_double::sets;CHECK(settings.read("config",out).code=="settings_checksum_failed");CHECK(settings.write("config",Bytes{3}).code=="settings_checksum_failed");CHECK(nvs_double::sets==before);CHECK(stored!=original);
    stored=original;uint32_t future=2;std::memcpy(stored.data(),&future,sizeof(future));auto future_record=stored;CHECK(settings.read("config",out).code=="settings_future_version");CHECK(settings.write("config",Bytes{3}).code=="settings_future_version");CHECK(stored==future_record);CHECK(nvs_double::sets==before);
    stored=Bytes{1,2};CHECK(settings.read("config",out).code=="settings_record_invalid");CHECK(settings.write("config",Bytes{3}).code=="settings_record_invalid");CHECK(nvs_double::sets==before);
    stored=original;nvs_double::commit_error=ESP_FAIL;CHECK(!settings.write("new",value).ok());nvs_double::commit_error=ESP_OK;
    CHECK(!settings.write("",value).ok());CHECK(!settings.write(std::string(16,'a'),value).ok());CHECK(!settings.write("too_large",Bytes(16385)).ok());
    settings.shutdown();const auto opens=nvs_double::opens;nvs_double::initialization=ESP_FAIL;CHECK(!settings.initialize().ok());CHECK(nvs_double::opens==opens);nvs_double::initialization=ESP_OK;
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_settings\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
