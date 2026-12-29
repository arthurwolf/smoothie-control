#include "../src/pi_probe_prompt.hpp"

#include <chrono>
#include <cstdio>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;
using namespace std::chrono_literals;

static int checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main() {
    RuntimeSnapshot page;
    page.session_id = 1;
    page.screen_instance_id = 7;
    page.interface_id = "sd:cnc";
    page.screen_path = "shared/machine-v1/probing/z_plate_extra.yaml";
    page.screen_source_sha256 = std::string(64, 'a');
    const auto opened = PiProbePrompt::Stamp{} + 10s;
    const auto painted = opened + 100ms;
    const auto now = painted + 1s;
    PiProbePrompt prompt(5, page, 9, opened);
    CHECK(prompt.current(5, page, 9, now));
    CHECK(!prompt.current(6, page, 9, now));
    CHECK(!prompt.current(5, page, 10, now));
    CHECK(!prompt.current(5, page, 9, opened - 1ms));
    CHECK(!prompt.current(5, page, 9, opened + 60s));
    CHECK(prompt.current(5, page, 9, opened + 60s - 1ms));
    auto changed = page;
    changed.session_id = 2;
    CHECK(!prompt.current(5, changed, 9, now));
    changed = page;
    changed.screen_instance_id = 8;
    CHECK(!prompt.current(5, changed, 9, now));
    changed = page;
    changed.interface_id = "sd:printer";
    CHECK(!prompt.current(5, changed, 9, now));
    changed = page;
    changed.screen_path = "shared/machine-v1/probing/z_surface_extra.yaml";
    CHECK(!prompt.current(5, changed, 9, now));
    changed = page;
    changed.screen_source_sha256 = std::string(64, 'b');
    CHECK(!prompt.current(5, changed, 9, now));
    changed = page;
    changed.shutdown = true;
    CHECK(!prompt.current(5, changed, 9, now));
    changed = page;
    changed.revision++;
    CHECK(prompt.current(5, changed, 9, now));

    InputEvent key;
    key.kind = InputEvent::Kind::activate;
    key.source = InputEvent::Source::keyboard;
    CHECK(!prompt.activation(key, now, now));
    prompt.presented(painted);
    CHECK(!prompt.activation(key, painted, painted + 10ms));
    CHECK(!prompt.activation(key, opened + 1ms, painted + 10ms));
    CHECK(!prompt.activation(key, {}, now));
    CHECK(!prompt.activation(key, now + 1ms, now));
    CHECK(!prompt.activation(key, now - 500ms, now));
    CHECK(prompt.activation(key, now - 499ms, now));
    key.repeat = true;
    CHECK(!prompt.activation(key, now, now));
    key.repeat = false;
    key.source = InputEvent::Source::platform;
    CHECK(!prompt.activation(key, now, now));
    key.kind = InputEvent::Kind::key;
    key.source = InputEvent::Source::keyboard;
    key.key = "Enter";
    CHECK(!prompt.activation(key, now, now));

    InputEvent down;
    down.kind = InputEvent::Kind::pointer_down;
    down.source = InputEvent::Source::touch;
    down.id = 17;
    auto up = down;
    up.kind = InputEvent::Kind::pointer_up;
    CHECK(!prompt.activation(up, now, now));
    CHECK(!prompt.activation(down, {}, now));
    CHECK(!prompt.activation(up, now, now));
    CHECK(!prompt.activation(down, now, now));
    up.id = 18;
    CHECK(!prompt.activation(up, now + 1ms, now + 1ms));
    up.id = 17;
    CHECK(!prompt.activation(up, now + 2ms, now + 2ms));
    CHECK(!prompt.activation(down, now, now));
    auto cancel = down;
    cancel.kind = InputEvent::Kind::pointer_cancel;
    CHECK(!prompt.activation(cancel, now, now));
    CHECK(!prompt.activation(up, now + 1ms, now + 1ms));
    CHECK(!prompt.activation(down, now, now));
    CHECK(!prompt.activation(up, now - 1ms, now + 1ms));
    CHECK(!prompt.activation(down, now, now));
    prompt.presented(now + 1ms);
    CHECK(prompt.activation(up, now + 20ms, now + 20ms));
    CHECK(!prompt.activation(up, now + 30ms, now + 30ms));
    std::printf("Pi probe confirmation: %d checks passed\n", checks);
}
