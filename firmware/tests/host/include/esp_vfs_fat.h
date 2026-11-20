#pragma once
#include <esp_err.h>
#include <sdmmc_cmd.h>
struct sdspi_device_config_t;
struct esp_vfs_fat_sdmmc_mount_config_t {bool format_if_mount_failed;int max_files;int allocation_unit_size;};
#ifdef SC_SDMMC_HOST_TEST
#include <driver/sdmmc_host.h>
namespace sdmmc_mount_double {
inline sdmmc_slot_config_t slot{};
inline esp_vfs_fat_sdmmc_mount_config_t config{};
inline esp_err_t result = ESP_OK;
inline unsigned calls = 0;
}
inline esp_err_t esp_vfs_fat_sdmmc_mount(const char*,const sdmmc_host_t*,const sdmmc_slot_config_t* slot,const esp_vfs_fat_sdmmc_mount_config_t* config,sdmmc_card_t** card){
    sdmmc_mount_double::slot=*slot;sdmmc_mount_double::config=*config;++sdmmc_mount_double::calls;
    if(sdmmc_mount_double::result!=ESP_OK)return sdmmc_mount_double::result;
    static sdmmc_card_t value;*card=&value;return ESP_OK;
}
#endif
inline esp_err_t esp_vfs_fat_sdspi_mount(const char*,const sdmmc_host_t*,const sdspi_device_config_t*,const esp_vfs_fat_sdmmc_mount_config_t*,sdmmc_card_t** card){static sdmmc_card_t value;*card=&value;return ESP_OK;}
inline esp_err_t esp_vfs_fat_sdcard_unmount(const char*,sdmmc_card_t*){return ESP_OK;}
inline esp_err_t esp_vfs_fat_info(const char*,uint64_t* total,uint64_t* free){*total=1ULL<<30;*free=1ULL<<29;return ESP_OK;}
