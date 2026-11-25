#include "sc_platform/builtin_demo.hpp"
#include <cstring>
#if defined(ESP_PLATFORM)
#include <miniz.h>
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
const char* builtin_revision() {
#if defined(SC_EMBEDDED_DEMO)
    return demo_revision;
#else
    return "";
#endif
}
const BuiltinFile* builtin_file(const char* path) {
    size_t count=0; const auto* files=builtin_files(count);
    for(size_t i=0;i<count;++i)if(std::strcmp(files[i].path,path)==0)return files+i;
    return nullptr;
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
    for (size_t i = 0; i < count; ++i)
        if (source == packs[i].path) return packs + i;
    return nullptr;
}
std::optional<std::vector<uint8_t>> builtin_pack_bytes(std::string_view source) {
    const auto* pack = builtin_pack(source);
    if (!pack) return std::nullopt;
    std::vector<uint8_t> bytes(pack->bytes);
    if (!builtin_unpack(*pack, bytes.data(), bytes.size())) return std::nullopt;
    return bytes;
}
}
