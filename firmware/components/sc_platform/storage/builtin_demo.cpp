#include "sc_platform/builtin_demo.hpp"
#include <algorithm>
#include <cstring>
#if defined(ESP_PLATFORM)
#include <miniz.h>
#elif defined(SC_HOST_COMPRESSED_DEMO)
#include <zlib.h>
#endif
#if defined(SC_EMBEDDED_DEMO)
#include "builtin_demo.generated.hpp"
#endif
namespace smoothie_control::platform {
bool builtin_unpack(const BuiltinFile& file, uint8_t* output, size_t bytes) {
    if (bytes != file.bytes || (!output && bytes)) return false;
    if (!file.packed_bytes) {
        if (bytes) std::memcpy(output, file.data, bytes);
        return true;
    }
#if defined(ESP_PLATFORM)
    return tinfl_decompress_mem_to_mem(output, bytes, file.data, file.packed_bytes,
                                      TINFL_FLAG_PARSE_ZLIB_HEADER) == bytes;
#elif defined(SC_HOST_COMPRESSED_DEMO)
    uLongf actual = bytes;
    return uncompress(output, &actual, file.data, file.packed_bytes) == Z_OK && actual == bytes;
#else
    return false;
#endif
}
const BuiltinFile* builtin_files(size_t& count) {
#if defined(SC_EMBEDDED_DEMO)
    count = sizeof(demo_files) / sizeof(demo_files[0]);
    return demo_files;
#else
    count = 0;
    return nullptr;
#endif
}
const BuiltinFile* builtin_default_theme() {
#if defined(SC_EMBEDDED_DEMO)
    return &demo_theme;
#else
    return nullptr;
#endif
}
namespace {
const BuiltinFile* find_sorted(const BuiltinFile* files, size_t count, std::string_view path) {
    if (!count) return nullptr;
    const auto* end = files + count;
    const auto* found = std::lower_bound(files, end, path, [](const BuiltinFile& file, std::string_view key) {
        return std::string_view(file.path) < key;
    });
    return found != end && path == found->path ? found : nullptr;
}
}
const BuiltinFile* builtin_file(const char* path) {
#if defined(SC_EMBEDDED_DEMO)
    if (!path) return nullptr;
    const std::string_view key(path);
    if (key == "package.yaml") return demo_files;
    // The generator keeps package.yaml first, then local files, then shared files.
    constexpr size_t count = sizeof(demo_files) / sizeof(demo_files[0]);
    static_assert(demo_shared_begin >= 1 && demo_shared_begin <= count);
    if (key.substr(0, 7) == "shared/")
        return find_sorted(demo_files + demo_shared_begin, count - demo_shared_begin, key);
    return find_sorted(demo_files + 1, demo_shared_begin - 1, key);
#else
    (void)path;
    return nullptr;
#endif
}
const BuiltinFile* builtin_packs(size_t& count) {
#if defined(SC_EMBEDDED_DEMO)
    count = demo_pack_count;
    return demo_packs;
#else
    count = 0;
    return nullptr;
#endif
}
const char* builtin_pack_target() {
#if defined(SC_EMBEDDED_DEMO)
    return demo_pack_target;
#else
    return "";
#endif
}
const BuiltinFile* builtin_pack(std::string_view source) {
    size_t count = 0;
    const auto* packs = builtin_packs(count);
    return find_sorted(packs, count, source);
}
std::optional<std::vector<uint8_t>> builtin_pack_bytes(std::string_view source) {
    const auto* pack = builtin_pack(source);
    if (!pack) return std::nullopt;
    std::vector<uint8_t> bytes(pack->bytes);
    if (!builtin_unpack(*pack, bytes.data(), bytes.size())) return std::nullopt;
    return bytes;
}
}
