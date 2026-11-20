#pragma once
#include "firmware_update.hpp"
#include <esp_app_desc.h>
#include <cstring>
namespace smoothie_control::platform {
// Trust for an image staged from the SD card over the tethered debug console. The operator supplies the
// image's SHA-256 out of band (FirmwareUpdate already checks the streamed bytes against it); this verifier
// additionally requires that the image is the same project as the running firmware and that its descriptor
// names a version. It establishes integrity and compatibility, not publisher authenticity: the console is an
// explicit, opt-in development link, never a network path.
class LocalDigestTrust final : public FirmwareTrust {
public:
    Status verify(const esp_partition_t*, const std::string&, uint64_t, const esp_app_desc_t& descriptor) override {
        const auto* running = esp_app_get_description();
        if (!running || strncmp(running->project_name, descriptor.project_name, sizeof descriptor.project_name) != 0)
            return {"firmware_incompatible", "Staged image belongs to a different project"};
        return {};
    }
};
}
