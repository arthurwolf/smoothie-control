#pragma once
// Bookkeeping for one MTP data phase from the host (SendObjectInfo dataset or SendObject file), shared by the
// TinyUSB glue (system/usb_device.cpp) and the host tests. No TinyUSB dependency.
//
// TinyUSB 0.21 mtp_device.c reports OUT data per endpoint transfer of up to the 4096-byte endpoint buffer:
// - the first transfer starts with the 12-byte container header (its first field is the container length);
// - a final transfer that fills the whole buffer is not reported on its own: the driver queues a receive for the
//   host's zero-length packet and reports both together, payload_bytes 0, with the data still in the buffer;
// - the phase ends when the total reaches the container length the device announced, or on a zero-length packet.
// So the bytes to consume are always the latest `total - seen` bytes at the start of the endpoint buffer, minus
// the header when nothing was seen before. `next` derives them from the running total alone.
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace smoothie_control::platform {

struct MtpOutChunk {
    const uint8_t* data = nullptr;
    size_t bytes = 0;
    bool complete = false;  // the driver ends the data phase after this report
};

class MtpOutTransfer {
public:
    static constexpr uint32_t header_bytes = 12;
    static constexpr uint32_t buffer_bytes = 4096;

    // expected: the SendObject size announced by SendObjectInfo, or 0 for a dataset sized by its own header.
    explicit MtpOutTransfer(uint64_t expected = 0) : expected_(expected) {}

    // total: the driver's running byte count for this phase; buffer: the endpoint buffer start.
    MtpOutChunk next(uint32_t total, const uint8_t* buffer) {
        MtpOutChunk chunk;
        const uint32_t moved = total >= seen_ ? total - seen_ : 0;
        const bool first = seen_ == 0;
        seen_ = total;
        // Mirror the driver: its phase length is the 12 + expected the device announced (12 for a dataset, so a
        // dataset is complete after its first transfer and must fit one buffer: ObjectInfo is a few hundred bytes).
        chunk.complete = total >= header_bytes + expected_ || (moved == 0 && total > 0);
        if (moved == 0) return chunk;
        const uint8_t* start = buffer;
        size_t count = std::min<uint32_t>(moved, buffer_bytes);
        if (first) {
            if (count < header_bytes) { header_mismatch = true; return chunk; }
            const uint32_t length = uint32_t(buffer[0]) | uint32_t(buffer[1]) << 8 | uint32_t(buffer[2]) << 16 |
                                    uint32_t(buffer[3]) << 24;
            if (expected_ && length != header_bytes + expected_) header_mismatch = true;
            limit_ = expected_ ? expected_ : (length > header_bytes ? length - header_bytes : 0);
            start += header_bytes;
            count -= header_bytes;
        }
        // Never pass on more than the announced payload, whatever the host sends.
        count = size_t(std::min<uint64_t>(count, limit_ > consumed_ ? limit_ - consumed_ : 0));
        consumed_ += count;
        chunk.data = start;
        chunk.bytes = count;
        return chunk;
    }

    uint64_t consumed() const { return consumed_; }
    bool started() const { return seen_ != 0; }  // a report was seen: later ones carry no header
    bool header_mismatch = false;

private:
    uint64_t expected_;
    uint64_t limit_ = 0;
    uint64_t consumed_ = 0;
    uint32_t seen_ = 0;
};

}  // namespace smoothie_control::platform
