#include <cstddef>
#include <cstdint>
namespace smoothie_control::platform {
void lvgl_allocator_link_anchor() noexcept {}
void boot_trace_allocation_failed(size_t,uint32_t) noexcept {}
}
