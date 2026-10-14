#pragma once
#include "firmware_update.hpp"
namespace smoothie_control::platform {
struct FirmwareApproval {
    std::string board_profile,project_name,version,image_digest;
    uint64_t image_bytes=0;
    uint32_t settings_version=1,content_contract_version=1;
    Bytes signature;
};
class SignedFirmwareTrust final:public FirmwareTrust {
    std::string publisher_public_key_;
    std::optional<FirmwareApproval> approval_;
public:
    // Key provenance belongs to trusted provisioning, never the downloaded
    // image/manifest. The key stays out of SD packages and guest capabilities.
    explicit SignedFirmwareTrust(std::string provisioned_pem):publisher_public_key_(std::move(provisioned_pem)){}
    Status approve(FirmwareApproval,const BoardProfile&);
    Status verify(const esp_partition_t*,const std::string&,uint64_t,const esp_app_desc_t&)override;
    void clear(){approval_.reset();}
};
}
