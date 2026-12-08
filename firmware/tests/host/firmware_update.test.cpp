// Execute the actual OTA state machine with real SHA256 and explicit SDK/trust
// doubles. This qualifies route/ownership logic, not flash or signature checks.
#include "sdkconfig.h"
#include "sc_platform/firmware_update.hpp"
#include "sc_platform/storage.hpp"
#include "sc_recovery_policy.h"
#include "sc_platform/system_files.hpp"
#include <mbedtls/sha256.h>
[[maybe_unused]] static std::string module_sha256_hex(const uint8_t* bytes, size_t size) {   // unused when reception is off
    uint8_t digest[32]{};
    mbedtls_sha256(bytes, size, digest, 0);
    static const char* hex = "0123456789abcdef";
    std::string out;
    for (auto b : digest) { out += hex[b >> 4]; out += hex[b & 15]; }
    return out;
}
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <unistd.h>
namespace fs=std::filesystem;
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
void local_policy_and_rescue_metadata(Board& board,Diagnostics& diagnostics){
    (void)board;(void)diagnostics;
    sc_recovery_metadata record{true,true,true,1,0,0};
    CHECK(sc_recovery_metadata_valid(&record));
    record.has_attempts=false;CHECK(!sc_recovery_metadata_valid(&record));record.has_attempts=true;
    record.has_lease=false;CHECK(!sc_recovery_metadata_valid(&record));record.has_lease=true;
    record.has_hold=false;CHECK(!sc_recovery_metadata_valid(&record));record.has_hold=true;
    record.attempts=4;CHECK(!sc_recovery_metadata_valid(&record));record.attempts=1;
    record.lease=2;CHECK(!sc_recovery_metadata_valid(&record));record.lease=0;
    record.hold=2;CHECK(!sc_recovery_metadata_valid(&record));record.hold=0;
    record.hold=1;CHECK(!sc_recovery_metadata_valid(&record));record.hold=0;
    CHECK(!sc_recovery_metadata_valid(nullptr));

    BootHealth local{true,true,false,true,true,false};
    local.mode=BootHealthMode::s3_usb_local_only;
    local.local_settings=true;
    local.usb_recovery=true;
    local.rescue_metadata=true;
    const auto health_report=format_boot_health(local);
    CHECK(health_report.find("boot_health_configuration=1")!=std::string::npos);
    CHECK(health_report.find("boot_health_scheduler=1")!=std::string::npos);
    CHECK(health_report.find("boot_health_storage=0")!=std::string::npos);
    CHECK(health_report.find("boot_health_display=1")!=std::string::npos);
    CHECK(health_report.find("boot_health_services=1")!=std::string::npos);
    CHECK(health_report.find("boot_health_recovery_records=0")!=std::string::npos);
    CHECK(health_report.find("boot_health_local_settings=1")!=std::string::npos);
    CHECK(health_report.find("boot_health_usb_recovery=1")!=std::string::npos);
    CHECK(health_report.find("boot_health_rescue_metadata=1")!=std::string::npos);
    BootHealth full=local;full.mode=BootHealthMode::full;
    CHECK(!boot_health_ready(full)); // Missing SD and recovery records cannot pass full mode.
#if defined(CONFIG_SC_S3_USB_LOCAL_ONLY) && CONFIG_SC_S3_USB_LOCAL_ONLY
    CHECK(boot_health_ready(local));
    ota_double::reset();ota_double::boot=ESP_OTA_IMG_PENDING_VERIFY;
    FirmwareUpdate trial(board,diagnostics);
    CHECK(trial.boot_state().ok());
    CHECK(trial.state()==FirmwareState::pending_boot_confirmation);
    for(unsigned missing=0;missing<7;++missing){
        BootHealth incomplete=local;
        switch(missing){
        case 0:incomplete.configuration=false;break;
        case 1:incomplete.scheduler=false;break;
        case 2:incomplete.display=false;break;
        case 3:incomplete.services=false;break;
        case 4:incomplete.local_settings=false;break;
        case 5:incomplete.usb_recovery=false;break;
        case 6:incomplete.rescue_metadata=false;break;
        }
        CHECK(!boot_health_ready(incomplete));
        CHECK(trial.confirm(incomplete).code=="boot_confirmation_pending");
        CHECK(ota_double::confirmations==0);
    }
    CHECK(trial.confirm(full).code=="boot_confirmation_pending");
    CHECK(ota_double::confirmations==0);
    CHECK(trial.confirm(local).ok());
    CHECK(trial.state()==FirmwareState::confirmed);
    CHECK(ota_double::confirmations==1);
#else
    CHECK(!boot_health_ready(local)); // Mode is unavailable in ordinary builds.
#endif
}
#if CONFIG_SC_FIRMWARE_RECEIVE
// Plan Task 6.7: the screen compiler module the staged image pins is on the SD card before the image is selected.
namespace {
fs::path temp_root(const char* name){auto root=fs::temp_directory_path()/(std::string("sc-system-files-")+name+"-"+std::to_string(::getpid()));fs::remove_all(root);fs::create_directories(root/"data/system");fs::create_directories(root/"update");return root;}
void write_file(const fs::path& path,const Bytes& bytes){std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));}
Bytes read_file(const fs::path& path){std::ifstream in(path,std::ios::binary);return Bytes(std::istreambuf_iterator<char>(in),{});}
// An image whose marker straddles the 4 KiB chunk boundary of read_staged.
Bytes image_with_marker(unsigned abi,const std::string& sha){Bytes out(4096-20,0x11);const std::string marker=std::string(kCompilerMarkerPrefix)+std::to_string(abi)+":"+sha;out.insert(out.end(),marker.begin(),marker.end());out.resize(8000,0x22);return out;}   // within the double's 8 KiB slot
std::optional<CompilerRequirement> scan(FirmwareUpdate& update){CompilerMarkerScanner scanner;CHECK(update.read_staged([&](const uint8_t* b,size_t n){scanner.feed(b,n);}).ok());return scanner.found();}
}
void system_files_installed_before_activation(Board& board,Diagnostics& diagnostics){
    const Bytes module(3000,0x5a);const auto sha=module_sha256_hex(module.data(),module.size());
    const auto saved=image;image=image_with_marker(1,sha);
    ota_double::reset();TrustDouble trust;FirmwareUpdate update(board,diagnostics,&trust);stage(update);
    const auto root=temp_root("install");write_file(root/"update/screen-compiler-v1.wasm",module);
    ContentFiles files(root.string(),"");
    std::vector<std::string> writes;files.subscribe([&](const ChangeEvent& e){if(e.kind==ChangeKind::written){writes.push_back(e.path.relative);CHECK(ota_double::selections==0);CHECK(e.origin==ChangeOrigin::import);}});
    const auto required=scan(update);CHECK(required&&required->abi==1&&required->sha256==sha);
    auto installed=install_system_files(files,*required,smoothie_control::platform::ContentPath{ContentRoot::sd,"update/screen-compiler-v1.wasm"});
    CHECK(installed.ok&&installed.value.installed);CHECK(writes.size()==1&&writes[0]=="data/system/screen-compiler-v1.wasm");
    CHECK(read_file(root/"data/system/screen-compiler-v1.wasm")==module);
    CHECK(update.activate(true).ok());CHECK(ota_double::selections==1);
    // Already present: nothing is written again.
    auto again=install_system_files(files,*required,std::nullopt);CHECK(again.ok&&!again.value.installed);CHECK(writes.size()==1);
    // An image without a marker requires nothing.
    image=saved;ota_double::reset();FirmwareUpdate plain(board,diagnostics,&trust);stage(plain);CHECK(!scan(plain));
    fs::remove_all(root);
}
void digest_mismatch_aborts_before_activation(Board& board,Diagnostics& diagnostics){
    const Bytes module(3000,0x5a),other(3000,0x5b);const auto sha=module_sha256_hex(module.data(),module.size());
    const auto saved=image;image=image_with_marker(1,sha);
    ota_double::reset();TrustDouble trust;FirmwareUpdate update(board,diagnostics,&trust);stage(update);
    const auto root=temp_root("mismatch");write_file(root/"update/screen-compiler-v1.wasm",other);
    ContentFiles files(root.string(),"");
    const auto required=scan(update);CHECK(required.has_value());
    auto refused=install_system_files(files,*required,smoothie_control::platform::ContentPath{ContentRoot::sd,"update/screen-compiler-v1.wasm"});
    CHECK(!refused.ok&&refused.error.code=="system_file_digest_mismatch");CHECK(!fs::exists(root/"data/system/screen-compiler-v1.wasm"));
    auto absent=install_system_files(files,*required,std::nullopt);CHECK(!absent.ok&&absent.error.code=="compiler_missing_in_update");
    auto unreadable=install_system_files(files,*required,smoothie_control::platform::ContentPath{ContentRoot::sd,"update/nothing.wasm"});CHECK(!unreadable.ok&&unreadable.error.code=="compiler_missing_in_update");
    CHECK(ota_double::selections==0);   // the route never reaches activate
    update.abort();image=saved;fs::remove_all(root);
}
void rollback_image_still_finds_its_compiler(Board& board,Diagnostics& diagnostics){
    const Bytes old_module(2000,0x31),new_module(2500,0x32);
    const auto saved=image;image=image_with_marker(2,module_sha256_hex(new_module.data(),new_module.size()));
    ota_double::reset();TrustDouble trust;FirmwareUpdate update(board,diagnostics,&trust);stage(update);
    const auto root=temp_root("rollback");write_file(root/"data/system/screen-compiler-v1.wasm",old_module);write_file(root/"update/screen-compiler-v2.wasm",new_module);
    ContentFiles files(root.string(),"");
    const auto required=scan(update);CHECK(required&&required->abi==2);
    auto installed=install_system_files(files,*required,smoothie_control::platform::ContentPath{ContentRoot::sd,"update/screen-compiler-v2.wasm"});CHECK(installed.ok&&installed.value.installed);
    CHECK(read_file(root/"data/system/screen-compiler-v2.wasm")==new_module);
    CHECK(read_file(root/"data/system/screen-compiler-v1.wasm")==old_module);   // the previous image's compiler stays
    CompilerRequirement previous{1,module_sha256_hex(old_module.data(),old_module.size())};
    auto rollback=install_system_files(files,previous,std::nullopt);CHECK(rollback.ok&&!rollback.value.installed);
    update.abort();image=saved;fs::remove_all(root);
}
#endif
int main(){host_time_us=0;BoardProfile profile;profile.complete=true;Board board(profile);Diagnostics diagnostics;
#if !CONFIG_SC_FIRMWARE_RECEIVE
    FirmwareUpdate disabled(board,diagnostics);CHECK(disabled.begin(image.size(),digest(),true).code=="firmware_update_disabled");CHECK(ota_double::begins==0);
#else
    permission_integrity_and_cleanup(board,diagnostics);rollback_confirmation_requires_all_local_health(board,diagnostics);local_policy_and_rescue_metadata(board,diagnostics);
    system_files_installed_before_activation(board,diagnostics);digest_mismatch_aborts_before_activation(board,diagnostics);rollback_image_still_finds_its_compiler(board,diagnostics);
#endif
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_ota_routes\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
