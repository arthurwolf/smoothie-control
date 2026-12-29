#include "../src/pi_settings_record.hpp"
#include "../src/pi_orientation.hpp"
#include <cassert>
#include <cstdlib>

using namespace smoothie_control::linux_host;

static void orientation_trial() {
    using namespace std::chrono;
    char directory[] = "host-output/orientation-XXXXXX";
    assert(::mkdtemp(directory));
    PiOrientation panel(directory), other(directory);
    const auto now = steady_clock::now();
    panel.request("pi_orientation.preview", now, now, false);
    assert(!panel.rotated());
    panel.request("pi_orientation.preview", now, now, true);
    assert(panel.rotated() && !PiOrientation(directory).rotated());
    assert(!panel.update(now + seconds(14), true));
    assert(panel.update(now + seconds(15), true) && !panel.rotated());
    const auto message = [&] {
        return std::get<std::string>(std::get<smoothie_control::JsonValue::Object>(panel.state().data).at("message").data);
    };
    assert(message() == "Previous orientation restored.");
    panel.request("pi_orientation.cancel", now, now, true);
    assert(message() == "Previous orientation restored.");
    panel.request("pi_orientation.preview", now, now, true);
    panel.request("pi_orientation.cancel", now, now, true);
    assert(message() == "Reverted by operator." && !panel.rotated());
    for (const auto activation : {now + seconds(2), now + seconds(15)}) {
        panel.request("pi_orientation.preview", now, now, true);
        panel.request("pi_orientation.keep", activation, activation == now + seconds(2) ? now + seconds(1) : activation, true);
        assert(!panel.pending() && !panel.rotated());
    }
    panel.request("pi_orientation.preview", now, now, true);
    assert(panel.update(now, false) && !panel.rotated());
    panel.request("pi_orientation.preview", now, now, true);
    panel.request("pi_orientation.keep", now, now, true);
    assert(!panel.pending() && !panel.rotated());
    const auto apply = [&](PiOrientation& edit) {
        edit.request("pi_orientation.preview", now, now, true);
        edit.request("pi_orientation.keep", now + seconds(1), now + seconds(1), true);
        assert(edit.pending());
        const auto deadline = steady_clock::now() + seconds(3);
        while (!edit.update(steady_clock::now(), true) && steady_clock::now() < deadline)
            std::this_thread::sleep_for(milliseconds(1));
        assert(!edit.pending());
    };
    apply(panel);
    assert(panel.rotated() && PiOrientation(directory).rotated());
    apply(other);
    assert(!other.rotated() && PiOrientation(directory).rotated());
    apply(panel);
    assert(!panel.rotated() && !PiOrientation(directory).rotated());
    PiSettingsRecord corrupt(32, "pi-orientation");
    assert(corrupt.load(directory) && corrupt.save(directory, "future") == Publication::durable);
    PiOrientation invalid(directory);
    invalid.request("pi_orientation.preview", now, now, true);
    assert(!invalid.rotated() && !invalid.reviewing());
}

int main() {
    orientation_trial();
    char name[] = "host-output/settings-XXXXXX";
    assert(::mkdtemp(name));
    const std::string path(name);
    const auto file = path + "/config.yaml";
    PiSettingsRecord first(16384), second(16384);
    assert(first.save(path, "unexpected") == Publication::failed);
    assert(first.load(path) && !first.bytes());
    assert(second.load(path));
    assert(first.save(path, "") == Publication::durable);
    assert(second.save(path, "stale") == Publication::failed);
    assert(second.load(path) && second.bytes() && second.bytes()->empty());
    const std::string large(16384, '#');
    assert(first.save(path, large) == Publication::durable);
    assert(first.save(path, large + "#") == Publication::failed);
    assert(second.save(path, "stale") == Publication::failed);
    assert(second.load(path) && second.bytes()->size() == large.size());
    {
        PiRecordDirectory lock(path);
        assert(lock.lock());
        assert(second.save(path, "busy") == Publication::failed);
    }
    assert(second.save(path, "display.brightness: 50\n") == Publication::durable);
    assert(first.save(path, "stale") == Publication::failed);
    assert(first.load(path) && first.bytes() == second.bytes());
    // Simulate a remount with identical settings while an editor is open.
    const auto original = path + "-original";
    assert(::rename(path.c_str(), original.c_str()) == 0);
    assert(::mkdir(path.c_str(), 0700) == 0);
    PiSettingsRecord replacement(16384);
    assert(replacement.load(path));
    assert(replacement.save(path, "display.brightness: 50\n") == Publication::durable);
    assert(first.save(path, "stale after replacement") == Publication::failed);
    assert(replacement.load(path) && replacement.bytes() == second.bytes());
    assert(::unlink(file.c_str()) == 0);
    assert(::rmdir(path.c_str()) == 0);
    assert(::rename(original.c_str(), path.c_str()) == 0);
    assert(::link(file.c_str(), (path + "/other").c_str()) == 0);
    assert(second.save(path, "linked") == Publication::failed);
    assert(!first.load(path));
    assert(::unlink(file.c_str()) == 0);
    assert(first.save(path, "missing") == Publication::failed);
    assert(second.save(path, "removed") == Publication::failed);
    assert(::symlink("other", file.c_str()) == 0);
    assert(!second.load(path));
    assert(::unlink(file.c_str()) == 0);
    assert(::unlink((path + "/other").c_str()) == 0);
    assert(::rmdir(path.c_str()) == 0);
}
