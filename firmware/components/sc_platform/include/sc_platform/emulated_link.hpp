#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace smoothie_control::platform::emulated_link {
// One response at a time. The guest explicitly requests each subsequent page
// after draining the preceding one from the emulated 128-byte UART FIFO.
constexpr size_t page_bytes = 96;
constexpr size_t header_bytes = 8;
struct Reply {
    uint8_t bytes[header_bytes + page_bytes]{};
    size_t size = 0;
};

// Callers serialize access. A card payload can contain both the framing byte
// and whole debug lines, so its declared length must be consumed even on error.
class Receiver {
public:
    void feed(const uint8_t* input, size_t count) {
        while (count) {
            if (remaining_) {
                const size_t n = std::min<size_t>(remaining_, count);
                if (valid_) {
                    std::memcpy(page_.bytes + page_.size, input, n);
                    page_.size += n;
                }
                remaining_ -= n;
                input += n;
                count -= n;
                if (!remaining_) ready_ = true;
                continue;
            }
            const auto byte = *input++;
            --count;
            if (length_bytes_) {
                length_ |= uint32_t(byte) << (8 * (4 - length_bytes_));
                if (!--length_bytes_) {
                    remaining_ = length_;
                    valid_ = !ready_ && length_ >= header_bytes && length_ <= sizeof(page_.bytes);
                    if (!remaining_) ready_ = true;
                }
            } else if (byte == 3) {
                length_ = 0;
                length_bytes_ = 4;
            } else {
                debug_byte(byte);
            }
        }
    }

    bool begin_request() {
        if (length_bytes_ || remaining_) return false;
        ready_ = false;
        page_.size = 0;
        return true;
    }

    bool ready() const { return ready_; }
    bool take(Reply& reply) {
        if (!ready_) return false;
        if (valid_) {
            reply.size = page_.size;
            std::memcpy(reply.bytes, page_.bytes, page_.size);
        }
        ready_ = false;
        page_.size = 0;
        return valid_;
    }

    size_t pending() const { return used_; }
    size_t read(uint8_t* bytes, size_t capacity) {
        const size_t n = std::min(capacity, used_);
        if (!n) return 0;
        const size_t first = std::min(n, debug_.size() - head_);
        std::memcpy(bytes, debug_.data() + head_, first);
        if (n > first) std::memcpy(bytes + first, debug_.data(), n - first);
        head_ = (head_ + n) % debug_.size();
        used_ -= n;
        return n;
    }

private:
    Reply page_;
    uint32_t length_ = 0, remaining_ = 0;
    unsigned length_bytes_ = 0;
    bool valid_ = false, ready_ = false;
    std::array<uint8_t, 512> debug_{};
    size_t head_ = 0, used_ = 0;
    bool dropping_ = false;

    void debug_byte(uint8_t byte) {
        if (used_ == debug_.size()) {
            // Invalidate any prefix already drained by the debug parser.
            // Resume only at the end of the interrupted line.
            head_ = 0;
            used_ = 1;
            debug_[0] = 1;
            dropping_ = true;
        }
        if (dropping_ && byte != '\n') return;
        dropping_ = false;
        debug_[(head_ + used_) % debug_.size()] = byte;
        ++used_;
    }
};
} // namespace smoothie_control::platform::emulated_link
