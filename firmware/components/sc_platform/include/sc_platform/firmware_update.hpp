#pragma once
#include "board.hpp"
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
namespace smoothie_control::platform {
enum class FirmwareState {idle,receiving,verifying,staged,activation_requested,reboot_pending,pending_boot_confirmation,confirmed,failed,rollback_detected};
struct BootHealth {bool configuration=false,scheduler=false,storage=false,display=false,services=false,recovery_records=false;};
class FirmwareTrust {
public:
    virtual ~FirmwareTrust()=default;
    // Must establish publisher authenticity and settings/content compatibility,
    // not merely compare this image's self-reported version or checksum.
    virtual Status verify(const esp_partition_t*,const std::string& digest,uint64_t image_bytes,const esp_app_desc_t&)=0;
};
class FirmwareUpdate {
    Board& board_;Diagnostics& diagnostics_;FirmwareTrust* trust_;
    std::atomic<FirmwareState> state_{FirmwareState::idle};
    const esp_partition_t* partition_=nullptr;esp_ota_handle_t handle_=0;
    bool handle_owned_=false,hash_owned_=false;
    uint64_t expected_=0,received_=0;std::string expected_digest_;
    mbedtls_sha256_context hash_{};
    std::optional<esp_app_desc_t> staged_descriptor_;
    Status fail(Status);
public:
    FirmwareUpdate(Board& b,Diagnostics& d,FirmwareTrust* trust=nullptr):board_(b),diagnostics_(d),trust_(trust){}
    ~FirmwareUpdate(){shutdown();}
    void trust(FirmwareTrust* trust){if(state_==FirmwareState::idle||state_==FirmwareState::failed||state_==FirmwareState::confirmed||state_==FirmwareState::rollback_detected)trust_=trust;}
    FirmwareState state()const{return state_.load();}
    Status begin(uint64_t bytes,std::string digest,bool authorized);
    Status write(const uint8_t*,size_t);
    Status finish(const Operation* operation=nullptr);
    Status activate(bool authorized,const Operation* operation=nullptr);
    Status request_reboot(bool authorized,bool all_services_drained);
    Status boot_state();
    Status confirm(const BootHealth&);
    void abort();
    // Called only after the update worker is joined; no borrowed trust remains.
    void shutdown(){abort();trust_=nullptr;}
};
}
