#pragma once
// Capability mask for large, non-DMA allocations. Boards with PSRAM put them there; the ESP32-C6 has none, and a
// MALLOC_CAP_SPIRAM request on it would fail and trip the global allocation-failure boundary, so it asks for ordinary
// internal 8-bit memory instead (sizes are trimmed through Kconfig on that board).
#include <esp_heap_caps.h>
#if __has_include(<soc/soc_caps.h>)
#include <soc/soc_caps.h>
// Chips without PSRAM do not define SOC_SPIRAM_SUPPORTED at all (ESP32-C6).
#if defined(SOC_SPIRAM_SUPPORTED) && SOC_SPIRAM_SUPPORTED
#define SC_HAS_BULK_MEMORY 1
#else
#define SC_HAS_BULK_MEMORY 0
#endif
#else
#define SC_HAS_BULK_MEMORY 1  // host test stubs
#endif
namespace smoothie_control::platform {
#if SC_HAS_BULK_MEMORY
inline constexpr unsigned kBulkCaps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
inline constexpr bool kHasBulkMemory = true;
#else
inline constexpr unsigned kBulkCaps = MALLOC_CAP_8BIT;
inline constexpr bool kHasBulkMemory = false;
#endif
}  // namespace smoothie_control::platform
