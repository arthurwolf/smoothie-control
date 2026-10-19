#pragma once
#include <cstddef>
namespace smoothie_control::platform {
// Speculative work must leave room for the active screen, driver work and
// parser/typed-tree overlap. Authored demo admission measures >35x source
// bytes; 64x plus 1 MiB is a conservative admission estimate, not a heap limit.
constexpr bool speculative_decode_fits(size_t source_bytes,size_t free_bytes,size_t largest_block) noexcept {
    constexpr size_t reserve=1024*1024, expansion=64;
    return largest_block>=65536 && source_bytes<=largest_block/4 &&
           free_bytes>reserve && source_bytes<=(free_bytes-reserve)/expansion;
}
}
