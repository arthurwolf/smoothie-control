#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "sc_platform/usb_storage.hpp"
using BYTE=unsigned char;using DWORD=unsigned long;using FRESULT=int;
struct FATFS{};
inline constexpr int FR_OK=0, ESP_OK=0, ESP_PARTITION_TYPE_DATA=1, ESP_PARTITION_SUBTYPE_DATA_FAT=2;
using wl_handle_t=int;
inline constexpr int WL_INVALID_HANDLE=-1;
struct esp_partition_t {size_t size=8192;};
struct esp_vfs_fat_mount_config_t {int max_files=0;size_t allocation_unit_size=0;bool format_if_mount_failed=false;};
namespace fake_disk {
inline std::array<uint8_t,8192> sd{},flash{};
inline unsigned sd_writes=0,sd_reads=0;
inline bool mount_fails=false;
inline bool sd_free_space_fails=false;
inline BYTE sd_drive=0;
inline bool flash_partition_present=true,flash_format_required=false;
inline int flash_mount_error=ESP_OK;
inline std::vector<bool> flash_format_attempts;
inline unsigned flash_formats=0;
inline unsigned flash_partition_queries=0,flash_partition_reads=0;
}
inline const esp_partition_t* esp_partition_find_first(int,int,const char*){++fake_disk::flash_partition_queries;static esp_partition_t p;return fake_disk::flash_partition_present?&p:nullptr;}
inline int esp_partition_read(const esp_partition_t*,size_t at,void* out,size_t n){++fake_disk::flash_partition_reads;std::memcpy(out,fake_disk::flash.data()+at,n);return ESP_OK;}
inline int esp_vfs_fat_spiflash_mount_rw_wl(const char*,const char*,esp_vfs_fat_mount_config_t* config,wl_handle_t* out){fake_disk::flash_format_attempts.push_back(config->format_if_mount_failed);if(fake_disk::flash_mount_error)return fake_disk::flash_mount_error;if(fake_disk::flash_format_required&&!config->format_if_mount_failed)return 37;if(config->format_if_mount_failed){++fake_disk::flash_formats;fake_disk::flash.fill(0);}*out=1;return ESP_OK;}
inline int esp_vfs_fat_spiflash_unmount_rw_wl(const char*,wl_handle_t){return ESP_OK;}
inline BYTE ff_diskio_get_pdrv_card(sdmmc_card_t*){return fake_disk::sd_drive;}
inline BYTE ff_diskio_get_pdrv_wl(wl_handle_t){return 1;}
inline int f_getfree(const char* drive,DWORD* free,FATFS** fs){static FATFS f;if(drive[0]=='0' && fake_disk::sd_free_space_fails)return 1;*free=1;*fs=&f;return FR_OK;}
inline int f_mount(FATFS*,const char*,int){return fake_disk::mount_fails?1:FR_OK;}
inline size_t wl_size(wl_handle_t){return fake_disk::flash.size();}
inline size_t wl_sector_size(wl_handle_t){return 512;}
inline int sdmmc_read_sectors(sdmmc_card_t*,void* out,size_t sector,size_t count){++fake_disk::sd_reads;std::memcpy(out,fake_disk::sd.data()+sector*512,count*512);return ESP_OK;}
inline int sdmmc_write_sectors(sdmmc_card_t*,const void* in,size_t sector,size_t count){++fake_disk::sd_writes;std::memcpy(fake_disk::sd.data()+sector*512,in,count*512);return ESP_OK;}
inline int wl_read(wl_handle_t,size_t at,void* out,size_t n){std::memcpy(out,fake_disk::flash.data()+at,n);return ESP_OK;}
inline int wl_write(wl_handle_t,size_t at,const void* in,size_t n){std::memcpy(fake_disk::flash.data()+at,in,n);return ESP_OK;}
inline int wl_erase_range(wl_handle_t,size_t at,size_t n){std::memset(fake_disk::flash.data()+at,0xff,n);return ESP_OK;}
