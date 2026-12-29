#include "../src/pi_probe_exit.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <string_view>
#include <thread>
#include <unistd.h>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;
using namespace std::chrono_literals;

static int checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr, "FAIL probe exit line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static bool settle(PiProbePreferences& service) {
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while (service.pending() && std::chrono::steady_clock::now() < deadline) {
        service.poll();
        if (service.pending()) std::this_thread::sleep_for(1ms);
    }
    return !service.pending();
}

int main() {
    PiProbeExit guard;
    std::optional<PiProbePreferences> service;
    CHECK(!guard.warning(service));
    auto entered = std::make_shared<std::promise<void>>();
    auto started = entered->get_future();
    std::promise<void> release;
    service.emplace("unused",
        [](const std::string&, const std::string&) {
            return Result<ProbePreferenceRecord>::success({});
        },
        [entered, gate = release.get_future().share()](const std::string&, const std::string&,
                const ProbePreferenceRecord&, const JsonValue::Object&) {
            entered->set_value();
            gate.wait();
            return Result<Bytes>::failure(sc_error("probe_settings_write_failed", "Injected storage failure"));
        });
    const auto warning = [&]() -> std::string_view {
        const char* message = guard.warning(service);
        return message ? message : "";
    };
    const std::string owner(64, 'a'), other(64, 'b');
    const auto pending = "Probe settings pending. Wait before leaving.";
    const auto unsaved = "Unsaved probe edits. Review them before leaving.";
    CHECK(warning().empty());
    service->select(owner);
    CHECK(warning() == pending);
    CHECK(settle(*service));
    CHECK(warning().empty());
    guard.capture(*service);
    const JsonValue edit = JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
        {"values", JsonValue::Object{{"slow", 35.0}}}, {"numeric", true}};
    const auto path = "shared/machine-v1/probing/z_plate_extra.yaml";
    const auto review = service->prepare(edit, path, 1);
    CHECK(review && !review->recovery);
    CHECK(guard.changed(*service) && warning() == unsaved);
    guard.capture(*service);
    CHECK(service->confirm(*review, "save").ok);
    CHECK(started.wait_for(5s) == std::future_status::ready);
    CHECK(guard.changed(*service) && warning() == pending);
    CHECK(service->session_only(2, nullptr));
    const auto session = std::get<JsonValue::Object>(guard.capture(*service).data);
    CHECK(std::get<bool>(session.at("pending").data));
    CHECK(std::get<bool>(session.at("unsaved_present").data));
    CHECK(std::get<JsonValue::Object>(session.at("unsaved").data).empty());
    CHECK(!guard.changed(*service));
    release.set_value();
    // The failed save belongs to the old selection. No completion event is
    // delivered for this session, but the pending indication must clear.
    CHECK(settle(*service));
    CHECK(!service->poll() && guard.changed(*service));
    CHECK(warning() == unsaved);
    guard.capture(*service);
    service->select(other);
    CHECK(settle(*service));
    CHECK(warning() == unsaved);
    CHECK(!service->prepare(edit, path, 1));
    service->select(owner);
    CHECK(settle(*service));
    const auto recovery = service->prepare(edit, path, 1);
    CHECK(recovery && recovery->recovery);
    CHECK(!service->confirm(*recovery, "cancel").ok && warning() == unsaved);
    CHECK(service->confirm(*recovery, "discard").ok);
    CHECK(guard.changed(*service) && warning().empty());
    guard.capture(*service);
    CHECK(!guard.changed(*service));

    // A successful explicit save must also release the block. The test
    // runner owns the empty directory used for this real disk write.
    char directory[] = "host-output/probe-exit-XXXXXX";
    CHECK(::mkdtemp(directory));
    service.emplace(directory);
    service->select(owner);
    CHECK(settle(*service));
    const auto fresh = service->prepare(edit, path, 1);
    CHECK(fresh && !fresh->recovery && warning() == unsaved);
    CHECK(service->confirm(*fresh, "save").ok && warning() == pending);
    guard.capture(*service);
    CHECK(settle(*service));
    CHECK(guard.changed(*service) && warning().empty());
    const auto stored = read_probe_preferences(directory, owner);
    CHECK(stored.ok && stored.value.bytes);
    CHECK(::unlink((std::string(directory) + "/probe-" + owner + ".bin").c_str()) == 0);
    CHECK(::rmdir(directory) == 0);
    std::printf("Pi probe exit: %d checks passed\n", checks);
}
