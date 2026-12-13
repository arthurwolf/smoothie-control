#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
// Bounded least-recently-used memo of laid-out text. A screen rebuild lays every caption out again, yet most captions
// are the same text in the same face and box width as in the frame before; this keeps the breaker's answer instead.
// The layout is a pure function of the key (the face is part of it by identity), so a hit is output-identical to
// laying out again. No LVGL types: the face is an opaque identity here and the host tests drive the policy.
namespace smoothie_control::platform {
struct TextLine {
    std::string text;
    int32_t width = 0; // ceil of the measured width
};
struct TextLayout {
    // Legacy path (LVGL's own label layout): `width` and `height` are the measured size of the whole text.
    // Shared path (the text_layout breaker): `lines` holds the first lines that can show and `kept` counts all lines.
    int32_t width = 0, height = 0;
    std::size_t kept = 0;
    std::vector<TextLine> lines;
};
struct TextLayoutKey {
    std::string text;
    const void *face = nullptr;
    int32_t spacing = 0, box_width = 0;
    std::size_t max_lines = 0;
    std::size_t visible = 0; // shared path: lines that fit the box height; 0 for a legacy measurement
    uint8_t wrap = 0;
    bool ellipsis = false;
    int32_t tracking = 0; // theme letter spacing in px
    bool operator<(const TextLayoutKey &o) const {
        return std::tie(face, spacing, box_width, max_lines, visible, wrap, ellipsis, tracking, text) <
               std::tie(o.face, o.spacing, o.box_width, o.max_lines, o.visible, o.wrap, o.ellipsis, o.tracking, o.text);
    }
};
class TextLayoutCache {
  public:
    using Layout = std::shared_ptr<const TextLayout>;
    // Texts longer than this are laid out every time: keeping them would cost more memory than a re-layout saves.
    static constexpr std::size_t max_text_bytes = 512;
    explicit TextLayoutCache(std::size_t capacity = 0) : capacity_(capacity) {}
    // `make` returns a TextLayout; it runs only on a miss. A capacity of zero disables the memo.
    template <class Make> Layout get(TextLayoutKey key, Make &&make) {
        if (!capacity_ || key.text.size() > max_text_bytes)
            return std::make_shared<const TextLayout>(make());
        const auto found = entries_.find(key);
        if (found != entries_.end()) {
            found->second.used = ++sequence_;
            ++hits_;
            return found->second.value;
        }
        auto value = std::make_shared<const TextLayout>(make());
        if (entries_.size() >= capacity_) {
            auto oldest = entries_.begin();
            for (auto i = entries_.begin(); i != entries_.end(); ++i)
                if (i->second.used < oldest->second.used)
                    oldest = i;
            entries_.erase(oldest);
        }
        entries_.emplace(std::move(key), Entry{value, ++sequence_});
        return value;
    }
    void clear() { entries_.clear(); }
    std::size_t size() const { return entries_.size(); }
    std::size_t hits() const { return hits_; }

  private:
    struct Entry {
        Layout value;
        uint64_t used = 0;
    };
    std::size_t capacity_, hits_ = 0;
    uint64_t sequence_ = 0;
    std::map<TextLayoutKey, Entry> entries_;
};
} // namespace smoothie_control::platform
