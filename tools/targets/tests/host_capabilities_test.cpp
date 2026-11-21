// Checks the generated host-capability header (plan 2026-11-21 step 3). Build with -std=c++17 -Icontracts/native/include.
#include "smoothie_control/host_capabilities.hpp"
#include <cstdio>
#include <cstdlib>
using namespace smoothie_control::host;
#define EXPECT(cond) do { if (!(cond)) { std::fprintf(stderr, "FAILED %s:%d %s\n", __FILE__, __LINE__, #cond); std::exit(1); } } while (0)
template <class E> void round_trip(const std::string_view* names, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        E value{};
        EXPECT(parse(names[i], value));
        EXPECT(static_cast<std::size_t>(value) == i);
        EXPECT(to_string(value) == names[i]);
    }
    E unused{};
    EXPECT(!parse("no-such-value", unused));
    EXPECT(!parse("", unused));
}
int main() {
    round_trip<Support>(Support_names, Support_count);
    round_trip<Qualification>(Qualification_names, Qualification_count);
    round_trip<PluginRuntime>(PluginRuntime_names, PluginRuntime_count);
    round_trip<StorageKind>(StorageKind_names, StorageKind_count);
    round_trip<InputKind>(InputKind_names, InputKind_count);
    round_trip<Platform>(Platform_names, Platform_count);
    round_trip<Distribution>(Distribution_names, Distribution_count);
    EXPECT(InputKind_count <= 32);  // inputs is a 32-bit set
    Support s{};
    EXPECT(parse("board-profile", s) && s == Support::board_profile);
    HostCapabilities defaults;
    EXPECT(defaults.serial_usb == Support::unverified && defaults.plugins == PluginRuntime::unverified && defaults.inputs == 0);
    HostCapabilities pi;
    pi.inputs = input_bit(InputKind::touch) | input_bit(InputKind::evdev_encoder);
    EXPECT(has_input(pi, InputKind::touch) && has_input(pi, InputKind::evdev_encoder) && !has_input(pi, InputKind::keyboard));
    std::puts("host capabilities: ok");
    return 0;
}
