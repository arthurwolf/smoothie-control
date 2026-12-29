#include "../src/pi_hostname.hpp"
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <memory>
#include <thread>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;
using namespace std::chrono_literals;

namespace smoothie_control::linux_host {
JsonValue::Object network_helper_request(const std::string&, const JsonValue::Object&) { return {}; }
}

static PiSystemObservation result(PiSystemSettingWorker& worker) {
    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (std::chrono::steady_clock::now() < deadline) {
        if (auto value = worker.take()) return *value;
        std::this_thread::sleep_for(1ms);
    }
    assert(false && "hostname worker did not return");
    return {};
}

int main() {
    PiSystemSettingWorker zone([](const std::string& operation, const JsonValue::Object& parameters) {
        assert(operation == "zone-apply" || operation == "zone-status");
        if (operation == "zone-apply") assert(parameters.at("zone") == JsonValue("Europe/Paris"));
        else assert(parameters.empty());
        return JsonValue::Object{{"ok", true}, {"zone", JsonValue::Object{
            {"active", "2026-12-26 10:00:00 +0100"}, {"saved", "Europe/Paris"}, {"synchronized", operation == "zone-apply"}}}};
    }, PiSystemSettingWorker::Field::zone);
    assert(zone.apply("Europe/Paris"));
    const auto applied = result(zone);
    assert(applied.saved == "Europe/Paris" && applied.synchronized == true);
    assert(zone.check());
    const auto observed = result(zone);
    assert(observed.active == "2026-12-26 10:00:00 +0100" && observed.synchronized == false);
    PiSystemSettingWorker normal([](const std::string& operation, const JsonValue::Object& parameters) {
        if (operation == "hostname-apply") assert(parameters.at("hostname") == JsonValue("panel"));
        return JsonValue::Object{{"ok", true}, {"hostname", JsonValue::Object{{"active", "panel"}, {"saved", "panel"}}}};
    });
    assert(normal.check());
    auto read = result(normal);
    assert(read.available && read.active == "panel" && read.saved == "panel");
    assert(normal.apply("panel"));
    read = result(normal);
    assert(read.available && read.active == "panel" && read.saved == "panel");

    PiSystemSettingWorker absent([](const std::string&, const JsonValue::Object&) {
        return JsonValue::Object{{"ok", true}, {"hostname", JsonValue::Object{{"active", "base"}, {"saved", nullptr}}}};
    });
    assert(absent.check());
    read = result(absent);
    assert(read.available && read.active == "base" && !read.saved);

    PiSystemSettingWorker rejected([](const std::string&, const JsonValue::Object&) {
        return JsonValue::Object{{"ok", false}, {"error", "Saved but not applied"}};
    });
    assert(rejected.apply("panel"));
    read = result(rejected);
    assert(!read.available && read.error == "Saved but not applied");

    PiSystemSettingWorker unknown([](const std::string&, const JsonValue::Object&) {
        return JsonValue::Object{{"error", "helper unavailable"}};
    });
    assert(unknown.apply("panel"));
    read = result(unknown);
    assert(!read.available && read.error == "Hostname outcome is uncertain; check again.");
    assert(unknown.check());
    read = result(unknown);
    assert(!read.available && read.error == "Hostname status could not be checked.");

    std::mutex mutex;
    std::condition_variable wake;
    bool entered = false, release = false;
    PiSystemSettingWorker blocked([&](const std::string&, const JsonValue::Object&) {
        std::unique_lock<std::mutex> lock(mutex);
        entered = true;
        wake.notify_one();
        wake.wait(lock, [&] { return release; });
        return JsonValue::Object{};
    });
    assert(blocked.check());
    {
        std::unique_lock<std::mutex> lock(mutex);
        assert(wake.wait_for(lock, 2s, [&] { return entered; }));
        assert(blocked.pending());
        assert(!blocked.apply("panel"));
        release = true;
    }
    wake.notify_one();
    assert(!result(blocked).available);
    assert(!blocked.pending());

    struct Gate { std::mutex mutex; std::condition_variable wake; bool entered = false, release = false; };
    auto gate = std::make_shared<Gate>();
    {
        PiSystemSettingWorker slow([gate](const std::string&, const JsonValue::Object&) {
            std::unique_lock<std::mutex> lock(gate->mutex);
            gate->entered = true;
            gate->wake.notify_all();
            gate->wake.wait(lock, [&] { return gate->release; });
            return JsonValue::Object{};
        });
        assert(slow.check());
        std::unique_lock<std::mutex> lock(gate->mutex);
        assert(gate->wake.wait_for(lock, 2s, [&] { return gate->entered; }));
    }
    {
        std::lock_guard<std::mutex> lock(gate->mutex);
        gate->release = true;
    }
    gate->wake.notify_all();
    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (gate.use_count() != 1 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(1ms);
    assert(gate.use_count() == 1);
}
