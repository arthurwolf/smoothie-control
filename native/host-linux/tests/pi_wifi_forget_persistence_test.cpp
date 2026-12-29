#include "../src/sd_host.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <iterator>
#include <thread>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;
namespace fs = std::filesystem;

static std::string read(const fs::path& path) {
    std::ifstream input(path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

static void check_case(const fs::path& root, const std::string& theme, bool edit, bool fail, bool storage_failure) {
    fs::create_directories(root / "data/screens/src");
    fs::create_directories(root / "state");
    std::promise<void> release;
    auto ready = release.get_future().share();
    std::atomic<bool> entered{false};
    SdHost host([&](const std::string& operation, const JsonValue::Object&) -> JsonValue::Object {
        if (operation == "forget") {
            entered = true;
            ready.wait();
            if (fail) return {{"ok", false}, {"error", "Removal outcome unknown"}};
        }
        return {{"ok", true}, {"status", JsonValue::Object{{"state", "disconnected"}}}};
    });
    std::string error;
    assert(host.open(root.string(), (root / "state").string(), theme, error));
    assert(host.write(SettingWrite{"wifi.ssid", "Original"}).rejected.empty());
    assert(host.write(SettingWrite{"wifi.password", "old-password"}).rejected.empty());
    Origin origin;
    origin.session_id = 1;
    origin.screen_instance_id = 2;
    SettingWrite forget{"network.forget", true, origin, true};
    assert(host.write(forget).rejected.empty());
    assert(host.write(forget).rejected.empty());
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!entered && std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
    assert(entered);
    if (edit) assert(host.write(SettingWrite{"wifi.password", "new-password"}).rejected.empty());
    const auto config = root / "state/config.yaml";
    if (storage_failure) {
        fs::rename(config, root / "state/saved-config.yaml");
        fs::create_directory(config);
    }
    release.set_value();
    bool complete = false, settings_updated = false;
    while (std::chrono::steady_clock::now() < deadline) {
        settings_updated = host.poll_network().settings_changed || settings_updated;
        auto network = std::get<JsonValue::Object>(host.network_root()->data);
        auto applying = std::get_if<bool>(&network.at("forget_applying").data);
        if (applying && !*applying) { complete = true; break; }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    assert(complete);
    assert(settings_updated == !fail);
    const auto network = std::get<JsonValue::Object>(host.network_root()->data);
    const auto message = std::get<std::string>(network.at(fail ? "error" : "forget_status").data);
    const auto settings = read(storage_failure ? root / "state/saved-config.yaml" : config);
    if (fail) {
        assert(message.find("outcome unknown") != std::string::npos);
        assert(settings.find("old-password") != std::string::npos);
    } else if (edit) {
        assert(message.find("edited") != std::string::npos);
        assert(settings.find("new-password") != std::string::npos);
    } else if (storage_failure) {
        assert(message.find("could not be cleared") != std::string::npos);
        assert(settings.find("old-password") != std::string::npos);
    } else {
        assert(message.find("details cleared") != std::string::npos);
        assert(settings.find("old-password") == std::string::npos);
        assert(settings.find("Original") == std::string::npos);
        assert(host.write(SettingWrite{"wifi.ssid", "Next network"}).rejected.empty());
        const auto refreshed = std::get<JsonValue::Object>(host.network_root()->data);
        assert(std::get<std::string>(refreshed.at("forget_status").data).empty());
    }
}

int main(int argc, char** argv) {
    assert(argc == 3);
    setenv("SC_HOST_TARGET", "pi", 1);
    unsetenv("SC_HOST_EMULATED");
    const fs::path root = argv[1];
    check_case(root / "success", argv[2], false, false, false);
    check_case(root / "edited", argv[2], true, false, false);
    check_case(root / "unknown", argv[2], false, true, false);
    check_case(root / "storage", argv[2], false, false, true);
}
