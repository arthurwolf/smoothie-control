#pragma once

#include "../transport/usb_device_identity.hpp"
#include "../transport/serial_consoles.hpp"
#include <algorithm>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace smoothie_control::linux_host {

struct SerialPortObservation {
    dev_t device;
    std::string serial;
};

// Do not open a tty for discovery: even a read-only open may reset a board.
inline std::optional<SerialPortObservation> observe_serial_port(const std::string& path) {
    struct stat status {};
    if (::stat(path.c_str(), &status) != 0 || !S_ISCHR(status.st_mode)) return {};
    const auto identity = usb_identity_detail::usb_device_identity("char", status.st_rdev);
    return SerialPortObservation{status.st_rdev, identity ? identity->serial : ""};
}

struct SerialScanResult {
    std::string description;
    std::string endpoint;
    std::string serial;
};

template<class Observe>
SerialScanResult describe_serial_ports(Observe observe, const std::set<dev_t>& consoles = {},
                                       const std::set<std::string>& aliases = {}) {
    std::set<dev_t> seen;
    SerialScanResult result;
    std::size_t usb_count = 0;
    const auto append = [&](const std::string& path) {
        const auto port = observe(path);
        if (!port || reserved_terminal(port->device, consoles) || !seen.insert(port->device).second) return;
        if (seen.size() > 8) return;
        if (!result.description.empty()) result.description += '\n';
        result.description += path;
        const auto& serial = port->serial;
        if (serial.empty() && path.rfind("/dev/ttyUSB", 0) != 0 && path.rfind("/dev/ttyACM", 0) != 0) return;
        ++usb_count;
        if (serial.empty()) return;
        if (serial.size() > 128 || !std::all_of(serial.begin(), serial.end(),
                [](unsigned char ch) { return ch >= 32 && ch <= 126; })) {
            result.description += " · USB serial unavailable";
            return;
        }
        result.description += " · USB " + serial;
        result.endpoint = path;
        result.serial = serial;
        constexpr std::string_view prefix = "/dev/serial/by-id/";
        for (const auto& alias : aliases) {
            if (alias.rfind(prefix, 0) != 0 || alias.size() <= prefix.size() || alias.size() > 256 ||
                alias.find('/', prefix.size()) != std::string::npos ||
                !std::all_of(alias.begin(), alias.end(), [](unsigned char c) { return c > 32 && c <= 126; }))
                continue;
            const auto stable = observe(alias);
            if (stable && stable->device == port->device && stable->serial == serial) {
                result.endpoint = alias;
                result.description += "\n" + alias;
                break;
            }
        }
    };
    append("/dev/serial0");
    for (const auto* prefix : {"/dev/ttyACM", "/dev/ttyUSB", "/dev/ttyAMA", "/dev/ttyS"}) {
        for (int i = 0; i < 64; ++i) {
            append(prefix + std::to_string(i));
            if (seen.size() > 8) return {result.description + "\nMore ports available", {}, {}};
        }
    }
    if (usb_count != 1) {
        result.endpoint.clear();
        result.serial.clear();
    }
    if (result.description.empty()) result.description = "No matching serial ports";
    return result;
}

inline SerialScanResult scan_serial_ports() {
    const auto consoles = active_serial_consoles();
    if (!consoles) return {"Serial console status unavailable", {}, {}};
    std::set<std::string> aliases;
    std::error_code error;
    std::filesystem::directory_iterator entry("/dev/serial/by-id", error), end;
    for (unsigned i = 0; i < 128 && !error && entry != end; ++i, entry.increment(error))
        aliases.insert(entry->path().string());
    return describe_serial_ports(observe_serial_port, *consoles, aliases);
}

} // namespace smoothie_control::linux_host
