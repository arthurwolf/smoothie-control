#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/renderer.hpp"
#include <cstring>
namespace smoothie_control::platform {
namespace {
std::string cache_key(const AssetReference &ref) {
    std::string key;
    key.reserve(ref.interface_id.size() + 1 + ref.path.size());
    key.append(ref.interface_id).append("\n").append(ref.path);
    return key;
}
}
std::shared_ptr<AssetCache::Entry> AssetCache::find(const AssetReference &r) {
    auto i = entries_.find(cache_key(r));
    if (i == entries_.end())
        return {};
    i->second->used = ++sequence_;
    return i->second;
}
void AssetCache::trim() {
    while (bytes_ > limit_) {
        auto victim = entries_.end();
        for (auto i = entries_.begin(); i != entries_.end(); ++i)
            if (i->second.use_count() == 1 && (victim == entries_.end() || i->second->used < victim->second->used))
                victim = i;
        if (victim == entries_.end())
            break;
        bytes_ -= victim->second->cost;
        entries_.erase(victim);
    }
}
Status AssetCache::ingest(const AssetReference &reference, const std::string &expected, Bytes bytes,
                          std::shared_ptr<Entry> &out) {
    if (auto found = find(reference)) {
        if (found->digest != expected)
            return Status::failure("asset_digest_mismatch", "Pinned reference differs from inventory");
        out = std::move(found);
        return {};
    }
    if (expected.size() != 64)
        return Status::failure("asset_inventory_missing", "Assets need verified manifest digests");
    if (bytes.size() > limit_ || sha256_hex(bytes.data(), bytes.size()) != expected)
        return Status::failure("asset_digest_mismatch", "Asset digest/size differs from manifest");
    // Only embedded, non-executable raster input is accepted. SVG/script/URI
    // sources never enter LVGL's filesystem or decoder path.
    bool png = bytes.size() >= 24 && std::memcmp(bytes.data(), "\x89PNG\r\n\x1a\n", 8) == 0;
    bool jpeg = bytes.size() >= 3 && bytes[0] == 0xff && bytes[1] == 0xd8 && bytes[2] == 0xff;
    if (!png && !jpeg)
        return Status::failure("asset_format_unsupported", "Only PNG and baseline JPEG are enabled");
    auto entry = std::make_shared<Entry>();
    entry->reference = reference;
    entry->digest = expected;
    entry->encoded = std::move(bytes);
    // The native LVGL binary-image envelope points to encoded PNG/JPEG bytes.
    entry->source.header.magic = LV_IMAGE_HEADER_MAGIC;
    entry->source.header.cf = LV_COLOR_FORMAT_RAW;
    entry->source.data = entry->encoded.data();
    entry->source.data_size = entry->encoded.size();
    lv_image_header_t header{};
    if (lv_image_decoder_get_info(&entry->source, &header) != LV_RESULT_OK)
        return Status::failure("asset_decode_failed", "Raster header");
    if (!header.w || !header.h || header.w > 2048 || header.h > 2048 || uint64_t(header.w) * header.h * 4 > limit_)
        return Status::failure("resource_limit", "Decoded image dimensions/bytes");
    entry->source.header.w = header.w;
    entry->source.header.h = header.h;
    entry->cost = entry->encoded.size() + uint64_t(header.w) * header.h * 4;
    if (entry->cost > limit_)
        return Status::failure("resource_limit", "Encoded plus decoded raster");
    // Pinned frame entries cannot be evicted. Reserve both byte and entry
    // capacity before publishing; visiting many small icons must not exhaust
    // the entry limit while unused older images remain available for eviction.
    while (bytes_ + entry->cost > limit_ || entries_.size() >= 64) {
        auto victim = entries_.end();
        for (auto i = entries_.begin(); i != entries_.end(); ++i)
            if (i->second.use_count() == 1 && (victim == entries_.end() || i->second->used < victim->second->used))
                victim = i;
        if (victim == entries_.end())
            return Status::failure("resource_limit", "Asset cache pinned capacity");
        bytes_ -= victim->second->cost;
        entries_.erase(victim);
    }
    // Decode once during admitted asset arrival, never during measurement.
    // Transient decode admission is separate from the retained cache charge.
    // A C allocation failure also latches host retirement through the heap hook.
    const uint64_t workspace = uint64_t(header.w) * header.h * 32 + entry->encoded.size() + 65536;
    if (workspace > 3 * 1024 * 1024 ||
        heap_caps_get_largest_free_block(kBulkCaps) < workspace)
        return {"resource_limit", "Raster transient workspace admission"};
    if (lv_image_decoder_open(&entry->decoded, &entry->source, nullptr) != LV_RESULT_OK)
        return {"asset_decode_failed", "Raster decoder open"};
    entry->opened = true;
    if (entry->decoded.decoded) {
        const auto *decoded = entry->decoded.decoded;
        if (decoded->data_size + entry->encoded.size() > entry->cost)
            return {"resource_limit", "Decoder exceeded admitted raster allocation"};
    }
    // The admitted cost was the worst case of 4 bytes a pixel; the retained raster is what the charge becomes.
    if (entry->compact()) {
        // compact closed the decoder. Detach the cached source before freeing its bytes.
        lv_image_cache_drop(&entry->source);
        entry->source = {};
        Bytes().swap(entry->encoded);
        entry->cost = entry->packed->data_size;
    }
    entry->use_decoded_image();
    entry->used = ++sequence_;
    bytes_ += entry->cost;
    entries_[cache_key(reference)] = entry;
    out = std::move(entry);
    return {};
}
} // namespace smoothie_control::platform
