#include "../src/pi_probe_preferences.hpp"
#include "../src/pi_probe_owner.hpp"
#include <smoothie_control/probe_settings.hpp>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <fcntl.h>
#include <future>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <sys/file.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;
static int checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
static bool wait_for(PiProbePreferences& service, const std::string& field, const std::string& value) {
    for (int i = 0; i < 500; ++i) {
        service.poll();
        const auto view = std::get<JsonValue::Object>(service.view().data);
        const auto found = view.find(field);
        if (found != view.end()) {
            const auto* text = std::get_if<std::string>(&found->second.data);
            if (text && *text == value) return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    const auto view = std::get<JsonValue::Object>(service.view().data);
    const auto* current = std::get_if<std::string>(&view.at("owner").data);
    const auto* status = std::get_if<std::string>(&view.at("status").data);
    const auto activity = service.activity();
    std::fprintf(stderr, "Wait for %s=%s ended: owner=%s status=%s pending=%d "
                 "reading=%d load_queued=%d saving=%d queued_saves=%zu completion_waiting=%d\n",
                 field.c_str(), value.c_str(), current ? current->c_str() : "invalid",
                 status ? status->c_str() : "invalid", activity.pending(), activity.reading,
                 activity.load_queued, activity.saving, activity.queued_saves, activity.completion_waiting);
    return false;
}

int main() {
    MachineSnapshot snapshot;
    snapshot.connection_state = MachineSnapshot::ConnectionState::connected;
    snapshot.interface_profile.status = "ready";
    snapshot.interface_profile.probe = true;
    snapshot.capabilities = {{"probe_search", true}, {"probe_cycle", true}, {"probe_qualified_only", true}};
    snapshot.timestamp = 1;
    snapshot.tool = Measurement{};
    snapshot.tool->value = 1;
    snapshot.tool->observed_at = 1;
    snapshot.tool->validity = Measurement::Validity::known;
    MachineProfile profile;
    profile.id = "mill";
    profile.firmware_generation = MachineProfile::Generation::v1;
    ProbeControllerBinding binding{ProbeControllerBinding::Kind::usb_serial, "board-a", "build-a", 4, 4, true};
    const auto identity = probe_preference_identity(snapshot, profile, binding, 4);
    CHECK(identity.has_value());
    {
        auto state = snapshot;
        state.timestamp = 150;
        state.status_observed_at = 140;
        state.tool->observed_at = 130;
        CHECK(current_probe_tool(state, 1, 120, 159, 30));
        for (const auto* key : {"probe_cycle", "probe_search", "probe_qualified_only"}) {
            auto unqualified = state;
            unqualified.capabilities.erase(key);
            CHECK(!current_probe_tool(unqualified, 1, 120, 159, 30));
            CHECK(!probe_preference_identity(unqualified, profile, binding, 4));
            unqualified.capabilities[key] = false;
            CHECK(!current_probe_tool(unqualified, 1, 120, 159, 30));
        }
        CHECK(!current_probe_tool(state, 1, 120, 160, 30));
        CHECK(!current_probe_tool(state, 1, 130, 150, 30));
        CHECK(!current_probe_tool(state, 1, 0, 150, 30));
        CHECK(!current_probe_tool(state, 2, 120, 150, 30));
        CHECK(!current_probe_tool(state, 1, 120, 139, 30));
        state.status_observed_at = 120;
        CHECK(!current_probe_tool(state, 1, 110, 150, 30));
        state.status_observed_at.reset();
        CHECK(!current_probe_tool(state, 1, 120, 150, 30));
        state.status_observed_at = 150;
        state.tool->value = 1.5;
        CHECK(!current_probe_tool(state, 1, 120, 150, 30));
        state.tool.reset();
        CHECK(!current_probe_tool(state, 1, 120, 150, 30));
        auto malformed = binding;
        malformed.firmware_version = "build-a\r";
        CHECK(!probe_preference_identity(snapshot, profile, malformed, 4));
    }
    profile.firmware_generation = MachineProfile::Generation::unknown;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    profile.firmware_generation = MachineProfile::Generation::v1;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 0));
    CHECK(!probe_preference_identity(snapshot, profile, binding, 5));
    binding.tool_observed_generation = 3;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    binding.tool_observed_generation = 0;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    binding.tool_observed_generation = 4;
    binding.verified = false;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    binding.verified = true;
    binding.identity = "board-b";
    CHECK(probe_preference_identity(snapshot, profile, binding, 4) != identity);
    binding.identity = "board-a";
    binding.firmware_version = "build-b";
    CHECK(probe_preference_identity(snapshot, profile, binding, 4) != identity);
    profile.firmware_version = "build-a";
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    binding.firmware_version = "build-a";
    binding.firmware_version.clear();
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    binding.firmware_version = "build-a";
    snapshot.interface_profile.probe = false;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    snapshot.interface_profile.probe = true;
    snapshot.tool->observed_at = 0;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    snapshot.tool->observed_at = 2;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    snapshot.tool->observed_at = 1;
    snapshot.tool->validity = Measurement::Validity::stale;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    snapshot.tool->validity = Measurement::Validity::known;
    snapshot.tool->value = 2;
    CHECK(probe_preference_identity(snapshot, profile, binding, 4) != identity);
    snapshot.tool->value = 1.5;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    snapshot.tool->value = 256;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    snapshot.tool->value = 1;
    binding.identity = "board\na";
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    binding.identity = "board-a";
    binding.kind = ProbeControllerBinding::Kind::installation_marker;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    profile.transport.kind = TransportConfig::Kind::http;
    profile.firmware_generation = MachineProfile::Generation::v2;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    binding.identity = std::string(32, 'A');
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    binding.identity = std::string(32, 'a');
    CHECK(probe_preference_identity(snapshot, profile, binding, 4).has_value());
    snapshot.connection_state = MachineSnapshot::ConnectionState::disconnected;
    CHECK(!probe_preference_identity(snapshot, profile, binding, 4));
    char path[] = "host-output/probe-preferences-XXXXXX";
    CHECK(::mkdtemp(path) != nullptr);
    const std::string dir(path), owner(64, 'a'), other(64, 'b');
    {
        PiProbePreferences service(dir);
        auto field = [&](const char* name) {
            const auto view = std::get<JsonValue::Object>(service.view().data);
            return std::get<std::string>(view.at(name).data);
        };
        CHECK(service.session_only(0, nullptr));
        CHECK(field("status") == "Session only · no connection");
        auto state = snapshot;
        state.connection_state = MachineSnapshot::ConnectionState::connected;
        state.session_id = 1;
        state.tool.reset();
        CHECK(service.session_only(0, &state));
        CHECK(field("status") == "Session only · controller unverified");
        CHECK(service.session_only(7, &state));
        CHECK(field("status") == "Session only · no current tool reading");
        const auto initial = field("owner");
        CHECK(initial.rfind("session:", 0) == 0);
        CHECK(!service.session_only(7, &state) && field("owner") == initial);
        const JsonValue request = JsonValue::Object{{"owner", initial}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 35.0}}}, {"numeric", true}};
        CHECK(!service.write(request).ok);
        CHECK(!service.prepare(request, "shared/machine-v1/probing/z_plate_extra.yaml", 1));
        CHECK(service.session_only(8, &state) && field("owner") != initial);
        const auto reconnected = field("owner");
        state.session_id = 2;
        CHECK(service.session_only(8, &state) && field("owner") != reconnected);
        state.tool = snapshot.tool;
        CHECK(service.session_only(8, &state));
        CHECK(field("status") == "Session only · tool binding unverified");
        const auto known = field("owner");
        state.tool->value = 2;
        CHECK(service.session_only(8, &state) && field("owner") != known);
        state.interface_profile.probe = false;
        CHECK(service.session_only(8, &state));
        CHECK(field("status") == "Session only · probing unavailable");
        CHECK(!service.has_unsaved() && !service.pending());
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        CHECK(service.session_only(9, &state));
        CHECK(!service.write(request).ok && !service.pending());
    }
    {
        auto entered = std::make_shared<std::promise<void>>();
        auto release = std::make_shared<std::promise<void>>();
        auto exited = std::make_shared<std::promise<void>>();
        auto entered_future = entered->get_future();
        auto release_future = release->get_future().share();
        auto exited_future = exited->get_future();
        auto token = std::shared_ptr<int>(new int(1), [exited](int* p) { delete p; exited->set_value(); });
        auto service = std::make_unique<PiProbePreferences>(dir,
            [entered, release_future, token](const std::string&, const std::string&) {
                entered->set_value();
                release_future.wait();
                return Result<ProbePreferenceRecord>::success({});
            });
        service->select(owner);
        CHECK(entered_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
        CHECK(service->pending());
        auto closing = std::async(std::launch::async, [service = std::move(service)]() mutable { service.reset(); });
        const bool closed_without_io = closing.wait_for(std::chrono::seconds(1)) == std::future_status::ready;
        token.reset();
        release->set_value();
        closing.wait();
        CHECK(closed_without_io);
        CHECK(exited_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
    }
    {
        PiProbePreferences service(dir, [](const std::string&, const std::string&) -> Result<ProbePreferenceRecord> {
            throw std::runtime_error("injected read failure");
        });
        service.select(owner);
        bool failed = false;
        for (int i = 0; i < 500 && !failed; ++i) {
            service.poll();
            const auto view = std::get<JsonValue::Object>(service.view().data);
            const auto* status = std::get_if<std::string>(&view.at("status").data);
            failed = status && *status == "Load failed";
            if (!failed) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        CHECK(failed);
    }
    {
        PiProbePreferences service(dir, [](const std::string&, const std::string&) {
            return Result<ProbePreferenceRecord>::success(ProbePreferenceRecord{Bytes{1, 2, 3}, {}});
        });
        service.select(owner);
        bool failed = false;
        for (int i = 0; i < 500 && !failed; ++i) {
            service.poll();
            const auto view = std::get<JsonValue::Object>(service.view().data);
            const auto* status = std::get_if<std::string>(&view.at("status").data);
            failed = status && *status == "Load failed";
            if (!failed) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        CHECK(failed);
        CHECK(std::get<std::string>(std::get<JsonValue::Object>(service.view().data).at("owner").data) != owner);
    }
    const std::string file = dir + "/probe-" + owner + ".bin";
    const JsonValue::Object first{{"p_z_plate", JsonValue::Object{{"double", true}, {"slow", 25.0}}}};
    const JsonValue::Object second{{"p_z_plate", JsonValue::Object{{"double", false}, {"slow", 30.0}}}};
    const auto empty = read_probe_preferences(dir, owner);
    CHECK(empty.ok && !empty.value.bytes);
    char replacement[] = "host-output/probe-replacement-XXXXXX";
    CHECK(::mkdtemp(replacement) != nullptr);
    const auto stale_empty = save_probe_preferences(replacement, owner, empty.value, first);
    CHECK(!stale_empty.ok && stale_empty.error.code == "probe_settings_changed");
    const auto other_empty = read_probe_preferences(replacement, owner);
    CHECK(other_empty.ok && !other_empty.value.bytes);
    CHECK(save_probe_preferences(replacement, owner, other_empty.value, first).ok);
    CHECK(!read_probe_preferences(dir, "../other").ok);
    CHECK(!save_probe_preferences(dir, owner, empty.value, {{"p_z_plate", JsonValue::Object{{"slow", 22.0}}}}).ok);
    const auto saved = save_probe_preferences(dir, owner, empty.value, first);
    CHECK(saved.ok);
    const auto loaded = read_probe_preferences(dir, owner);
    CHECK(loaded.ok && loaded.value.bytes && *loaded.value.bytes == saved.value);
    const auto stale_copy = save_probe_preferences(replacement, owner, loaded.value, second);
    CHECK(!stale_copy.ok && stale_copy.error.code == "probe_settings_changed");
    const auto unchanged = read_probe_preferences(replacement, owner);
    CHECK(unchanged.ok && unchanged.value.bytes == loaded.value.bytes);
    const auto copy = std::string(replacement) + "/probe-" + owner + ".bin";
    CHECK(::unlink(copy.c_str()) == 0 && ::rmdir(replacement) == 0);
    CHECK(decode_probe_preferences(owner, *loaded.value.bytes).has_value());
    auto damaged = *loaded.value.bytes;
    damaged[damaged.size() - 1] ^= 1;
    CHECK(!decode_probe_preferences(owner, damaged));
    CHECK(!decode_probe_preferences(other, *loaded.value.bytes));
    CHECK(read_probe_preferences(dir, other).ok && !read_probe_preferences(dir, other).value.bytes);
    CHECK(!save_probe_preferences(dir, owner, empty.value, second).ok);
    const auto next = save_probe_preferences(dir, owner, loaded.value, second);
    CHECK(next.ok && next.value != saved.value);
    CHECK(!save_probe_preferences(dir, owner, loaded.value, first).ok);
    for (const bool durable : {false, true}) {
        // Keep the first publication blocked while switching controllers.
        // Run the same interleaving against the record codec and real disk.
        // This separates queue failures from a blocked fsync without relaxing
        // the five-second checks or skipping either publication path.
        struct Records {
            std::mutex mutex;
            std::map<std::string, ProbePreferenceRecord> stored;
            std::vector<std::string> writes;
        };
        auto records = std::make_shared<Records>();
        char isolated[] = "host-output/probe-switch-XXXXXX";
        CHECK(::mkdtemp(isolated) != nullptr);
        auto entered = std::make_shared<std::promise<void>>();
        auto started = entered->get_future();
        std::promise<void> release;
        PiProbePreferences service(isolated,
            [durable, records](const std::string& path, const std::string& id) {
                if (durable) return read_probe_preferences(path, id);
                std::lock_guard<std::mutex> lock(records->mutex);
                return Result<ProbePreferenceRecord>::success(records->stored[id]);
            },
            [durable, records, entered, gate = release.get_future().share(), first_save = true]
            (const std::string& path, const std::string& id, const ProbePreferenceRecord& expected,
             const JsonValue::Object& values) mutable {
                if (first_save) {
                    first_save = false;
                    entered->set_value();
                    gate.wait();
                }
                const auto started_at = std::chrono::steady_clock::now();
                std::lock_guard<std::mutex> lock(records->mutex);
                records->writes.push_back(id);
                if (durable) {
                    auto result = save_probe_preferences(path, id, expected, values);
                    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - started_at).count();
                    std::fprintf(stderr, "Disk publication %zu for %c: %lld ms, ok=%d\n",
                        records->writes.size(), id.front(), static_cast<long long>(elapsed), result.ok);
                    return result;
                }
                auto& stored = records->stored[id];
                if (stored.bytes != expected.bytes)
                    return Result<Bytes>::failure(sc_error("probe_settings_changed", "Invalid write baseline"));
                stored.bytes = encode_probe_preferences(id, values);
                if (!stored.bytes) throw std::runtime_error("invalid fixture record");
                return Result<Bytes>::success(*stored.bytes);
            });
        auto edit = [&](const std::string& id, double slow) {
            return service.write(JsonValue::Object{{"owner", id}, {"routine", "p_z_plate"},
                {"values", JsonValue::Object{{"slow", slow}}}, {"numeric", true}}).ok;
        };
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        CHECK(edit(owner, 35.0));
        CHECK(started.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
        CHECK(edit(owner, 40.0));
        service.select(other);
        CHECK(wait_for(service, "owner", other));
        const auto clean = std::get<JsonValue::Object>(service.view().data);
        CHECK(std::get<JsonValue::Object>(clean.at("unsaved").data).empty());
        CHECK(std::get<JsonValue::Object>(clean.at("values").data).empty());
        CHECK(!edit(owner, 55.0));
        CHECK(edit(other, 45.0));
        service.select(owner);
        auto waiting = service.activity();
        CHECK(waiting.load_queued && !waiting.reading && waiting.saving && waiting.queued_saves == 2);
        service.select(other);
        waiting = service.activity();
        CHECK(waiting.load_queued && !waiting.reading && waiting.saving && waiting.queued_saves == 2);
        release.set_value();
        CHECK(wait_for(service, "owner", other));
        auto reviewed = [&](double slow) {
            const auto view = std::get<JsonValue::Object>(service.view().data);
            if (!std::get<bool>(view.at("review_required").data)) return false;
            for (const auto* field : {"values", "unsaved"}) {
                const auto& routines = std::get<JsonValue::Object>(view.at(field).data);
                const auto& routine = std::get<JsonValue::Object>(routines.at("p_z_plate").data);
                if (std::get<double>(routine.at("slow").data) != slow) return false;
            }
            return true;
        };
        CHECK(reviewed(45.0));
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        CHECK(reviewed(40.0));
        CHECK(!service.pending());
        CHECK(records->writes == std::vector<std::string>({owner, owner, other}));
        if (durable) for (const auto& id : {owner, other}) {
            const auto record = std::string(isolated) + "/probe-" + id + ".bin";
            CHECK(::unlink(record.c_str()) == 0);
        }
        CHECK(::rmdir(isolated) == 0);
        std::fprintf(stderr, "Probe switch %s confirmed both owners and all three saves\n",
                     durable ? "on disk" : "in memory");
    }
    {
        // An unknown publication outcome invalidates later edits on that
        // baseline, including an edit already queued before the error arrived.
        auto calls = std::make_shared<std::atomic<int>>(0);
        auto entered = std::make_shared<std::promise<void>>();
        auto started = entered->get_future();
        std::promise<void> release;
        PiProbePreferences service(dir, read_probe_preferences,
            [calls, entered, gate = release.get_future().share()]
            (const std::string&, const std::string&, const ProbePreferenceRecord&,
             const JsonValue::Object&) -> Result<Bytes> {
                if (++*calls == 1) {
                    entered->set_value();
                    gate.wait();
                }
                throw std::runtime_error("injected save exception");
            });
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        CHECK(service.write(JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 35.0}}}, {"numeric", true}}).ok);
        CHECK(started.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
        CHECK(service.write(JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 40.0}}}, {"numeric", true}}).ok);
        CHECK(service.activity().queued_saves == 1);
        release.set_value();
        CHECK(wait_for(service, "status", "Save outcome unknown. Reconnect to review unsaved edits"));
        CHECK(calls->load() == 1 && service.has_unsaved() && !service.pending());
        service.select("");
        service.select(owner);
        CHECK(wait_for(service, "status", "Review unsaved preferences"));
        const auto view = std::get<JsonValue::Object>(service.view().data);
        const auto& drafts = std::get<JsonValue::Object>(view.at("unsaved").data);
        const auto& routine = std::get<JsonValue::Object>(drafts.at("p_z_plate").data);
        CHECK(std::get<double>(routine.at("slow").data) == 40.0 && calls->load() == 1);
        const JsonValue edit = JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 55.0}}}, {"numeric", true}};
        const std::string path = "shared/machine-v1/probing/z_plate_extra.yaml";
        CHECK(!service.prepare(edit, "shared/machine-v1/probing/z_surface_extra.yaml", 1));
        CHECK(!service.prepare(edit, path, 256));
        const auto review = service.prepare(edit, path, 1);
        CHECK(review && review->recovery && review->dialog.choices.front().id == "cancel");
        CHECK(review->dialog.text.find("Slow feed 30 mm/min") != std::string::npos);
        CHECK(review->dialog.text.find("Slow feed 40 mm/min") != std::string::npos);
        CHECK(review->dialog.text.find("Slow feed 55 mm/min") == std::string::npos);
        CHECK(!service.confirm(*review, "cancel").ok && service.has_unsaved());
        CHECK(service.confirm(*review, "discard").ok && !service.has_unsaved());
        CHECK(!service.confirm(*review, "save").ok && calls->load() == 1);
        const auto save = service.prepare(edit, path, 1);
        CHECK(save && !save->recovery && save->dialog.text.find("Slow feed 55 mm/min") != std::string::npos);
        CHECK(wait_for(service, "status", "Session edits not saved"));
        CHECK(service.has_unsaved() && !service.pending());
        CHECK(!service.confirm(*save, "cancel").ok && calls->load() == 1);
        CHECK(!service.confirm(*save, "discard").ok && calls->load() == 1);
        service.select(other);
        CHECK(!service.has_unsaved());
        CHECK(!service.confirm(*save, "save").ok && calls->load() == 1);
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        CHECK(!service.confirm(*save, "save").ok && calls->load() == 1);
        const auto fresh = service.prepare(edit, path, 1);
        CHECK(fresh && !service.pending());
        CHECK(service.confirm(*fresh, "save").ok);
        CHECK(wait_for(service, "status", "Save outcome unknown. Reconnect to review unsaved edits"));
        CHECK(calls->load() == 2);
    }
    {
        // A conflict on a full catalogue must not produce an oversized dialog
        // or silently reapply every routine when only one was reviewed.
        auto entered = std::make_shared<std::promise<void>>();
        auto started = entered->get_future();
        std::promise<void> release;
        auto attempts = std::make_shared<std::atomic<int>>(0);
        PiProbePreferences service(dir,
            [](const std::string&, const std::string&) { return Result<ProbePreferenceRecord>::success({}); },
            [entered, attempts, gate = release.get_future().share()]
            (const std::string&, const std::string& id, const ProbePreferenceRecord&, const JsonValue::Object& values) {
                if (++*attempts == 1) {
                    entered->set_value();
                    gate.wait();
                    return Result<Bytes>::failure(sc_error("probe_settings_changed", "Injected conflict"));
                }
                if (values.size() != 1 || !values.count("p_angled_corner"))
                    throw std::runtime_error("Unreviewed routine was written");
                return Result<Bytes>::success(encode_probe_preferences(id, values).value());
            });
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        auto edit = [&](std::string key) {
            return JsonValue::Object{{"owner", owner}, {"routine", "p_" + key}, {"numeric", true},
                {"values", JsonValue::Object{{"target", 45.0}, {"tolerance", 0.25}, {"spread", 0.1},
                    {"slow", 35.0}, {"double", true}, {"check", true}, {"reads", 3.0},
                    {"history", false}, {"uncertainty", true}, {"protected", true},
                    {"progressive", true}, {"measure", false}}}};
        };
        CHECK(service.write(edit("z_plate")).ok);
        CHECK(started.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
        for (const auto& descriptor : probe::catalogue)
            CHECK(service.write(edit(std::string(descriptor.key))).ok);
        service.select("");
        service.select(owner);
        release.set_value();
        CHECK(wait_for(service, "status", "Review unsaved preferences"));
        auto draft_count = [&] {
            const auto view = std::get<JsonValue::Object>(service.view().data);
            return std::get<JsonValue::Object>(view.at("unsaved").data).size();
        };
        CHECK(draft_count() == std::size(probe::catalogue));
        const auto angle = service.prepare(edit("angled_corner"), "shared/machine-v1/probing/angled_corner_extra.yaml", 3);
        CHECK(angle && angle->dialog.text.size() < 4096 && angle->recovery == "p_angled_corner");
        CHECK(angle->dialog.text.find("Included angle target 45°") != std::string::npos);
        CHECK(angle->dialog.text.find("Tolerance ± 0.25°") != std::string::npos);
        CHECK(angle->dialog.text.find("Maximum spread 0.1 mm") != std::string::npos);
        CHECK(!service.resolve_review(owner, angle->token, true).ok);
        CHECK(service.confirm(*angle, "save").ok);
        CHECK(!service.confirm(*angle, "save").ok);
        CHECK(!service.write(edit("z_plate")).ok);
        CHECK(wait_for(service, "status", "Review unsaved preferences"));
        CHECK(draft_count() + 1 == std::size(probe::catalogue) && attempts->load() == 2);
        const auto plate = service.prepare(edit("z_plate"), "shared/machine-v1/probing/z_plate_extra.yaml", 3);
        CHECK(plate && plate->recovery == "p_z_plate");
        CHECK(plate->dialog.text.find("Origin Z target 45 mm") != std::string::npos);
        CHECK(service.confirm(*plate, "discard").ok);
        CHECK(draft_count() + 2 == std::size(probe::catalogue) && attempts->load() == 2);
    }
    {
        PiProbePreferences service(dir);
        auto review_token = [&] {
            return std::get<std::string>(std::get<JsonValue::Object>(service.view().data).at("review_token").data);
        };
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        CHECK(service.write(JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 35.0}}}, {"numeric", true}}).ok);
        CHECK(service.write(JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 40.0}}}, {"numeric", true}}).ok);
        service.select(other);
        CHECK(wait_for(service, "owner", other));
        CHECK(service.has_unsaved());
        CHECK(!service.write(JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 45.0}}}, {"numeric", true}}).ok);
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        const auto view = std::get<JsonValue::Object>(service.view().data);
        const auto stored = std::get<JsonValue::Object>(view.at("values").data);
        const auto routine = std::get<JsonValue::Object>(stored.at("p_z_plate").data);
        CHECK(std::get<double>(routine.at("slow").data) == 40.0);
        CHECK(std::get<bool>(view.at("review_required").data));
        CHECK(!service.resolve_review(other, review_token(), true).ok);
        CHECK(!service.resolve_review(owner, "stale", true).ok);
        CHECK(service.resolve_review(owner, review_token(), true).ok);
        CHECK(wait_for(service, "status", "Saved"));
        CHECK(!service.has_unsaved());
        const auto before_conflict = read_probe_preferences(dir, owner);
        CHECK(before_conflict.ok && before_conflict.value.bytes);
        const auto external = save_probe_preferences(dir, owner, before_conflict.value, first);
        CHECK(external.ok);
        const JsonValue request = JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 45.0}}}, {"numeric", true}};
        CHECK(service.write(request).ok);
        CHECK(wait_for(service, "status", "Storage changed. Reconnect to review unsaved edits"));
        const auto conflict_view = std::get<JsonValue::Object>(service.view().data);
        CHECK(!std::get<bool>(conflict_view.at("retry").data));
        CHECK(!service.write(request).ok);
        const auto preserved = read_probe_preferences(dir, owner);
        CHECK(preserved.ok && preserved.value.bytes && *preserved.value.bytes == external.value);
        service.select("");
        service.select(other);
        CHECK(wait_for(service, "owner", other));
        const auto other_view = std::get<JsonValue::Object>(service.view().data);
        CHECK(std::get<JsonValue::Object>(other_view.at("unsaved").data).empty());
        CHECK(!service.resolve_review(owner, "stale", true).ok);
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        const auto review = std::get<JsonValue::Object>(service.view().data);
        CHECK(std::get<bool>(review.at("review_required").data));
        const auto drafts = std::get<JsonValue::Object>(review.at("unsaved").data);
        CHECK(std::get<double>(std::get<JsonValue::Object>(drafts.at("p_z_plate").data).at("slow").data) == 45.0);
        CHECK(!service.write(request).ok);
        const auto old_token = review_token();
        service.select("");
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        CHECK(!service.resolve_review(owner, old_token, true).ok);
        CHECK(service.resolve_review(owner, review_token(), true).ok);
        CHECK(wait_for(service, "status", "Saved"));
        const auto reapplied = read_probe_preferences(dir, owner);
        CHECK(reapplied.ok && reapplied.value.bytes && *reapplied.value.bytes != external.value);
        const auto newer = save_probe_preferences(dir, owner, reapplied.value, second);
        CHECK(newer.ok);
        CHECK(service.write(request).ok);
        CHECK(wait_for(service, "status", "Storage changed. Reconnect to review unsaved edits"));
        service.select("");
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        CHECK(service.resolve_review(owner, review_token(), false).ok);
        CHECK(!service.has_unsaved());
        CHECK(!service.resolve_review(owner, review_token(), true).ok);
        const auto discarded = read_probe_preferences(dir, owner);
        CHECK(discarded.ok && discarded.value.bytes && *discarded.value.bytes == newer.value);
        const auto third_party = save_probe_preferences(dir, owner, discarded.value, first);
        CHECK(third_party.ok && service.write(request).ok);
        CHECK(wait_for(service, "status", "Storage changed. Reconnect to review unsaved edits"));
        service.select("");
        service.select(owner);
        CHECK(wait_for(service, "owner", owner));
        const auto after_review = save_probe_preferences(dir, owner, ProbePreferenceRecord{third_party.value, discarded.value.directory}, second);
        CHECK(after_review.ok && service.resolve_review(owner, review_token(), true).ok);
        CHECK(wait_for(service, "status", "Storage changed. Reconnect to review unsaved edits"));
        const auto still_external = read_probe_preferences(dir, owner);
        CHECK(still_external.ok && still_external.value.bytes && *still_external.value.bytes == after_review.value);
    }
    {
        auto entered = std::make_shared<std::promise<void>>();
        auto release = std::make_shared<std::promise<void>>();
        auto result = std::make_shared<std::promise<bool>>();
        auto exited = std::make_shared<std::promise<void>>();
        auto entered_future = entered->get_future();
        auto release_future = release->get_future().share();
        auto result_future = result->get_future();
        auto exited_future = exited->get_future();
        auto token = std::shared_ptr<int>(new int(1), [exited](int* p) { delete p; exited->set_value(); });
        auto service = std::make_unique<PiProbePreferences>(dir, read_probe_preferences,
            [entered, release_future, result, token](const std::string& path, const std::string& id,
                                             const ProbePreferenceRecord& expected, const JsonValue::Object& values) {
                entered->set_value();
                release_future.wait();
                auto saved = save_probe_preferences(path, id, expected, values);
                result->set_value(saved.ok);
                return saved;
            });
        service->select(owner);
        bool ready = false;
        for (int i = 0; i < 500 && !ready; ++i) {
            service->poll();
            const auto view = std::get<JsonValue::Object>(service->view().data);
            const auto* current = std::get_if<std::string>(&view.at("owner").data);
            ready = current && *current == owner;
            if (!ready) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        CHECK(ready);
        CHECK(service->write(JsonValue::Object{{"owner", owner}, {"routine", "p_z_plate"},
            {"values", JsonValue::Object{{"slow", 45.0}}}, {"numeric", true}}).ok);
        CHECK(entered_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
        CHECK(service->pending());
        service.reset();
        token.reset();
        const auto before_new_session = read_probe_preferences(dir, owner);
        CHECK(before_new_session.ok && before_new_session.value.bytes);
        const auto new_session = save_probe_preferences(dir, owner, before_new_session.value, first);
        CHECK(new_session.ok && new_session.value != *before_new_session.value.bytes);
        release->set_value();
        CHECK(result_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready && !result_future.get());
        CHECK(exited_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
        const auto preserved = read_probe_preferences(dir, owner);
        CHECK(preserved.ok && preserved.value.bytes && *preserved.value.bytes == new_session.value);
    }
    const auto after_service = read_probe_preferences(dir, owner);
    CHECK(after_service.ok && after_service.value.bytes);
    const int corrupt = ::open(file.c_str(), O_WRONLY | O_CLOEXEC);
    const auto offset = static_cast<off_t>(after_service.value.bytes->size() - 1);
    const std::uint8_t changed = after_service.value.bytes->back() ^ 1;
    CHECK(corrupt >= 0 && ::pwrite(corrupt, &changed, 1, offset) == 1);
    CHECK(!read_probe_preferences(dir, owner).ok && !save_probe_preferences(dir, owner, after_service.value, first).ok);
    const auto original = after_service.value.bytes->back();
    CHECK(::pwrite(corrupt, &original, 1, offset) == 1 && ::close(corrupt) == 0);
    const int lock = ::open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    CHECK(lock >= 0 && ::flock(lock, LOCK_EX | LOCK_NB) == 0);
    const auto busy = save_probe_preferences(dir, owner, after_service.value, first);
    CHECK(!busy.ok && busy.error.code == "probe_settings_busy");
    CHECK(::close(lock) == 0);
    const int fd = ::open(file.c_str(), O_WRONLY | O_TRUNC | O_CLOEXEC);
    CHECK(fd >= 0 && ::write(fd, "bad", 3) == 3 && ::close(fd) == 0);
    CHECK(!read_probe_preferences(dir, owner).ok && !save_probe_preferences(dir, owner, after_service.value, first).ok);
    const int verify = ::open(file.c_str(), O_RDONLY | O_CLOEXEC);
    char data[3]{};
    CHECK(verify >= 0 && ::read(verify, data, sizeof data) == 3 && ::close(verify) == 0 && std::string(data, 3) == "bad");
    CHECK(::unlink(file.c_str()) == 0 && ::symlink("missing", file.c_str()) == 0);
    CHECK(!read_probe_preferences(dir, owner).ok && !save_probe_preferences(dir, owner, empty.value, first).ok);
    CHECK(::unlink(file.c_str()) == 0 && ::mkfifo(file.c_str(), 0600) == 0);
    CHECK(!read_probe_preferences(dir, owner).ok && !save_probe_preferences(dir, owner, empty.value, first).ok);
    CHECK(::unlink(file.c_str()) == 0 && ::rmdir(dir.c_str()) == 0);
    CHECK(!read_probe_preferences(dir, owner).ok);
    std::printf("Pi probe preference storage: %d checks passed\n", checks);
}
