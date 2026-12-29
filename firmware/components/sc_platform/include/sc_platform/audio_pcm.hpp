#pragma once

#include <smoothie_control/contracts.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

namespace smoothie_control::platform {

struct AudioPcm {
    std::vector<std::int16_t> samples;
    unsigned rate = 22050;
    unsigned channels = 1;
    std::size_t frames = 0;
};

inline Result<AudioPcm> make_tone_pcm(const Tone& tone) {
    if (!std::isfinite(tone.frequency_hz) || !std::isfinite(tone.duration_ms) ||
        tone.frequency_hz < 20 || tone.frequency_hz > 10000 || tone.duration_ms <= 0 || tone.duration_ms > 3000)
        return Result<AudioPcm>::failure(sc_error("sound_request_invalid", "Tone frequency/duration bounds"));
    AudioPcm pcm;
    pcm.frames = std::size_t(pcm.rate * tone.duration_ms / 1000);
    if (!pcm.frames)
        return Result<AudioPcm>::failure(sc_error("sound_request_invalid", "Tone duration is below one frame"));
    pcm.samples.resize(pcm.frames);
    for (std::size_t i = 0; i < pcm.frames; ++i) {
        const double envelope = std::min({1.0, double(i) / 100.0, double(pcm.frames - i) / 100.0});
        pcm.samples[i] = std::int16_t(std::sin(6.283185307179586 * tone.frequency_hz * i / pcm.rate) * 16000 * envelope);
    }
    return Result<AudioPcm>::success(std::move(pcm));
}

inline Result<AudioPcm> decode_wav_pcm(const Bytes& bytes) {
    const auto fail = [](const char* code, const char* message) {
        return Result<AudioPcm>::failure(sc_error(code, message));
    };
    const auto le16 = [](const std::uint8_t* p) { return std::uint16_t(p[0]) | (std::uint16_t(p[1]) << 8); };
    const auto le32 = [&](const std::uint8_t* p) { return std::uint32_t(le16(p)) | (std::uint32_t(le16(p + 2)) << 16); };
    if (bytes.size() < 44 || std::memcmp(bytes.data(), "RIFF", 4) || std::memcmp(bytes.data() + 8, "WAVE", 4) ||
        std::uint64_t(le32(bytes.data() + 4)) + 8 != bytes.size())
        return fail("audio_format_unsupported", "Only RIFF/WAVE PCM16 assets");
    AudioPcm pcm;
    std::size_t offset = 12, data_offset = 0, data_bytes = 0;
    bool format = false;
    while (offset + 8 <= bytes.size()) {
        const auto length = le32(bytes.data() + offset + 4);
        const auto next = std::uint64_t(offset) + 8 + length;
        if (next > bytes.size() || next + (length & 1) > bytes.size())
            return fail("audio_asset_invalid", "Truncated WAV chunk");
        if (!std::memcmp(bytes.data() + offset, "fmt ", 4)) {
            if (format || length < 16 || le16(bytes.data() + offset + 8) != 1 || le16(bytes.data() + offset + 22) != 16)
                return fail("audio_format_unsupported", "WAV requires integer PCM16");
            pcm.channels = le16(bytes.data() + offset + 10);
            pcm.rate = le32(bytes.data() + offset + 12);
            format = true;
        }
        if (!std::memcmp(bytes.data() + offset, "data", 4)) {
            if (data_offset) return fail("audio_asset_invalid", "Duplicate WAV data chunk");
            data_offset = offset + 8;
            data_bytes = length;
        }
        offset = std::size_t(next + (length & 1));
    }
    if (offset != bytes.size() || !format || !data_offset || pcm.channels < 1 || pcm.channels > 2 || data_bytes % (pcm.channels * 2))
        return fail("audio_asset_invalid", "Missing, truncated or misaligned WAV data");
    pcm.frames = data_bytes / (pcm.channels * 2);
    if (pcm.rate < 8000 || pcm.rate > 48000 || !pcm.frames || pcm.frames > std::uint64_t(pcm.rate) * 10)
        return fail("audio_format_unsupported", "WAV duration/rate outside bounded PCM subset");
    pcm.samples.resize(data_bytes / 2);
    for (std::size_t i = 0; i < pcm.samples.size(); ++i)
        pcm.samples[i] = std::int16_t(le16(bytes.data() + data_offset + i * 2));
    return Result<AudioPcm>::success(std::move(pcm));
}

} // namespace smoothie_control::platform
