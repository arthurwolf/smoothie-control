#pragma once
#include "base.hpp"
#include <esp_websocket_client.h>

namespace smoothie_control::platform {
// A message can span several frames, and the SDK can split each frame
// across callbacks. Validate both boundaries even for discarded binary data.
class WebsocketMessage {
public:
    enum class Result { pending, text, unsupported_binary, invalid };

    Result append(const esp_websocket_event_data_t& part, size_t limit) {
        if (part.payload_len < 0 || part.data_len < 0 || part.payload_offset < 0 ||
            (part.data_len && !part.data_ptr)) return reject();
        const size_t length = part.payload_len;
        const size_t count = part.data_len;
        if (part.payload_offset == 0) {
            if (active_ || total_ > limit || length > limit - total_) return reject();
            if (fragmented_) {
                if (part.op_code != 0) return reject();
            } else {
                if (part.op_code != 1 && part.op_code != 2) return reject();
                binary_ = part.op_code == 2;
            }
            total_ += length;
            expected_ = length;
            offset_ = 0;
            active_ = true;
        }
        if (!active_ || length != expected_ || size_t(part.payload_offset) != offset_ ||
            count > expected_ - offset_) return reject();
        if (!binary_ && count)
            bytes_.insert(bytes_.end(), part.data_ptr, part.data_ptr + count);
        offset_ += count;
        if (offset_ != expected_) return Result::pending;

        active_ = false;
        fragmented_ = !part.fin;
        if (fragmented_) return Result::pending;
        total_ = 0;
        return binary_ ? Result::unsupported_binary : Result::text;
    }

    Bytes take_text() {
        Bytes out;
        out.swap(bytes_);
        return out;
    }

private:
    Result reject() {
        *this = {};
        return Result::invalid;
    }
    Bytes bytes_;
    size_t expected_ = 0, offset_ = 0, total_ = 0;
    bool binary_ = false, fragmented_ = false, active_ = false;
};
}  // namespace smoothie_control::platform
