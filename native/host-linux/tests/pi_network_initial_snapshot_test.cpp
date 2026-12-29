#include "../src/pi_network.hpp"
#include <cassert>

using namespace smoothie_control;
using smoothie_control::linux_host::PiNetwork;

int main() {
    PiNetwork network;
    const auto snapshot = network.snapshot();
    const auto& root = std::get<JsonValue::Object>(snapshot.data);
    assert(std::get<bool>(root.at("observation_stale").data));
    assert(std::get<std::string>(root.at("state").data) == "unknown");
    assert(std::get<std::string>(root.at("internet").data) == "unknown");
    const auto& ethernet = std::get<JsonValue::Object>(root.at("ethernet").data);
    assert(std::get<std::string>(ethernet.at("state").data) == "unknown");
    const auto& login = std::get<JsonValue::Object>(root.at("login").data);
    assert(std::get<bool>(login.at("observation_stale").data));
}
