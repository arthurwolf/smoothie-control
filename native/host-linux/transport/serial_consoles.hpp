#pragma once

#include <fstream>
#include <optional>
#include <set>
#include <string>
#include <sys/sysmacros.h>
#include <sys/types.h>

namespace smoothie_control::linux_host {

// Use kernel device numbers, including when a service has a private /dev or
// the saved controller path is an alias for the console UART.
template<class Resolve>
std::optional<std::set<dev_t>> serial_consoles(std::istream& active, Resolve resolve) {
    std::set<dev_t> consoles;
    std::string name;
    while (active >> name) {
        if (name == "." || name == ".." || name.find('/') != std::string::npos) return {};
        auto device = resolve(name);
        if (!device) return {};
        consoles.insert(*device);
    }
    if (active.bad() || !active.eof()) return {};
    return consoles;
}

inline std::optional<std::set<dev_t>> active_serial_consoles() {
    std::ifstream active("/sys/class/tty/console/active");
    return serial_consoles(active, [](const std::string& name) -> std::optional<dev_t> {
        std::ifstream number("/sys/class/tty/" + name + "/dev");
        unsigned device_major, device_minor;
        char separator;
        if (!(number >> device_major >> separator >> device_minor) || separator != ':') return {};
        return makedev(device_major, device_minor);
    });
}

inline bool reserved_terminal(dev_t device, const std::set<dev_t>& consoles) {
    // Virtual terminals and /dev/tty, /dev/console and /dev/ptmx are not
    // controller ports. Real ttyS UARTs begin at major 4, minor 64.
    return (major(device) == 4 && minor(device) < 64) || major(device) == 5 || consoles.count(device);
}

} // namespace smoothie_control::linux_host
