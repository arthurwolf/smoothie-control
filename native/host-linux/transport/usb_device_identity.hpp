#pragma once

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/sysmacros.h>

namespace smoothie_control::linux_host {

struct UsbDeviceIdentity {
    std::filesystem::path parent;
    std::string serial;
    dev_t sysfs_device;
    ino_t sysfs_inode;

    bool operator==(const UsbDeviceIdentity& other) const {
        return parent == other.parent && serial == other.serial &&
               sysfs_device == other.sysfs_device && sysfs_inode == other.sysfs_inode;
    }
};

namespace usb_identity_detail {
inline std::optional<std::string> read_usb_serial(std::istream& source) {
    // sysfs terminates the attribute with a newline. A prefix of a multiline
    // or NUL-containing identifier must never match a saved serial number.
    char buffer[258];
    source.read(buffer, sizeof buffer);
    if (source.bad() || !source.eof()) return {};
    std::string serial(buffer, static_cast<std::size_t>(source.gcount()));
    if (!serial.empty() && serial.back() == '\n') serial.pop_back();
    if (serial.empty() || serial.size() > 256 || serial.find_first_of("\r\n\0", 0, 3) != std::string::npos)
        return {};
    return serial;
}

inline std::optional<UsbDeviceIdentity> usb_device_identity(const char* device_class, dev_t number) {
    const auto key = std::to_string(major(number)) + ":" + std::to_string(minor(number));
    std::error_code error;
    auto device = std::filesystem::canonical(std::filesystem::path("/sys/dev") / device_class / key, error);
    while (!error && device != "/sys" && device != device.root_path()) {
        // A USB interface inherits its nearest device's serial, never a hub's.
        if (std::filesystem::is_regular_file(device / "idVendor", error) &&
            std::filesystem::is_regular_file(device / "idProduct", error)) {
            std::ifstream serial(device / "serial");
            const auto value = read_usb_serial(serial);
            if (!value) return {};
            struct stat parent {};
            if (stat(device.c_str(), &parent) != 0 || !S_ISDIR(parent.st_mode)) return {};
            return UsbDeviceIdentity{device, *value, parent.st_dev, parent.st_ino};
        }
        error.clear();
        device = device.parent_path();
    }
    return {};
}
} // namespace usb_identity_detail

// Resolve the opened device rather than its potentially retargeted /dev name.
inline std::optional<UsbDeviceIdentity> opened_usb_device_identity(int fd) {
    struct stat info {};
    if (fstat(fd, &info) != 0) return {};
    if (S_ISCHR(info.st_mode)) return usb_identity_detail::usb_device_identity("char", info.st_rdev);
    if (S_ISBLK(info.st_mode)) return usb_identity_detail::usb_device_identity("block", info.st_rdev);
    return {};
}

// A regular file's st_dev identifies its filesystem, not a /dev node's st_rdev.
inline std::optional<UsbDeviceIdentity> read_only_usb_file_identity(int fd) {
    struct stat info {};
    struct statvfs mount {};
    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) ||
        fstatvfs(fd, &mount) != 0 || !(mount.f_flag & ST_RDONLY)) {
        return {};
    }
    return usb_identity_detail::usb_device_identity("block", info.st_dev);
}

} // namespace smoothie_control::linux_host
