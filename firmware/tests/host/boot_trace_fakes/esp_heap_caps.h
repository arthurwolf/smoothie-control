#pragma once
#include <cstddef>
constexpr unsigned MALLOC_CAP_INTERNAL=2, MALLOC_CAP_8BIT=4, MALLOC_CAP_SPIRAM=8;
inline size_t heap_caps_get_free_size(unsigned) { return 4096; }
inline size_t heap_caps_get_largest_free_block(unsigned) { return 2048; }
