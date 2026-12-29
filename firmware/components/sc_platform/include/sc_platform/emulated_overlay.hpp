#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace smoothie_control::platform::emulated_overlay {
constexpr uint32_t capacity = 0x9e0000; // content partition in qemu-16mb.csv
constexpr uint32_t header_bytes = 16;
struct Entry {
    bool is_dir;
    bool writable;
    uint32_t offset;
    uint32_t size;
};

inline uint32_t little32(const uint8_t* bytes) {
    return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | (uint32_t(bytes[3]) << 24);
}

inline std::string_view normalized(std::string_view path) {
    while (path.size() > 1 && path.back() == '/') path.remove_suffix(1);
    return path;
}

// Keep the SCROFS1 index itself. All names, including parent keys, refer to
// this immutable allocation. A directory cursor borrows its child offsets.
class Index {
public:
    using Offsets = std::vector<uint32_t>;
    struct Child {
        bool is_dir;
        std::string_view name;
    };

    Index() = default;
    Index(const Index&) = delete;
    Index& operator=(const Index&) = delete;
    bool ready() const { return ready_; }
    static bool valid_size(uint32_t count, size_t bytes) {
        return bytes <= capacity - header_bytes && count <= bytes / 13;
    }

    bool load(std::vector<uint8_t> bytes, uint32_t count) {
        if (ready_ || !valid_size(count, bytes.size())) return false;
        Index candidate;
        candidate.data_ = std::move(bytes);
        if (!candidate.parse(count)) return false;
        data_.swap(candidate.data_);
        paths_.swap(candidate.paths_);
        children_.swap(candidate.children_);
        ready_ = true;
        return true;
    }

    std::optional<Entry> find(std::string_view key) const {
        key = normalized(key);
        const auto found = std::lower_bound(paths_.begin(), paths_.end(), key,
            [this](uint32_t at, std::string_view wanted) { return path(at) < wanted; });
        if (found == paths_.end() || path(*found) != key) return {};
        const auto result = entry(*found);
        // The host owns mutable files, even when the overlay still lists them.
        if (result.writable) return {};
        return result;
    }

    const Offsets* children(std::string_view key) const {
        const auto it = children_.find(normalized(key));
        return it == children_.end() ? nullptr : &it->second;
    }

    Child child(uint32_t at) const {
        const auto full = path(at);
        return {data_[at] != 0, full.substr(full.rfind('/') + 1)};
    }

private:
    std::vector<uint8_t> data_;
    Offsets paths_;
    std::map<std::string_view, Offsets> children_;
    bool ready_ = false;

    size_t length(uint32_t at) const {
        return data_[at + 2] | (data_[at + 3] << 8);
    }
    std::string_view path(uint32_t at) const {
        return {reinterpret_cast<const char*>(data_.data() + at + 12), length(at)};
    }
    Entry entry(uint32_t at) const {
        const auto* p = data_.data() + at;
        return {p[0] != 0, p[1] != 0, little32(p + 4), little32(p + 8)};
    }

    bool parse(uint32_t count) {
        paths_.reserve(count);
        // The packer visits siblings together. Reuse their parent lookup
        // while preserving insertion order for directory enumeration.
        auto parent = children_.end();
        std::string_view previous;
        bool ordered = true;
        uint32_t at = 0;
        for (uint32_t i = 0; i < count; ++i) {
            if (data_.size() - at < 12 || length(at) > data_.size() - at - 12) return false;
            if (data_[at] > 1 || data_[at + 1] > 1) return false;
            const auto value = entry(at);
            if (!value.is_dir && !value.writable &&
                (value.offset < header_bytes + data_.size() || value.offset > capacity ||
                 value.size > capacity - value.offset)) return false;
            const auto key = path(at);
            if (key.size() < 2 || key.front() != '/' || key.back() == '/' ||
                key.find('\0') != std::string_view::npos) return false;
            const auto slash = key.rfind('/');
            const auto directory = key.substr(0, slash ? slash : 1);
            if (parent == children_.end() || parent->first != directory)
                parent = children_.try_emplace(directory).first;
            parent->second.push_back(at);
            // Component order sometimes differs from byte order, e.g.
            // /screens/a followed by /screens-older. Sort only on inversion.
            if (ordered) {
                const int order = previous.compare(key);
                if (order == 0) return false;
                ordered = order < 0;
                previous = key;
            }
            paths_.push_back(at);
            at += 12 + key.size();
        }
        if (at != data_.size()) return false;
        if (ordered) return true;
        std::sort(paths_.begin(), paths_.end(),
                  [this](uint32_t a, uint32_t b) { return path(a) < path(b); });
        for (size_t i = 1; i < paths_.size(); ++i)
            if (path(paths_[i - 1]) == path(paths_[i])) return false;
        return true;
    }
};
} // namespace smoothie_control::platform::emulated_overlay
