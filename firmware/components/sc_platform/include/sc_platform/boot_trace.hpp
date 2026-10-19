#pragma once
#include <cstddef>
#include <cstdint>
namespace smoothie_control::platform {
#ifdef ESP_PLATFORM
void boot_trace_stage(const char* name) noexcept;
void boot_trace_error(const char* name) noexcept;
void boot_trace_allocation_failed(size_t bytes,uint32_t caps) noexcept;
#else
inline void boot_trace_stage(const char*) noexcept {}
inline void boot_trace_error(const char*) noexcept {}
inline void boot_trace_allocation_failed(size_t,uint32_t) noexcept {}
#endif
}
