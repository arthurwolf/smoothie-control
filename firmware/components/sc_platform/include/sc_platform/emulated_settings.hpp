#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace smoothie_control::platform::emulated_settings {
using Store = std::array<std::map<std::string, std::vector<uint8_t>>, 3>;
struct Image {
    uint32_t magic, length, crc;
    uint8_t data[64 * 1024];
};
constexpr uint32_t signature = 0x53434e31; // SCN1
using Checksum = uint32_t (*)(const uint8_t*, uint32_t);

// Preserve the warm-reset format. Invalidate before changing any bytes and
// publish only after the length and checksum describe the entire image.
inline bool save(Image& image, const Store& store, Checksum checksum) {
    image.magic = 0;
    size_t at = 0;
    for (size_t handle = 1; handle < store.size(); ++handle) {
        for (const auto& [key, value] : store[handle]) {
            if (key.empty() || key.size() > 15 || key.find('\0') != std::string::npos) return false;
            const size_t prefix = 2 + key.size() + sizeof(uint32_t);
            const size_t remaining = sizeof(image.data) - at;
            if (prefix > remaining || value.size() > remaining - prefix) return false;
            image.data[at++] = static_cast<uint8_t>(handle);
            image.data[at++] = static_cast<uint8_t>(key.size());
            std::memcpy(image.data + at, key.data(), key.size());
            at += key.size();
            const uint32_t length = value.size();
            std::memcpy(image.data + at, &length, sizeof(length));
            at += sizeof(length);
            if (length) std::memcpy(image.data + at, value.data(), length);
            at += length;
        }
    }
    image.length = at;
    image.crc = checksum(image.data, image.length);
    image.magic = signature;
    return true;
}

inline bool load(const Image& image, Store& store, Checksum checksum) {
    if (image.magic != signature || image.length > sizeof(image.data) ||
        checksum(image.data, image.length) != image.crc) return false;
    Store decoded;
    size_t at = 0;
    while (at < image.length) {
        if (image.length - at < 2) return false;
        const auto handle = image.data[at++];
        const auto keys = image.data[at++];
        if (!handle || handle >= decoded.size() || !keys || keys > 15 ||
            image.length - at < keys + sizeof(uint32_t)) return false;
        std::string key(reinterpret_cast<const char*>(image.data + at), keys);
        if (key.find('\0') != std::string::npos) return false;
        at += keys;
        uint32_t length;
        std::memcpy(&length, image.data + at, sizeof(length));
        at += sizeof(length);
        if (length > image.length - at) return false;
        auto [entry, inserted] = decoded[handle].try_emplace(std::move(key));
        if (!inserted) return false;
        entry->second.assign(image.data + at, image.data + at + length);
        at += length;
    }
    store.swap(decoded);
    return true;
}
} // namespace smoothie_control::platform::emulated_settings
