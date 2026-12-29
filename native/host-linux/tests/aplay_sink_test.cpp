#include "../src/aplay_sink.hpp"
#include <cassert>
#include <chrono>
#include <cstring>
#include <thread>
#include <unistd.h>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;
using namespace std::chrono_literals;
int main(int argc, char** argv) {
    if (argc > 1) {
        if (std::strcmp(argv[argc - 1], "hang") == 0) { for (;;) ::pause(); }
        const auto tone = platform::make_tone_pcm(Tone{440,100});
        if (!tone.ok) return 2;
        unsigned char buffer[4096];
        std::size_t total = 0;
        for (;;) {
            const auto count = ::read(STDIN_FILENO, buffer, sizeof buffer);
            if (count < 0) return 2;
            if (!count) break;
            for (std::size_t i = 0; i < std::size_t(count); ++i) {
                const auto offset = total + i;
                if (offset >= tone.value.samples.size() * 2) return 3;
                const auto value = static_cast<std::uint16_t>(static_cast<std::int16_t>(tone.value.samples[offset / 2] * 0.5));
                if (buffer[i] != ((offset % 2) ? value >> 8 : value & 0xff)) return 4;
            }
            total += std::size_t(count);
        }
        return total == 4410 ? 0 : 3;
    }
    auto pcm = platform::make_tone_pcm(Tone{440,100});
    assert(pcm.ok);
    std::atomic<bool> cancelled{false};
    assert(play_with_aplay(pcm.value, 0.5, cancelled, "/proc/self/exe", "sink").ok);
    assert(!play_with_aplay(pcm.value, -1, cancelled, "/proc/self/exe", "sink").ok);
    assert(!play_with_aplay(pcm.value, 0.5, cancelled, "/nonexistent/audio-player", "sink").ok);
    cancelled.store(true);
    assert(play_with_aplay(pcm.value, 0.5, cancelled).error.code == "cancelled");
    cancelled.store(false);
    std::thread stop([&] { std::this_thread::sleep_for(100ms); cancelled.store(true); });
    const auto start = std::chrono::steady_clock::now();
    auto result = play_with_aplay(pcm.value, 0.5, cancelled, "/proc/self/exe", "hang");
    stop.join();
    assert(!result.ok && result.error.code == "cancelled");
    assert(std::chrono::steady_clock::now() - start < 2s);
}
