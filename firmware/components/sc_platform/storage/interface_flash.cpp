// Interface flash mount (formerly part of the USB mass-storage module, plan Task 7.4).
#include "sc_platform/interface_flash.hpp"
#include "sc_platform/interface_flash_mount_policy.hpp"
#include "sc_platform/content_files.hpp"
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#include <esp_partition.h>
#include <esp_vfs_fat.h>
#include <wear_levelling.h>
namespace smoothie_control::platform {
namespace {
std::mutex guard;
wl_handle_t flash = WL_INVALID_HANDLE;
const char* reason = "not_initialized";
Status failure(const char* why, const char* message) {
    reason = why;
    return {"interface_flash_unavailable", message};
}
bool erased(const esp_partition_t* p) {
    return interface_flash_mount_policy::partition_is_erased(
        p->size, [p](size_t offset, uint8_t* bytes, size_t count) { return esp_partition_read(p, offset, bytes, count) == ESP_OK; });
}
bool erased_prefix(const esp_partition_t* p) {
    uint8_t bytes[512];
    if (p->size < sizeof(bytes) || esp_partition_read(p, 0, bytes, sizeof(bytes)) != ESP_OK) return false;
    for (auto b : bytes)
        if (b != 0xff) return false;
    return true;
}
} // namespace

Status interface_flash_mount(Volume& volume) {
    std::lock_guard<std::mutex> storage_lock(volume.mutex_);
    std::lock_guard<std::mutex> lock(guard);
    if (flash != WL_INVALID_HANDLE) return {};
#if CONFIG_SC_DIAG_USB_SD_ONLY
    // Wear-levelling initialization can write metadata even when FAT formatting is disabled. The diagnostic must not
    // open the flash backend at all.
    return failure("disabled_by_diagnostic", "Interface flash disabled by SD-only diagnostic policy");
#endif
    const auto* partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_FAT, "interface");
    if (!partition) return failure("partition_missing", "Interface FAT partition missing");
    esp_vfs_fat_mount_config_t config{};
    config.max_files = 12;
    config.allocation_unit_size = 4096;
    const auto mounted = interface_flash_mount_policy::mount_existing_or_format_pristine(
        ESP_OK, [&] { return erased_prefix(partition); }, [&] { return erased(partition); },
        [&](bool format_if_mount_failed) {
            config.format_if_mount_failed = format_if_mount_failed;
            return esp_vfs_fat_spiflash_mount_rw_wl("/flash", "interface", &config, &flash);
        });
    if (mounted.result != ESP_OK) {
        reason = "mount_failed";
        return idf_status(mounted.result, "Interface FAT mount (existing data never autoformatted)");
    }
    // A freshly formatted volume stays empty: the host fills it over MTP; the default theme has an embedded copy.
    volume.flash_mounted_ = true;
    reason = mounted.freshly_formatted ? "formatted_blank" : "mounted";
    return {};
}

Status interface_flash_unmount(Volume& volume) {
    if (volume.busy_probe_ && volume.busy_probe_()) return {"storage_busy", "Content write session open"};
    std::lock_guard<std::mutex> storage_lock(volume.mutex_);
    std::lock_guard<std::mutex> lock(guard);
    if (flash == WL_INVALID_HANDLE) return {};
    auto result = idf_status(esp_vfs_fat_spiflash_unmount_rw_wl("/flash", flash), "Interface FAT shutdown");
    if (!result.ok()) return result;
    flash = WL_INVALID_HANDLE;
    volume.flash_mounted_ = false;
    reason = "unmounted";
    return {};
}

std::string interface_flash_info() {
    std::lock_guard<std::mutex> lock(guard);
    return flash != WL_INVALID_HANDLE ? std::string("flash=mounted") : std::string("flash=absent flash_reason=") + reason;
}

Status content_root_space(Volume& volume, ContentRoot root, uint64_t& total, uint64_t& free) {
    total = free = 0;
    const auto query = [&](const std::string& path) -> Status {
        return idf_status(esp_vfs_fat_info(path.c_str(), &total, &free), "FAT space query");
    };
    if (root == ContentRoot::sd) return volume.with_root(false, query);
    if (root == ContentRoot::flash) return volume.with_flash_root(false, query);
    return {"content_root_unavailable", "No space for builtin content"};
}
} // namespace smoothie_control::platform
