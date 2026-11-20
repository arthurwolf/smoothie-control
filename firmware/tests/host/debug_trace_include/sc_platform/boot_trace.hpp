#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
namespace smoothie_control::platform {
extern std::string host_boot_trace_error;
inline void boot_trace_stage(const char*) noexcept {}
inline void boot_trace_error(const char* value) noexcept { host_boot_trace_error = value; }
inline const char* boot_trace_previous_stage() noexcept { return ""; }
inline void boot_trace_catalogue_stage(const char*, unsigned, uint32_t = 0) noexcept {}
inline const char* boot_trace_previous_catalogue() noexcept { return ""; }
inline bool boot_trace_catalogue_write_failed() noexcept { return false; }
inline void boot_trace_allocation_failed(size_t, uint32_t) noexcept {}
}
