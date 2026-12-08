#pragma once
#include "board.hpp"
#include "sdkconfig.h"
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <functional>
#include <string>
namespace smoothie_control::platform {
enum class FirmwareState {idle,receiving,verifying,staged,activation_requested,reboot_pending,pending_boot_confirmation,confirmed,failed,rollback_detected};
enum class BootHealthMode { full, s3_usb_local_only };
struct BootHealth {
    bool configuration=false,scheduler=false,storage=false,display=false,services=false,recovery_records=false;
    bool local_settings=false,usb_recovery=false,rescue_metadata=false;
    BootHealthMode mode=BootHealthMode::full;
};
// Keep the debug-console report tied to the exact flags used for trial confirmation.
inline std::string format_boot_health(const BootHealth& health) {
    std::string report;
    report.reserve(256);
    const auto append = [&report](const char* name, bool value) {
        if (!report.empty()) report.push_back(' ');
        report += "boot_health_";
        report += name;
        report += value ? "=1" : "=0";
    };
    append("configuration", health.configuration);
    append("scheduler", health.scheduler);
    append("storage", health.storage);
    append("display", health.display);
    append("services", health.services);
    append("recovery_records", health.recovery_records);
    append("local_settings", health.local_settings);
    append("usb_recovery", health.usb_recovery);
    append("rescue_metadata", health.rescue_metadata);
    return report;
}
// The same pure decision gates the private thirty-second acknowledgement and
// the SDK's pending-image confirmation. Full mode retains all six old checks.
inline constexpr bool boot_health_ready(const BootHealth& health) noexcept {
    if (health.mode == BootHealthMode::full)
        return health.configuration && health.scheduler && health.storage &&
               health.display && health.services && health.recovery_records;
#if defined(CONFIG_SC_S3_USB_LOCAL_ONLY) && CONFIG_SC_S3_USB_LOCAL_ONLY
    if (health.mode == BootHealthMode::s3_usb_local_only)
        return health.configuration && health.scheduler && health.display &&
               health.services && health.local_settings && health.usb_recovery &&
               health.rescue_metadata;
#endif
    return false;
}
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
    // Streams the staged (verified, not yet selected) image in 4 KiB chunks, e.g. to find the compiler marker (plan Task 6.7).
    Status read_staged(const std::function<void(const uint8_t*,size_t)>& chunk,const Operation* operation=nullptr) const;
    Status request_reboot(bool authorized,bool all_services_drained);
    Status boot_state();
    Status confirm(const BootHealth&);
    void abort();
    // Called only after the update worker is joined; no borrowed trust remains.
    void shutdown(){abort();trust_=nullptr;}
};
}
