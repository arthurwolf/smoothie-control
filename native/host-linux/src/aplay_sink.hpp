#pragma once

#include "audio_worker.hpp"
#include <string>

namespace smoothie_control::linux_host {
// Executable and device are host configuration, never values from an interface pack.
Result<void> play_with_aplay(const platform::AudioPcm& pcm, double gain,
                             const std::atomic<bool>& cancelled,
                             const std::string& executable = "/usr/bin/aplay",
                             const std::string& device = "default");
}
