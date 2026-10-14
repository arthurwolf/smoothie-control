#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
// Deterministic test-only entropy; production binds ESP-IDF hardware RNG.
inline uint64_t host_entropy_counter=0;
inline bool host_repeat_entropy=false;
inline void esp_fill_random(void* bytes,size_t size){auto value=host_repeat_entropy?0:++host_entropy_counter;std::memset(bytes,0,size);std::memcpy(bytes,&value,size<sizeof(value)?size:sizeof(value));}
