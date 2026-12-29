#include "../src/pi_audio_output.hpp"
#include <cassert>
#include <cstdlib>

using namespace smoothie_control::linux_host;

int main() {
    char name[] = "host-output/pi-audio-XXXXXX";
    assert(::mkdtemp(name));
    const std::string root(name);
    const auto card = root + "/card2";
    assert(::mkdir(card.c_str(), 0700) == 0);
    std::ofstream(card + "/id") << "Speaker\n";
    std::ofstream(root + "/pcm") << "02-00: headphone : capture 1\n02-01: external : playback 1 : capture 1\n";
    PiAudioOutput outputs(root, root);
    assert(outputs.playback_device() == "default");
    const auto status = [&](std::string requested) {
        return std::get<std::string>(outputs.inspect(requested).at("status").data);
    };
    assert(status("Speaker:0").find("no longer") != std::string::npos);
    assert(status("plughw:0,1").find("no longer") != std::string::npos);
    assert(status("Speaker:1") == "Saved: Speaker · device 1");
    assert(PiAudioOutput(root, root).playback_device() == "plughw:CARD=Speaker,DEV=1");
    std::ofstream(root + "/pcm") << "02-01: external : capture 1\n";
    assert(outputs.playback_device().empty());
    assert(std::get<std::string>(outputs.inspect().at("status").data) == "Saved output unavailable: Speaker:1");
    assert(::rename(card.c_str(), (root + "/card3").c_str()) == 0);
    std::ofstream(root + "/pcm") << "03-01: external : playback 1\n";
    assert(outputs.playback_device() == "plughw:CARD=Speaker,DEV=1");
    {
        PiRecordDirectory writer(root);
        assert(writer.lock());
        assert(status("default").find("busy") != std::string::npos);
    }
    assert(status("default") == "Saved: System default");
    assert(outputs.playback_device() == "default");
    std::ofstream(root + "/audio-output") << "v2 default\n";
    assert(outputs.playback_device().empty());
    assert(status("default").find("preserved") != std::string::npos);
    assert(outputs.playback_device().empty());
}
