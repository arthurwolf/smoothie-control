#include "../src/machine_profile.hpp"
#include "../src/pi_travel_store.hpp"
#include "../src/pi_travel_form.hpp"
#include "../src/pi_travel_editor.hpp"
#include <cstdlib>
#include <cstdio>
#include <cassert>
#include <chrono>
#include <string>
#include <thread>
using namespace smoothie_control;
using namespace smoothie_control::linux_host;

static Result<SavedMachineProfile> decode(const std::string& value) {
    return decode_machine_profile(Bytes(value.begin(), value.end()));
}

static void check_editor(const SavedMachineProfile& profile, const std::string& path) {
    TravelEditor editor(path);
    auto disabled = profile;
    disabled.config.profile.capabilities["query.homing"] = false;
    assert(!disabled.enabled("query.homing") && !disabled.enabled("missing"));
    assert(profile.enabled("query.homing"));
    editor.select(disabled);
    assert(!editor.pending() && !std::get<bool>(editor.state().at("writable").data));
    auto settle = [&](const char* phase) {
        assert(editor.pending());
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (std::chrono::steady_clock::now() < deadline) {
            if (editor.poll()) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if (editor.poll()) return;
        std::fprintf(stderr, "Travel editor still pending after 10 s during %s\n", phase);
        std::abort();
    };
    editor.select(profile);
    settle("initial read");
    const auto revision = std::get<std::string>(editor.state().at("revision").data);
    const auto form = revision + "\n-50\n0\n600\n" + std::string(6, '\n') + "-90\n90\n60\n" + std::string(6, '\n');
    editor.review(form);
    assert(std::get<bool>(editor.state().at("reviewing").data));
    editor.commit("wrong");
    assert(!std::get<bool>(editor.state().at("pending").data));
    assert(editor.cancel_review());
    editor.commit(revision);
    assert(!TravelStore::read(path, profile).value.travel);
    editor.review(form);
    editor.commit(revision);
    settle("confirmed save");
    MachineSnapshot snapshot;
    snapshot.session_id = 4;
    snapshot.connection_state = MachineSnapshot::ConnectionState::connected;
    snapshot.status_observed_at = 110;
    snapshot.axes["x"] = {0, "mm", 110, Measurement::Validity::known};
    snapshot.status_machine_axes["x"] = {1, "mm", 110, Measurement::Validity::known};
    snapshot.status_machine_axes["a"] = {0, "degree", 109, Measurement::Validity::known};
    snapshot.homed["x"] = "known_homed";
    const auto at = std::chrono::steady_clock::now();
    const auto expires = at + std::chrono::milliseconds(profile.config.telemetry_policy.stale_after_ms);
    assert(editor.observe(&snapshot, at, at));
    assert(std::get<std::string>(editor.state().at("position").data) ==
           "Outside saved limits: X\nNo machine position: A\nHoming unconfirmed: A");
    snapshot.status_machine_axes["x"].value = -50;
    snapshot.status_machine_axes["a"].observed_at = 110;
    snapshot.homed["a"] = "known_homed";
    assert(editor.observe(&snapshot, at, at));
    assert(std::get<std::string>(editor.state().at("position").data) ==
           "Last reported machine positions within saved limits");
    assert(!editor.expire_position(expires - std::chrono::milliseconds(1)));
    assert(editor.expire_position(expires));
    assert(std::get<std::string>(editor.state().at("position").data) == "Machine position unavailable");
    assert(!editor.observe(&snapshot, at, expires));
    assert(!editor.observe(&snapshot, expires, at));
    assert(!editor.observe(&snapshot, std::nullopt, at));
    snapshot.status_machine_axes["x"].validity = Measurement::Validity::stale;
    assert(editor.observe(&snapshot, expires, expires));
    assert(std::get<std::string>(editor.state().at("position").data) == "No machine position: X");
    assert(editor.observe(nullptr, std::nullopt, expires));
    assert(std::get<std::string>(editor.state().at("position").data) == "Machine position unavailable");
    assert(TravelStore::read(path, profile).value.travel);
    editor.review(form);
    assert(!std::get<bool>(editor.state().at("reviewing").data));
    editor.refresh();
    auto replacement = profile;
    replacement.expected_usb_serial = "other";
    editor.select(replacement);
    settle("retiring previous controller");
    settle("replacement controller read");
    assert(!std::get<bool>(editor.state().at("writable").data));
    assert(std::get<std::string>(editor.state().at("summary").data).empty());
}

static void check_travel_storage(const SavedMachineProfile& profile, std::string source) {
    char name[] = "host-output/travel-XXXXXX";
    assert(::mkdtemp(name));
    const std::string path(name);
    const auto file = path + "/travel.yaml";
    check_editor(profile, path);
    assert(::unlink(file.c_str()) == 0);
    const Bytes initial(source.begin(), source.end());
    const auto missing = TravelStore::read(path, profile);
    assert(missing.ok && !missing.value.travel);
    const auto original = path + "-original";
    assert(::rename(path.c_str(), original.c_str()) == 0);
    assert(::mkdir(path.c_str(), 0700) == 0);
    assert(TravelStore::save(path, profile, missing.value.revision, initial).error.code == "travel_changed");
    assert(::rmdir(path.c_str()) == 0);
    assert(::rename(original.c_str(), path.c_str()) == 0);
    const auto stored = TravelStore::save(path, profile, missing.value.revision, initial);
    assert(stored.ok && stored.value.travel);
    auto pinned = profile;
    pinned.config.profile.firmware_version = "release 1.2";
    auto newer = pinned;
    newer.config.profile.firmware_version = "release 1.3";
    const auto first_pin = TravelStore::read(path, pinned);
    const auto second_pin = TravelStore::read(path, newer);
    assert(first_pin.ok && !first_pin.value.travel && second_pin.ok && !second_pin.value.travel);
    assert(!decode_pi_travel(initial, pinned).ok);
    const TravelDraft draft{{"x", {"-30", "0", "600"}}, {"a", {"-90", "90", "60"}}};
    const auto limits = encode_travel_draft(pinned, draft);
    assert(limits.ok && !decode_pi_travel(limits.value, newer).ok && !decode_pi_travel(limits.value, profile).ok);
    assert(!TravelStore::save(path, pinned, second_pin.value.revision, limits.value).ok);
    const auto published = TravelStore::save(path, pinned, first_pin.value.revision, limits.value);
    assert(published.ok && published.value.travel);
    assert(!TravelStore::read(path, newer).value.travel);
    const auto restored = TravelStore::read(path, pinned);
    assert(restored.ok && restored.value.travel && restored.value.travel->machine_limits.at("x").min == -30);
    assert(TravelStore::read(path, profile).value.revision.document == initial);
    const auto& filename = published.value.revision.filename;
    assert(filename.rfind("travel-", 0) == 0 && filename.size() == 76 && filename.find('/') == std::string::npos);
    assert(::unlink((path + "/" + filename).c_str()) == 0);
    source.replace(source.find("-50"), 3, "-45");
    const Bytes update(source.begin(), source.end());
    assert(!TravelStore::save(path, profile, missing.value.revision, update).ok);
    auto other = profile;
    other.expected_usb_serial = "replacement";
    assert(!TravelStore::read(path, other).ok);
    const int lock = ::open(name, O_DIRECTORY | O_RDONLY);
    assert(lock >= 0 && ::flock(lock, LOCK_EX | LOCK_NB) == 0);
    assert(!TravelStore::save(path, profile, stored.value.revision, update).ok);
    assert(::close(lock) == 0);
    assert(TravelStore::save(path, profile, stored.value.revision, update).ok);
    assert(!TravelStore::save(path, profile, stored.value.revision, initial).ok);
    auto latest = TravelStore::read(path, profile);
    assert(latest.ok && latest.value.travel && latest.value.revision.document == update);
    assert(!TravelStore::save(path, profile, latest.value.revision, Bytes{}).ok);
    assert(latest.value.travel->machine_limits.at("x").min == -45);
    assert(::unlink(file.c_str()) == 0);
    assert(::mkfifo(file.c_str(), 0600) == 0);
    assert(!TravelStore::read(path, profile).ok);
    assert(!TravelStore::save(path, profile, missing.value.revision, initial).ok);
    assert(::unlink(file.c_str()) == 0);
    assert(::symlink("missing", file.c_str()) == 0);
    assert(!TravelStore::save(path, profile, missing.value.revision, initial).ok);
    assert(::unlink(file.c_str()) == 0);
    assert(::rmdir(name) == 0);
}

int main() {
    const std::string prefix = "version: 1\ngeneration: v1\ntransport: serial\nendpoint: /dev/ttyUSB0\n";
    const auto configured = decode(prefix + "axes: XA\nusb_serial: fixture\nobserve_endstops: true\n");
    assert(configured.ok);
    const std::string travel =
        "version: 1\nframe: machine\ngeneration: v1\nusb_serial: fixture\naxes:\n"
        "  X: {unit: mm, min: -50, max: 0, max_feed_rate: 600}\n"
        "  A: {unit: degree, min: -90, max: 90, max_feed_rate: 60}\n";
    const auto record = decode_pi_travel(Bytes(travel.begin(), travel.end()), configured.value);
    assert(record.ok && record.value.machine_limits.at("x").min == -50 &&
           record.value.machine_limits.at("a").max_feed_rate == 60);
    assert(configured.value.config.profile.axis_limits.empty());
    TravelDraft draft{{"x", {"-50", "0", "600"}}, {"a", {"-90", "90", "60"}}};
    auto encoded_travel = encode_travel_draft(configured.value, draft);
    assert(encoded_travel.ok);
    auto decoded_travel = decode_pi_travel(encoded_travel.value, configured.value);
    assert(decoded_travel.ok && decoded_travel.value.machine_limits.at("a").min == -90);
    for (const auto* bad : {"", "-", "3e3", "0.0000001", "1.2.3", "nan", "60}\nextra: true"}) {
        draft.at("a")[2] = bad;
        assert(!encode_travel_draft(configured.value, draft).ok);
    }
    draft.at("a")[2] = "0.000001";
    assert(encode_travel_draft(configured.value, draft).ok);
    draft.erase("x");
    assert(!encode_travel_draft(configured.value, draft).ok);
    check_travel_storage(configured.value, travel);
    const auto rejects = [&](std::string key, std::string replacement) {
        std::string changed = travel;
        changed.replace(changed.find(key), key.size(), replacement);
        assert(!decode_pi_travel(Bytes(changed.begin(), changed.end()), configured.value).ok);
    };
    rejects("version: 1", "version: 2");
    rejects("machine", "work");
    rejects("fixture", "replacement");
    rejects("generation: v1", "generation: v2");
    rejects("degree", "mm");
    rejects("  A:", "  Y:");
    rejects("-50", "0");
    rejects("-50", "1");
    rejects("600", "0");
    rejects("600", "1000000001");
    rejects("600", "true");
    rejects("600", "600, extra: 1");
    const auto legacy = decode(prefix);
    assert(legacy.ok && !decode_pi_travel(Bytes(travel.begin(), travel.end()), legacy.value).ok);
    assert(legacy.ok && !legacy.value.config.profile.capabilities.count("stop"));
    assert(!legacy.value.config.profile.capabilities.count("job.cancel"));
    assert(!decode(prefix + "allow_job_cancel: true\n").ok);
    assert(!decode(prefix + "usb_serial: panel-serial\nallow_job_cancel: maybe\n").ok);
    assert(!decode("version: 1\ngeneration: v2\ntransport: serial\nendpoint: /dev/ttyUSB0\n"
                   "usb_serial: panel-serial\nallow_job_cancel: true\n").ok);
    const auto cancel = encode_machine_profile_form("v1\nserial\n/dev/ttyUSB0\n115200\npanel-serial\nXYZ\noff\noff\n\noff\non");
    assert(cancel.ok && decode(cancel.value).ok && decode(cancel.value).value.config.profile.capabilities.at("job.cancel"));
    const auto enabled = decode(prefix + "usb_serial: panel-serial\nallow_software_stop: true\n");
    assert(enabled.ok && enabled.value.config.profile.capabilities.at("stop"));
    assert(!decode(prefix + "allow_software_stop: true\n").ok);
    assert(!decode(prefix + "usb_serial: panel-serial\nallow_software_stop: maybe\n").ok);
    assert(!decode("version: 1\ngeneration: v2\ntransport: serial\nendpoint: /dev/ttyUSB0\n"
                   "usb_serial: panel-serial\nallow_software_stop: true\n").ok);
    const auto form = encode_machine_profile_form("v1\nserial\n/dev/ttyUSB0\n115200\npanel-serial\nXYZ\noff\noff\n\non");
    assert(form.ok && decode(form.value).ok && decode(form.value).value.config.profile.capabilities.at("stop"));
    assert(!decode(form.value).value.config.profile.capabilities.count("job.cancel"));
    const auto old_form = encode_machine_profile_form("v1\nserial\n/dev/ttyUSB0\n115200\npanel-serial\nXYZ\noff\noff\n");
    assert(old_form.ok && !decode(old_form.value).value.config.profile.capabilities.count("stop"));
    assert(!encode_machine_profile_form("v1\nserial\n/dev/ttyUSB0\n115200\npanel-serial\nXYZ\noff\noff\n\nmaybe").ok);

    // Validate the same form independently of the UI authorization boundary.
    const auto valid_form = [](const std::string& value) {
        const auto encoded = encode_machine_profile_form(value);
        return encoded.ok && decode(encoded.value).ok;
    };
    const std::string serial = "v1\nserial\n/dev/ttyFixture\n\n\nXYZ\noff\noff\n\noff";
    const std::string network = "v2\nhttp\nhttp://127.0.0.1:1\n\n\nXYZ\noff\noff\n"
                                "626f1b82d25d354c2080f7ca681e0855\noff";
    assert(valid_form(serial));
    assert(valid_form(network));
    for (const auto& form : {serial, network}) {
        const auto pinned = encode_machine_profile_form(form + "\noff\nrelease 2.0+build-1");
        assert(pinned.ok);
        auto parsed = decode(pinned.value);
        assert(parsed.ok && parsed.value.config.profile.firmware_version == "release 2.0+build-1");
        assert(valid_form(form + "\noff\n"));
        assert(!valid_form(form + "\noff\nversion,other"));
        assert(!valid_form(form + "\noff\n version"));
        assert(!valid_form(form + "\noff\nversion\nextra"));
        assert(!valid_form(form + "\noff\n" + std::string(129, 'a')));
        assert(valid_form(form + "\noff\n" + std::string(128, 'a')));
    }
    assert(!decode(prefix + "firmware_version: 12\n").ok);
    assert(!decode(prefix + "firmware_version: \"\"\n").ok);
    assert(!valid_form("v1\nserial\ninvalid\n\n\nXYZ\noff\noff\n\noff"));
    assert(!valid_form("v1\nserial\n/dev/ttyFixture\n\n\nXX\noff\noff\n\noff"));
    assert(!valid_form("v1\nserial\n/dev/ttyFixture\n\n\n\non\noff\n\noff"));
    assert(!valid_form("v1\nserial\n/dev/ttyFixture\n\n\nXYZ\noff\non\n\noff"));
    assert(!valid_form("v2\nserial\n/dev/ttyFixture\n\nfixture-usb\nXYZ\noff\non\n\noff"));
    assert(!valid_form(network.substr(0, network.size() - 5) + "Z\noff"));
    assert(!valid_form(serial + "\nextra"));
    assert(!decode("version: 2\ngeneration: v1\ntransport: serial\nendpoint: /dev/ttyFixture\n").ok);
}
