#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>
namespace smoothie_control::platform {
struct BuiltinFile {
    const char* path;
    const uint8_t* data;
    size_t bytes;
    // Raw SHA-256 of the unpacked content. Only a caller that needs a
    // printable identifier pays for conversion to 64 hexadecimal digits.
    std::array<uint8_t, 32> sha256;
    // Zero means raw; otherwise data holds this many zlib-compressed bytes.
    size_t packed_bytes = 0;
};
bool builtin_unpack(const BuiltinFile&, uint8_t* output, size_t output_bytes);
// Immutable flash members, generated from the same manifest as the web demo.
const BuiltinFile* builtin_files(size_t& count);
// Host default theme is separate from the unchanged package inventory.
const BuiltinFile* builtin_default_theme();
const BuiltinFile* builtin_file(const char* path);
// Compiled packs of the firmware's own target (plan Task 4.4): every embedded screen and the system screens
// (system/compiling.yaml, system/compile-error.yaml), keyed by source path below src/ (demo/home.yaml, shared/..., system/compiling.yaml). Empty when the build embedded
// no packs (no sc-compile, or a board without a target key).
const BuiltinFile* builtin_packs(size_t& count);
const BuiltinFile* builtin_pack(std::string_view source_below_src);
// Target key the packs were compiled for ("round-360"), empty without packs.
const char* builtin_pack_target();
// The pack's bytes (unpacked), or nullopt when absent or corrupt; PackLoader's BuiltinPacks provider.
std::optional<std::vector<uint8_t>> builtin_pack_bytes(std::string_view source_below_src);
}
