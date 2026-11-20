#pragma once
// Simulated partition and FAT-over-wear-levelling drivers for the interface flash mount (interface_flash.cpp).
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
inline constexpr int ESP_PARTITION_TYPE_DATA = 1, ESP_PARTITION_SUBTYPE_DATA_FAT = 2;
using wl_handle_t = int;
inline constexpr int WL_INVALID_HANDLE = -1;
struct esp_partition_t { size_t size = 8192; };
struct esp_vfs_fat_mount_config_t { int max_files = 0; size_t allocation_unit_size = 0; bool format_if_mount_failed = false; };
namespace fake_flash {
inline std::array<uint8_t, 8192> partition{};
inline bool present = true, format_required = false;
inline int mount_error = 0;
inline std::vector<bool> format_attempts;
inline unsigned formats = 0, queries = 0, reads = 0, unmounts = 0;
}
inline const esp_partition_t* esp_partition_find_first(int, int, const char*) {
    ++fake_flash::queries;
    static esp_partition_t p;
    return fake_flash::present ? &p : nullptr;
}
inline int esp_partition_read(const esp_partition_t*, size_t at, void* out, size_t n) {
    ++fake_flash::reads;
    std::memcpy(out, fake_flash::partition.data() + at, n);
    return 0;
}
inline int esp_vfs_fat_spiflash_mount_rw_wl(const char*, const char*, esp_vfs_fat_mount_config_t* config, wl_handle_t* out) {
    fake_flash::format_attempts.push_back(config->format_if_mount_failed);
    if (fake_flash::mount_error) return fake_flash::mount_error;
    if (fake_flash::format_required && !config->format_if_mount_failed) return 37;
    if (config->format_if_mount_failed) {
        ++fake_flash::formats;
        fake_flash::partition.fill(0);
    }
    *out = 1;
    return 0;
}
inline int esp_vfs_fat_spiflash_unmount_rw_wl(const char*, wl_handle_t) {
    ++fake_flash::unmounts;
    return 0;
}
