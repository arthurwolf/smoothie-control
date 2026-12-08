#include "sc_platform/firmware_update.hpp"
#include "sdkconfig.h"
#include <cstring>
#include <esp_app_format.h>
#include <esp_image_format.h>
namespace smoothie_control::platform {
Status FirmwareUpdate::fail(Status s) {
    diagnostics_.record("firmware_update", s);
    abort();
    state_ = FirmwareState::failed;
    return s;
}
Status FirmwareUpdate::begin(uint64_t bytes, std::string digest, bool authorized) {
#if !CONFIG_SC_FIRMWARE_RECEIVE
    return Status::failure("firmware_update_disabled", "Firmware reception disabled in configuration");
#endif
    if (!authorized)
        return Status::failure("permission_denied", "Explicit firmware import authorization required");
    if (!trust_)
        return Status::failure("update_trust_unconfigured", "An authenticity and compatibility verifier is required");
    if (!board_.profile().complete)
        return Status::failure("board_profile_incomplete", "Firmware target not established");
    if ((state_ != FirmwareState::idle && state_ != FirmwareState::failed && state_ != FirmwareState::confirmed &&
         state_ != FirmwareState::rollback_detected) ||
        handle_owned_)
        return Status::failure("update_busy", "OTA operation already receiving");
    partition_ = esp_ota_get_next_update_partition(nullptr);
    if (!partition_ || !bytes || bytes > partition_->size ||
        bytes < sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(esp_app_desc_t) ||
        digest.size() != 64)
        return Status::failure("firmware_image_invalid", "Inactive partition, image size or digest invalid");
    const auto *running = esp_ota_get_running_partition();
    if (!running || running->address == partition_->address)
        return Status::failure("firmware_partition_invalid", "Update must target inactive OTA slot");
    expected_ = bytes;
    received_ = 0;
    expected_digest_ = std::move(digest);
    auto s = idf_status(esp_ota_begin(partition_, bytes, &handle_), "OTA begin");
    if (!s.ok())
        return fail(s);
    handle_owned_ = true;
    mbedtls_sha256_init(&hash_);
    hash_owned_ = true;
    if (mbedtls_sha256_starts(&hash_, 0) != 0)
        return fail(Status::failure("hash_failed", "OTA digest initialization"));
    state_ = FirmwareState::receiving;
    return {};
}
Status FirmwareUpdate::write(const uint8_t *bytes, size_t count) {
    if (state_ != FirmwareState::receiving || !handle_owned_ || !bytes || !count || count > 16384 ||
        received_ + count > expected_)
        return Status::failure("firmware_chunk_invalid", "OTA state or chunk bounds");
    // IDF validates chip ID/header while writing and validates the complete image
    // at esp_ota_end; no guessed board revision is taken from network metadata.
    auto s = idf_status(esp_ota_write(handle_, bytes, count), "OTA inactive-slot write");
    if (!s.ok())
        return fail(s);
    if (mbedtls_sha256_update(&hash_, bytes, count) != 0)
        return fail(Status::failure("hash_failed", "OTA digest update"));
    received_ += count;
    return {};
}
Status FirmwareUpdate::finish(const Operation *operation) {
    if (operation && (operation->cancelled() || operation->expired()))
        return fail({"cancelled", "Firmware verification cancelled or expired"});
    if (state_ != FirmwareState::receiving || received_ != expected_)
        return fail(Status::failure("firmware_truncated", "OTA byte count differs"));
    state_ = FirmwareState::verifying;
    uint8_t digest[32]{};
    if (mbedtls_sha256_finish(&hash_, digest) != 0)
        return fail(Status::failure("hash_failed", "OTA digest finish"));
    static const char hex[] = "0123456789abcdef";
    std::string actual;
    for (auto byte : digest) {
        actual += hex[byte >> 4];
        actual += hex[byte & 15];
    }
    if (actual != expected_digest_)
        return fail(Status::failure("firmware_digest_mismatch", "Image integrity check failed"));
    // esp_ota_end consumes the handle on success AND failure.
    const esp_err_t end = esp_ota_end(handle_);
    handle_owned_ = false;
    handle_ = 0;
    auto s = idf_status(end, "OTA image validation");
    if (!s.ok())
        return fail(s);
    esp_app_desc_t descriptor{};
    s = idf_status(esp_ota_get_partition_description(partition_, &descriptor), "OTA image metadata");
    if (!s.ok())
        return fail(s);
    s = trust_->verify(partition_, actual, received_, descriptor);
    if (!s.ok())
        return fail(s);
    staged_descriptor_ = descriptor;
    state_ = FirmwareState::staged;
    return {};
}
Status FirmwareUpdate::read_staged(const std::function<void(const uint8_t *, size_t)> &chunk, const Operation *operation) const {
    if (state_ != FirmwareState::staged || !partition_)
        return Status::failure("firmware_not_staged", "No verified staged image");
    std::array<uint8_t, 4096> buffer;
    for (uint64_t offset = 0; offset < received_;) {
        if (operation && (operation->cancelled() || operation->expired()))
            return Status::failure("cancelled", "Staged image read cancelled or expired");
        const size_t count = std::min<uint64_t>(buffer.size(), received_ - offset);
        auto s = idf_status(esp_partition_read(partition_, offset, buffer.data(), count), "OTA staged read");
        if (!s.ok())
            return s;
        chunk(buffer.data(), count);
        offset += count;
    }
    return {};
}
Status FirmwareUpdate::activate(bool authorized, const Operation *operation) {
#if !CONFIG_SC_FIRMWARE_ACTIVATE
    return Status::failure("firmware_activation_disabled", "Firmware boot selection disabled");
#endif
    if (!authorized || !trust_)
        return Status::failure("permission_denied", "Separate authorized firmware activation required");
    if (state_ != FirmwareState::staged || !partition_ || !staged_descriptor_)
        return Status::failure("firmware_not_staged", "No verified staged image");
    // Read the actual inactive flash bytes again; stream-hash success alone does
    // not establish that stored bytes remain intact at activation time.
    mbedtls_sha256_context stored;
    mbedtls_sha256_init(&stored);
    int hash_status = mbedtls_sha256_starts(&stored, 0);
    std::array<uint8_t, 4096> buffer;
    Status read_status;
    for (uint64_t offset = 0; !hash_status && read_status.ok() && offset < received_;) {
        if (operation && (operation->cancelled() || operation->expired())) {
            read_status = {"cancelled", "Firmware activation readback cancelled or expired"};
            break;
        }
        const size_t count = std::min<uint64_t>(buffer.size(), received_ - offset);
        read_status =
            idf_status(esp_partition_read(partition_, offset, buffer.data(), count), "OTA activation readback");
        if (read_status.ok())
            hash_status = mbedtls_sha256_update(&stored, buffer.data(), count);
        offset += count;
    }
    uint8_t digest[32]{};
    if (!hash_status && read_status.ok())
        hash_status = mbedtls_sha256_finish(&stored, digest);
    mbedtls_sha256_free(&stored);
    if (!read_status.ok())
        return fail(read_status);
    if (hash_status)
        return fail(Status::failure("hash_failed", "OTA activation readback digest"));
    const char *hex = "0123456789abcdef";
    std::string actual;
    for (auto byte : digest) {
        actual += hex[byte >> 4];
        actual += hex[byte & 15];
    }
    if (actual != expected_digest_)
        return fail(Status::failure("firmware_digest_mismatch", "Inactive flash differs from approved image"));
    // Recheck authenticity and compatibility immediately before boot selection.
    auto s = trust_->verify(partition_, expected_digest_, received_, *staged_descriptor_);
    if (!s.ok())
        return fail(s);
    if (operation && (operation->cancelled() || operation->expired()))
        return fail({"cancelled", "Firmware activation retired before boot selection"});
    state_ = FirmwareState::activation_requested;
    s = idf_status(esp_ota_set_boot_partition(partition_), "OTA boot partition");
    if (!s.ok())
        return fail(s);
    state_ = FirmwareState::reboot_pending;
    return {};
}
Status FirmwareUpdate::request_reboot(bool authorized, bool drained) {
    if (state_ != FirmwareState::reboot_pending || !authorized || !drained)
        return Status::failure("reboot_denied", "Separate lifecycle authorization and fully drained services required");
    // Deliberately a lifecycle decision, not esp_restart(): callers must hand off
    // the safe reboot to an explicitly authorized operational phase.
    return {};
}
Status FirmwareUpdate::boot_state() {
#if CONFIG_SC_BOARD_EMULATED
    return {}; // QEMU image has no OTA slots; the partition lookup asserts there.
#endif
    auto *running = esp_ota_get_running_partition();
    if (!running)
        return Status::failure("firmware_partition_invalid", "No running image partition");
    esp_ota_img_states_t status{};
    const auto error = esp_ota_get_state_partition(running, &status);
    if (error == ESP_OK && status == ESP_OTA_IMG_PENDING_VERIFY) {
        state_ = FirmwareState::pending_boot_confirmation;
        return {};
    }
    const auto *invalid = esp_ota_get_last_invalid_partition();
    if (invalid) {
        esp_app_desc_t description{};
        esp_ota_get_partition_description(invalid, &description);
        state_ = FirmwareState::rollback_detected;
        diagnostics_.record(
            "firmware_rollback",
            Status::failure(
                "rollback_detected",
                std::string("Last invalid OTA image: ") +
                    std::string(description.version, strnlen(description.version, sizeof(description.version)))));
    }
    return {};
}
Status FirmwareUpdate::confirm(const BootHealth &health) {
    if (state_ != FirmwareState::pending_boot_confirmation)
        return {};
    if (!boot_health_ready(health))
        return Status::failure("boot_confirmation_pending",
                               "Selected boot-health mode has not met its local prerequisites");
    auto s = idf_status(esp_ota_mark_app_valid_cancel_rollback(), "OTA local-health confirmation");
    if (s.ok())
        state_ = FirmwareState::confirmed;
    return s;
}
void FirmwareUpdate::abort() {
    // Pinned IDF abort frees the entry, or NOT_FOUND proves no entry remains.
    if (handle_owned_) {
        esp_ota_abort(handle_);
        handle_owned_ = false;
        handle_ = 0;
    }
    if (hash_owned_) {
        mbedtls_sha256_free(&hash_);
        hash_owned_ = false;
    }
    if (state_ == FirmwareState::receiving || state_ == FirmwareState::verifying)
        state_ = FirmwareState::failed;
    else if (state_ == FirmwareState::staged) {
        state_ = FirmwareState::idle;
        partition_ = nullptr;
        staged_descriptor_.reset();
    }
    // A boot partition already selected by activate is deliberately preserved;
    // withdrawing that choice is a separate authorized lifecycle operation.
}
} // namespace smoothie_control::platform
