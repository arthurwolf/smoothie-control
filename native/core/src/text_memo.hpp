#pragma once
// Bounded memo of text measurements.
//
// A layout pass asks the host to measure every text node, often the same text at the same width
// again (a wrapped node is measured once to size its row and once at the width its row leaves it;
// a repeated label or a screen visited again asks the same questions). On the device each answer is
// a font lookup plus a line-breaking pass, so remembering the answers pays for itself.
//
// An answer depends on the request, on the host's font state (the measurement generation) and on
// the text token the theme resolves for the role. The host keeps its own copy of the theme under
// the theme id and may replace it, so the id alone is not a safe key: the resolved token values are
// part of the key. The memo is cleared when the generation or the theme changes, which only frees
// slots, correctness never depends on that.
#include "internal.hpp"
#include <array>

namespace smoothie_control::detail {

/** Test hook: false sends every measurement to the port, the reference the memo must match. */
inline bool text_memo_enabled = true;

class TextMeasureMemo {
public:
    static constexpr std::size_t capacity = 64;
    /** Longer texts bypass the memo: they are rare, and each entry holds a copy of its text. */
    static constexpr std::size_t max_text_bytes = 128;

    /** Answers `request` from the memo, or asks `port` and remembers a successful answer. Failures are never remembered. */
    Result<TextMetrics> measure(MeasurementPort& port, const TextMeasureRequest& request, const ThemeTokens& theme) {
        if (!text_memo_enabled || request.text.size() > max_text_bytes || !std::isfinite(request.max_width))
            return port.measure_text(request);
        const auto found = theme.text.find(request.text_role);
        const std::optional<TextToken> token = found == theme.text.end() ? std::nullopt : std::optional<TextToken>(found->second);
        const std::size_t hash = hash_of(request);
        for (auto slot = heads_[hash % capacity]; slot; slot = links_[slot - 1]) {
            const auto& entry = entries_[slot - 1];
            if (entry.hash == hash && entry.matches(request, token))
                return Result<TextMetrics>::success(entry.metrics);
        }
        auto metrics = port.measure_text(request);
        if (metrics.ok)
            remember(Entry{request, token, hash, metrics.value});
        return metrics;
    }

    void clear() {
        entries_.clear();
        heads_.fill(0);
        next_ = 0;
    }

    std::size_t size() const { return entries_.size(); }

private:
    struct Entry {
        TextMeasureRequest request;
        std::optional<TextToken> token;  // absent when the theme has no token for the role
        std::size_t hash;
        TextMetrics metrics;

        bool matches(const TextMeasureRequest& other, const std::optional<TextToken>& other_token) const {
            const bool same_token = token.has_value() == other_token.has_value() &&
                                    (!token || (token->size == other_token->size && token->weight == other_token->weight &&
                                                token->line_height == other_token->line_height &&
                                                token->letter_spacing == other_token->letter_spacing &&
                                                token->uppercase == other_token->uppercase && token->mono == other_token->mono));
            return same_token && request.font_size == other.font_size && request.max_width == other.max_width && request.generation == other.generation &&
                   request.max_lines == other.max_lines && request.wrap == other.wrap && request.text_role == other.text_role &&
                   request.theme_id == other.theme_id && request.text == other.text;
        }
    };

    static std::size_t hash_of(const TextMeasureRequest& request) {
        std::size_t hash = std::hash<std::string>{}(request.text);
        const auto mix = [&hash](std::size_t value) { hash ^= value + 0x9e3779b97f4a7c15ULL + (hash << 6) + (hash >> 2); };
        mix(std::hash<std::string>{}(request.text_role));
        mix(std::hash<double>{}(request.max_width));
        mix(std::hash<double>{}(request.font_size));
        mix(std::size_t(request.generation));
        mix(request.max_lines ? *request.max_lines + 1 : 0);
        mix(request.wrap ? std::hash<std::string>{}(*request.wrap) : 0);
        return hash;
    }

    /** First in, first out: the oldest answer makes room once the memo is full. */
    void remember(Entry entry) {
        const auto bucket = entry.hash % capacity;
        if (entries_.size() < capacity) {
            entries_.push_back(std::move(entry));
        } else {
            auto* link = &heads_[entries_[next_].hash % capacity];
            while (*link != next_ + 1) link = &links_[*link - 1];
            *link = links_[next_];
            entries_[next_] = std::move(entry);
        }
        links_[next_] = heads_[bucket];
        heads_[bucket] = static_cast<std::uint8_t>(next_ + 1);
        next_ = (next_ + 1) % capacity;
    }

    // One-based indices keep collision chains valid across vector growth.
    static_assert(capacity < 256);
    std::array<std::uint8_t, capacity> heads_{}, links_{};
    std::vector<Entry> entries_;
    std::size_t next_ = 0;
};

}  // namespace smoothie_control::detail
