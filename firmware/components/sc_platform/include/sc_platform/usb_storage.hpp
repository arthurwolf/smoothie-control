#pragma once
#include "storage.hpp"
namespace smoothie_control::platform {
// LUN 0 is /sd; LUN 1 is /flash. Both start owned by the application.
// Claiming for the host fails while any application content handle is pinned.
Status usb_storage_initialize(RevisionStore& store);
bool usb_storage_ready(uint8_t lun);
void usb_storage_capacity(uint8_t lun,uint32_t& blocks,uint16_t& block_size);
int32_t usb_storage_read(uint8_t lun,uint32_t lba,uint32_t offset,void* buffer,uint32_t bytes);
int32_t usb_storage_write(uint8_t lun,uint32_t lba,uint32_t offset,const uint8_t* buffer,uint32_t bytes);
bool usb_storage_writable(uint8_t lun);
bool usb_storage_eject(uint8_t lun,bool load);
Status usb_storage_claim(uint8_t lun,bool host);
std::string usb_storage_info();
// Failure retains storage handles for retry; callers must not detach the store.
Status usb_storage_shutdown();
// Application fallback remains embedded while /flash is host-owned/unavailable.
inline constexpr const char* usb_flash_revision="interface-flash";
Status usb_storage_flash_read(const std::string& path,size_t limit,std::vector<uint8_t>& out);
Status usb_storage_flash_index(size_t max_files,std::vector<std::string>& paths);
}
