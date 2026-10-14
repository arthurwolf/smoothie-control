// Execute the actual OTA state machine with real SHA256 and explicit SDK/trust
// doubles. This qualifies route/ownership logic, not flash or signature checks.
#include "sdkconfig.h"
#include "sc_platform/firmware_update.hpp"
#include "sc_platform/storage.hpp"
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {Status Board::shutdown(){return {};}}
struct TrustDouble:FirmwareTrust {unsigned checks=0;Status result;Status verify(const esp_partition_t*,const std::string&,uint64_t,const esp_app_desc_t&)override{++checks;return result;}};
static Bytes image(512,0x42);
static std::string digest(){uint8_t out[32];CHECK(mbedtls_sha256(image.data(),image.size(),out,0)==0);const char* hex="0123456789abcdef";std::string text;for(auto b:out){text+=hex[b>>4];text+=hex[b&15];}return text;}
static void stage(FirmwareUpdate& update){CHECK(update.begin(image.size(),digest(),true).ok());CHECK(update.write(image.data(),image.size()).ok());CHECK(update.finish().ok());CHECK(update.state()==FirmwareState::staged);}
void permission_integrity_and_cleanup(Board& board,Diagnostics& diagnostics){
    ota_double::reset();TrustDouble trust;FirmwareUpdate update(board,diagnostics,&trust);
    CHECK(update.begin(image.size(),digest(),false).code=="permission_denied");CHECK(ota_double::begins==0);
    FirmwareUpdate untrusted(board,diagnostics);CHECK(untrusted.begin(image.size(),digest(),true).code=="update_trust_unconfigured");
    CHECK(update.begin(image.size(),std::string(64,'0'),true).ok());CHECK(update.begin(image.size(),digest(),true).code=="update_busy");
    CHECK(update.write(image.data(),image.size()).ok());CHECK(update.finish().code=="firmware_digest_mismatch");CHECK(ota_double::aborts==1);CHECK(!ota_double::handle);CHECK(ota_double::ends==0);CHECK(ota_double::selections==0);
    ota_double::end_error=ESP_FAIL;CHECK(update.begin(image.size(),digest(),true).ok());CHECK(update.write(image.data(),image.size()).ok());CHECK(!update.finish().ok());CHECK(ota_double::ends==1);CHECK(ota_double::aborts==1);CHECK(!ota_double::handle);ota_double::end_error=ESP_OK;
    CHECK(update.begin(image.size(),digest(),true).ok());CHECK(update.write(image.data(),100).ok());CHECK(update.finish().code=="firmware_truncated");CHECK(ota_double::aborts==2);
    ota_double::write_error=ESP_FAIL;CHECK(update.begin(image.size(),digest(),true).ok());CHECK(!update.write(image.data(),1).ok());CHECK(ota_double::aborts==3);CHECK(!ota_double::handle);ota_double::write_error=ESP_OK;
    stage(update);CHECK(trust.checks==1);CHECK(update.activate(false).code=="permission_denied");CHECK(ota_double::selections==0);
    ota_double::flash[0]^=1;CHECK(update.activate(true).code=="firmware_digest_mismatch");CHECK(ota_double::selections==0);CHECK(update.state()==FirmwareState::failed);
    stage(update);trust.result={"firmware_incompatible","test rejection at activation"};CHECK(update.activate(true).code=="firmware_incompatible");CHECK(ota_double::selections==0);
    trust.result={};stage(update);Operation cancelled({3,1},1000);cancelled.cancel();CHECK(update.activate(true,&cancelled).code=="cancelled");CHECK(ota_double::selections==0);
    stage(update);CHECK(update.activate(true).ok());CHECK(update.state()==FirmwareState::reboot_pending);CHECK(ota_double::selections==1);CHECK(update.request_reboot(false,true).code=="reboot_denied");CHECK(update.request_reboot(true,false).code=="reboot_denied");CHECK(update.request_reboot(true,true).ok());update.abort();CHECK(update.state()==FirmwareState::reboot_pending);
}
void rollback_confirmation_requires_all_local_health(Board& board,Diagnostics& diagnostics){
    ota_double::reset();ota_double::boot=ESP_OTA_IMG_PENDING_VERIFY;FirmwareUpdate boot(board,diagnostics);CHECK(boot.boot_state().ok());CHECK(boot.state()==FirmwareState::pending_boot_confirmation);
    BootHealth health{true,true,true,true,true,true};
    for(unsigned missing=0;missing<6;++missing){BootHealth incomplete=health;switch(missing){case 0:incomplete.configuration=false;break;case 1:incomplete.scheduler=false;break;case 2:incomplete.storage=false;break;case 3:incomplete.display=false;break;case 4:incomplete.services=false;break;case 5:incomplete.recovery_records=false;break;}CHECK(boot.confirm(incomplete).code=="boot_confirmation_pending");CHECK(ota_double::confirmations==0);}
    ota_double::confirm_error=ESP_FAIL;CHECK(!boot.confirm(health).ok());CHECK(boot.state()==FirmwareState::pending_boot_confirmation);ota_double::confirm_error=ESP_OK;CHECK(boot.confirm(health).ok());CHECK(boot.state()==FirmwareState::confirmed);CHECK(boot.confirm(health).ok());CHECK(ota_double::confirmations==2);
    ota_double::boot=ESP_OTA_IMG_VALID;ota_double::invalid=true;FirmwareUpdate rollback(board,diagnostics);CHECK(rollback.boot_state().ok());CHECK(rollback.state()==FirmwareState::rollback_detected);CHECK(diagnostics.snapshot().back().code=="rollback_detected");
}
int main(){host_time_us=0;BoardProfile profile;profile.complete=true;Board board(profile);Diagnostics diagnostics;
#if !CONFIG_SC_FIRMWARE_RECEIVE
    FirmwareUpdate disabled(board,diagnostics);CHECK(disabled.begin(image.size(),digest(),true).code=="firmware_update_disabled");CHECK(ota_double::begins==0);
#else
    permission_integrity_and_cleanup(board,diagnostics);rollback_confirmation_requires_all_local_health(board,diagnostics);
#endif
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_ota_routes\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
