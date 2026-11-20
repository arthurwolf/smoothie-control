#pragma once
// The interface flash partition ("interface", FAT over wear levelling) mounted at /flash for ContentFiles.
// Mounted only on boards with the composite USB device, where MTP exposes it; an existing filesystem is never
// reformatted (only a completely erased partition is formatted, blank). Content reads and writes go through
// ContentFiles (make_content_files); this module owns only mount, unmount and volume facts.
#include "storage.hpp"
namespace smoothie_control::platform {
Status interface_flash_mount(Volume& volume);
// Refuses with storage_busy while a ContentFiles write session is open.
Status interface_flash_unmount(Volume& volume);
// "flash=mounted" / "flash=absent reason=..." for the debug console `storage` reply.
std::string interface_flash_info();
// Total and free bytes of a mounted root (SD or interface flash), under the volume lock.
Status content_root_space(Volume& volume, ContentRoot root, uint64_t& total, uint64_t& free);
}
