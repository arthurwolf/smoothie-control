#pragma once
#include <cstddef>
#include <cstdint>
namespace smoothie_control::platform {
struct BuiltinFile {
    const char* path;
    const uint8_t* data;
    size_t bytes;
    const char* sha256;
    // Zero means raw; otherwise data holds this many zlib-compressed bytes.
    size_t packed_bytes = 0;
};
bool builtin_unpack(const BuiltinFile&, uint8_t* output, size_t output_bytes);
// Immutable flash members, generated from the same manifest as the web demo.
const BuiltinFile* builtin_files(size_t& count);
const char* builtin_revision();
// Host default theme is separate from the unchanged package inventory.
const BuiltinFile* builtin_default_theme();
const BuiltinFile* builtin_file(const char* path);
}
