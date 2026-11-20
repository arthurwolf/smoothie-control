#pragma once
#include "sc_platform/base.hpp"
#include <cstddef>
#include <cstdint>
namespace smoothie_control::platform {
// Emulation only (SC_BOARD_EMULATED): mounts a host directory, served over UART1 (shared with the debug protocol), at mount_path as the SD card.
Status emulated_sd_mount(const char *mount_path);
void emulated_sd_unmount(const char *mount_path);
// The same UART1 carries the debug protocol: debug.cpp reads and writes through these.
bool emulated_link_open();
size_t emulated_link_debug_pending();
int emulated_link_read(uint8_t *bytes, size_t count);
int emulated_link_write(const void *bytes, size_t count);
bool emulated_sd_space(uint64_t &total_bytes, uint64_t &free_bytes);
}
