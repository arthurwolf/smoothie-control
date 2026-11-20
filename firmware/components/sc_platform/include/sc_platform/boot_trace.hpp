#pragma once
#include <cstddef>
#include <cstdint>
namespace smoothie_control::platform {
#ifdef ESP_PLATFORM
void boot_trace_stage(const char* name) noexcept;
void boot_trace_error(const char* name) noexcept;
const char* boot_trace_previous_stage() noexcept; // last stage stored by the previous run
void boot_trace_catalogue_stage(const char* stage, unsigned candidate, uint32_t identity=0) noexcept;
const char* boot_trace_previous_catalogue() noexcept;
void boot_trace_selection_stage(const char* stage) noexcept;
const char* boot_trace_previous_selection() noexcept;
bool boot_trace_catalogue_write_failed() noexcept;
void boot_trace_allocation_failed(size_t bytes,uint32_t caps) noexcept;
#else
inline void boot_trace_stage(const char*) noexcept {}
inline void boot_trace_error(const char*) noexcept {}
inline const char* boot_trace_previous_stage() noexcept { return ""; }
inline void boot_trace_catalogue_stage(const char*,unsigned,uint32_t=0) noexcept {}
inline const char* boot_trace_previous_catalogue() noexcept { return ""; }
inline void boot_trace_selection_stage(const char*) noexcept {}
inline const char* boot_trace_previous_selection() noexcept { return ""; }
inline bool boot_trace_catalogue_write_failed() noexcept { return false; }
inline void boot_trace_allocation_failed(size_t,uint32_t) noexcept {}
#endif
}
