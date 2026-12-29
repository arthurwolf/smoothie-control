#include "../src/pi_profile_store.hpp"
#include <cassert>
#include <cstdlib>

using namespace smoothie_control::linux_host;

int main() {
    std::promise<smoothie_control::Result<void>> task;
    auto check = task.get_future();
    task.set_exception(std::make_exception_ptr(std::runtime_error("storage unavailable")));
    const auto failed = take_profile_result(check);
    assert(!failed.ok && failed.error.code == "machine_profile_worker_failed" && !check.valid());
    const auto serial = make_read_only_machine_profile("v2", "serial", "/dev/serial0", 115200);
    assert(serial.ok && serial.value.profile.capabilities.at("query.machine_config") &&
           serial.value.profile.capabilities.at("query.machine_config.manual_idle"));
    const auto network = make_read_only_machine_profile("v2", "http", "http://127.0.0.1", 115200);
    assert(network.ok && !network.value.profile.capabilities.count("query.machine_config"));
    const auto legacy = make_read_only_machine_profile("v1", "serial", "/dev/serial0", 115200);
    assert(legacy.ok && !legacy.value.profile.capabilities.count("query.machine_config"));
    char name[] = "host-output/profile-XXXXXX";
    assert(::mkdtemp(name));
    const std::string path(name);
    const auto file = path + "/machine.yaml";
    const std::string prefix = "version: 1\ngeneration: v1\ntransport: serial\nendpoint: /dev/";
    const auto first = prefix + "ttyFirst\n";
    const auto second = prefix + "ttySecond\n";
    PiProfileStore a, b;
    assert(!a.save(path, first).ok);
    assert(a.read(path).ok && b.read(path).ok);
    assert(!a.verify_saved(path).ok);
    const auto original = path + "-original";
    assert(::rename(path.c_str(), original.c_str()) == 0);
    assert(::mkdir(path.c_str(), 0700) == 0);
    assert(a.save(path, first).error.code == "machine_profile_changed");
    assert(::rmdir(path.c_str()) == 0);
    assert(::rename(original.c_str(), path.c_str()) == 0);
    assert(a.save(path, first).ok);
    assert(b.save(path, second).error.code == "machine_profile_changed");
    auto seen = b.read(path);
    assert(seen.ok && seen.value && seen.value->config.profile.transport.port_id == "/dev/ttyFirst");
    {
        PiRecordDirectory locked(path);
        assert(locked.lock());
        assert(!b.save(path, second).ok);
        assert(!b.verify_saved(path).ok);
    }
    assert(b.save(path, second).ok);
    assert(b.verify_saved(path).ok);
    assert(a.verify_saved(path).error.code == "machine_profile_changed");
    assert(a.save(path, first).error.code == "machine_profile_changed");
    assert(a.read(path).value->config.profile.transport.port_id == "/dev/ttySecond");
    const auto pinned = second + "usb_serial: board-one\n";
    const auto replacement = second + "usb_serial: board-two\n";
    const std::string controls = "allow_job_pause: true\nallow_job_cancel: true\nallow_software_stop: true\n";
    assert(a.save(path, pinned + controls).ok);
    assert(::rename(path.c_str(), original.c_str()) == 0);
    assert(::mkdir(path.c_str(), 0700) == 0);
    PiProfileStore other;
    assert(other.read(path).ok && other.save(path, pinned + controls).ok);
    assert(other.verify_saved(path).ok);
    assert(a.verify_saved(path).error.code == "machine_profile_changed");
    assert(a.save(path, replacement).error.code == "machine_profile_changed");
    assert(other.read(path).value->expected_usb_serial == "board-one");
    assert(::unlink(file.c_str()) == 0);
    assert(!other.verify_saved(path).ok);
    assert(::rmdir(path.c_str()) == 0);
    assert(::rename(original.c_str(), path.c_str()) == 0);
    for (const auto* key : {"allow_job_pause", "allow_job_cancel", "allow_software_stop"}) {
        const auto refused = a.save(path, replacement + key + ": true\n");
        assert(!refused.ok && refused.error.code == "controller_permissions_changed");
        const auto unchanged = a.read(path);
        assert(unchanged.ok && unchanged.value && unchanged.value->expected_usb_serial == "board-one");
    }
    const auto versioned = pinned + "firmware_version: \"build-123\"\n";
    assert(a.save(path, versioned + controls).error.code == "controller_permissions_changed");
    assert(a.save(path, versioned).ok);
    assert(a.save(path, versioned + controls).ok);
    assert(a.save(path, pinned + controls).error.code == "controller_permissions_changed");
    assert(a.read(path).value->config.profile.firmware_version == "build-123");
    assert(a.save(path, replacement).ok);
    assert(a.save(path, replacement + controls).ok);
    assert(a.save(path, first + "usb_serial: board-two\n" + controls).ok);
    const auto alias = path + "/duplicate";
    assert(::link(file.c_str(), alias.c_str()) == 0);
    assert(!a.read(path).ok && !a.save(path, first).ok);
    assert(::unlink(alias.c_str()) == 0);
    assert(::unlink(file.c_str()) == 0);
    assert(a.save(path, first).error.code == "machine_profile_changed");
    assert(::rmdir(path.c_str()) == 0);
}
