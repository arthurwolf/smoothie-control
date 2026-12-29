#include <sdkconfig.h>
#include "sc_platform/audio.hpp"
#include "sc_platform/audio_pcm.hpp"
#include <esp_log.h>
#include <cmath>
#include <cstring>
namespace smoothie_control::platform {
void Audio::preferences(bool enabled, double volume) {
    muted_.store(!enabled);
    volume_.store(std::clamp(std::isfinite(volume) ? float(volume) : 0.0f, 0.0f, 1.0f));
}
Status Audio::initialize() {
    if (channel_ && mode_ready_ && !enabled_)
        return {};
    if (channel_) {
        if (enabled_) {
            auto retired = idf_status(i2s_channel_disable(channel_), "audio recover disable");
            if (!retired.ok())
                return retired;
            enabled_ = false;
        }
        auto retired = idf_status(i2s_del_channel(channel_), "audio recover delete");
        if (!retired.ok())
            return retired;
        channel_ = nullptr;
        mode_ready_ = false;
    }
    const auto &p = board_.profile();
    if (!board_.ready() || p.audio != Presence::present || p.audio_data < 0 || p.audio_ws < 0 || p.audio_clock < 0)
        return Status::failure("audio_unavailable", "Verified PCM5101/I2S output required");
    i2s_chan_config_t config = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    config.dma_desc_num = 4;
    config.dma_frame_num = 256;
    config.auto_clear_after_cb = true;
    auto s = idf_status(i2s_new_channel(&config, &channel_, nullptr), "audio I2S channel");
    if (!s.ok())
        return s;
    i2s_std_config_t standard{};
    standard.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(22050);
    standard.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
    standard.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    standard.gpio_cfg.bclk = gpio_num_t(p.audio_clock);
    standard.gpio_cfg.ws = gpio_num_t(p.audio_ws);
    standard.gpio_cfg.dout = gpio_num_t(p.audio_data);
    standard.gpio_cfg.din = I2S_GPIO_UNUSED;
    s = idf_status(i2s_channel_init_std_mode(channel_, &standard), "audio I2S mode");
    if (s.ok())
        mode_ready_ = true;
    return s;
}
Status Audio::pcm(const std::shared_ptr<Operation> &op, const int16_t *samples, size_t frames, unsigned channels,
                  unsigned rate) {
    if (!frames || frames > rate * 10 || channels < 1 || channels > 2 || rate < 8000 || rate > 48000)
        return Status::failure("audio_format_unsupported", "PCM duration/channels/rate");
#if CONFIG_SC_BOARD_EMULATED
    {
        // Virtual PCM sink (emulation only): applies gain and counts what a DAC would have received.
        const float gain = muted_.load() ? 0.0f : volume_.load();
        uint64_t energy = 0;
        for (size_t i = 0; i < frames; ++i) {
            if ((i & 255) == 0 && (op->cancelled() || op->expired()))
                return Status::failure("cancelled", "Sound cancelled/deadline");
            const int v = int(samples[i * channels] * gain);
            energy += uint64_t(v < 0 ? -v : v);
        }
        ESP_LOGW("sc_audio", "virtual sink: %u frames, %u Hz, %u ch, volume %.2f, mean level %u", unsigned(frames), rate,
                 channels, double(gain), unsigned(energy / frames));
        return {};
    }
#endif
    auto s = initialize();
    if (!s.ok())
        return s;
    i2s_std_clk_config_t clock = I2S_STD_CLK_DEFAULT_CONFIG(rate);
    s = idf_status(i2s_channel_reconfig_std_clock(channel_, &clock), "audio rate");
    if (!s.ok())
        return s;
    s = idf_status(i2s_channel_enable(channel_), "audio enable");
    if (!s.ok())
        return s;
    enabled_ = true;
    std::array<int16_t, 512> block{};
    for (size_t cursor = 0; cursor < frames;) {
        if (op->cancelled() || op->expired()) {
            s = Status::failure("cancelled", "Sound cancelled/deadline");
            break;
        }
        const size_t count = std::min<size_t>(256, frames - cursor);
        const float gain = muted_.load() ? 0.0f : volume_.load();
        for (size_t i = 0; i < count; ++i) {
            block[i * 2] = int16_t(samples[(cursor + i) * channels] * gain);
            block[i * 2 + 1] = int16_t(samples[(cursor + i) * channels + (channels == 2 ? 1 : 0)] * gain);
        }
        size_t written = 0;
        s = idf_status(i2s_channel_write(channel_, block.data(), count * 4, &written, 50), "audio write");
        if (!s.ok() || written != count * 4) {
            if (s.ok())
                s = Status::failure("audio_write_incomplete", "I2S short write");
            break;
        }
        cursor += count;
    }
    // Bounded silence tail; cancellation never leaves a retained SD descriptor.
    block.fill(0);
    for (unsigned i = 0; i < 5; ++i) {
        size_t written = 0;
        auto drain = idf_status(i2s_channel_write(channel_, block.data(), block.size() * 2, &written, 100),
                                "audio silence drain");
        if (!drain.ok() || written != block.size() * 2) {
            if (s.ok())
                s = drain.ok() ? Status::failure("audio_write_incomplete", "Silence drain short write") : drain;
            break;
        }
    }
    // Five complete writes through a four-descriptor ring ensure preceding
    // audio payload has passed the DMA completion boundary before disable.
    auto stop = idf_status(i2s_channel_disable(channel_), "audio disable");
    if (stop.ok())
        enabled_ = false;
    return s.ok() ? stop : s;
}
Status Audio::play(RequestKey key, std::optional<AssetReference> asset, std::optional<Tone> tone,
                   Reader reader, std::function<void(Result<JsonValue>)> done) {
    if (!done)
        return Status::failure("sound_request_invalid", "Terminal completion sink required");
    if (bool(asset) == bool(tone))
        return Status::failure("sound_request_invalid", "Exactly one tone or asset required");
    if (asset && !reader)
        return Status::failure("asset_inventory_missing", "Sound is not part of a loaded interface");
    if (muted_.load())
        return Status::failure("audio_muted", "Sound is disabled by preferences");
    bool expected = false;
    if (!busy_.compare_exchange_strong(expected, true))
        return Status::failure("audio_busy", "One bounded voice supported");
    auto op = std::make_shared<Operation>(OperationId{key.session_id, key.request_id}, now_ms() + 12000);
    const bool queued = executor_.submit(
        op,
        [this, op, asset = std::move(asset), tone, reader = std::move(reader), done] {
            Status s;
            AudioPcm decoded;
            if (op->cancelled())
                s = Status::failure("cancelled", "Sound cancelled before output");
            if (s.ok() && tone) {
                auto result = make_tone_pcm(*tone);
                if (result.ok) decoded = std::move(result.value);
                else s = Status::failure(result.error.code, result.error.message);
            }
            if (s.ok() && asset) {
                FileInfo file;
                s = reader(file, op.get());
                if (s.ok()) {
                    auto result = decode_wav_pcm(file.document);
                    if (result.ok) decoded = std::move(result.value);
                    else s = Status::failure(result.error.code, result.error.message);
                }
            }
            if (s.ok())
                s = pcm(op, decoded.samples.data(), decoded.frames, decoded.channels, decoded.rate);
            busy_.store(false);
            auto result = s.ok() ? Result<JsonValue>::success(JsonValue{})
                                 : Result<JsonValue>::failure(sc_error(s.code, s.message));
            if (op->finish_once())
                done(std::move(result));
        },
        [this, op, done] {
            busy_.store(false);
            if (op->finish_once())
                done(Result<JsonValue>::failure(sc_error("resource_limit", "allocation")));
        });
    if (!queued) {
        busy_.store(false);
        return Status::failure("resource_limit", "Audio operation queue full");
    }
    return {};
}
Status Audio::shutdown() {
    muted_.store(true);
    if (busy_.load())
        return {"audio_busy", "Audio worker must retire before channel teardown"};
    if (enabled_) {
        auto s = idf_status(i2s_channel_disable(channel_), "audio disable");
        if (!s.ok())
            return s;
        enabled_ = false;
    }
    if (channel_) {
        auto s = idf_status(i2s_del_channel(channel_), "audio delete");
        if (!s.ok())
            return s;
        channel_ = nullptr;
        mode_ready_ = false;
    }
    return {};
}
} // namespace smoothie_control::platform
