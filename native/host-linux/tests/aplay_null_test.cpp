#include "../src/aplay_sink.hpp"
#include <cassert>
#include <cstdio>
int main(int argc, char** argv) {
    assert(argc == 2);
    const auto pcm = smoothie_control::platform::make_tone_pcm({440, 100});
    assert(pcm.ok);
    const std::atomic<bool> cancelled{false};
    const auto result = smoothie_control::linux_host::play_with_aplay(pcm.value, 0.5, cancelled, argv[1], "null");
    if (!result.ok) std::fprintf(stderr, "%s: %s\n", result.error.code.c_str(), result.error.message.c_str());
    assert(result.ok);
    std::puts("ALSA null-device playback passed");
}
