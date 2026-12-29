#include "../src/pi_network.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <functional>
#include <thread>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;

static JsonValue::Object login(const PiNetwork& network) {
    const auto snapshot = network.snapshot();
    return std::get<JsonValue::Object>(std::get<JsonValue::Object>(snapshot.data).at("login").data);
}

static bool wait_for(PiNetwork& network, const std::function<bool(const JsonValue::Object&)>& condition) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    do {
        network.poll();
        if (condition(login(network))) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    } while (std::chrono::steady_clock::now() < deadline);
    return false;
}

int main() {
    std::atomic<bool> enabled{false}, fail_readback{false}, unreadable_account{false};
    PiNetwork network([&](const std::string& operation, const JsonValue::Object&) -> JsonValue::Object {
        if (operation == "status") return {{"ok", false}, {"error", "NetworkManager unavailable"}};
        if (operation == "login-enable" || operation == "login-disable") {
            enabled = operation == "login-enable";
            return {{"ok", true}, {"login", JsonValue::Object{{"enabled", enabled.load()}}}};
        }
        if (operation == "login-status" && unreadable_account)
            return {{"ok", true}, {"login", JsonValue::Object{{"account_error", "Login record unavailable"}, {"ssh_state", "active"}}}};
        if (operation == "login-status" && !fail_readback)
            return {{"ok", true}, {"login", JsonValue::Object{{"enabled", enabled.load()}}}};
        return {{"ok", false}, {"error", "Login record unavailable"}};
    });
    const auto is_known = [](const JsonValue::Object& value, bool expected) {
        const auto stale = value.find("observation_stale"), state = value.find("enabled");
        return stale != value.end() && state != value.end() &&
            std::get_if<bool>(&stale->second.data) && !std::get<bool>(stale->second.data) &&
            std::get_if<bool>(&state->second.data) && std::get<bool>(state->second.data) == expected;
    };
    assert(network.start("status"));
    assert(wait_for(network, [&](const auto& value) { return is_known(value, false); }));
    const auto snapshot = std::get<JsonValue::Object>(network.snapshot().data);
    assert(std::get<bool>(snapshot.at("observation_stale").data));

    assert(network.start("status"));
    assert(!network.change_pending());
    assert(network.start("login-enable", {{"password", "fixture-password"}}));
    assert(network.change_pending());
    assert(std::get<bool>(login(network).at("observation_stale").data));
    assert(wait_for(network, [&](const auto& value) { return is_known(value, true); }));
    assert(!network.change_pending());
    fail_readback = true;
    assert(network.start("login-disable"));
    assert(wait_for(network, [](const auto& value) {
        const auto error = value.find("error"), stale = value.find("observation_stale");
        return error != value.end() && stale != value.end() &&
            std::get_if<std::string>(&error->second.data) &&
            std::get<std::string>(error->second.data) == "Login record unavailable" &&
            std::get_if<bool>(&stale->second.data) && std::get<bool>(stale->second.data);
    }));
    fail_readback = false;
    assert(network.start("status"));
    assert(wait_for(network, [&](const auto& value) { return is_known(value, false); }));
    unreadable_account = true;
    assert(network.start("login-status"));
    assert(wait_for(network, [](const auto& value) {
        const auto account_stale = value.find("observation_stale"), ssh_stale = value.find("ssh_observation_stale");
        const auto service = value.find("ssh_state"), error = value.find("error");
        return account_stale != value.end() && ssh_stale != value.end() && service != value.end() && error != value.end() &&
            std::get_if<bool>(&account_stale->second.data) && std::get<bool>(account_stale->second.data) &&
            std::get_if<bool>(&ssh_stale->second.data) && !std::get<bool>(ssh_stale->second.data) &&
            std::get_if<std::string>(&service->second.data) && std::get<std::string>(service->second.data) == "active" &&
            std::get_if<std::string>(&error->second.data) && std::get<std::string>(error->second.data) == "Login record unavailable";
    }));
}
