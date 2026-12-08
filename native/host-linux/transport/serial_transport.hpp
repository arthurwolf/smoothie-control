// Linux serial transport for the machine service: USB CDC (/dev/serial/by-id/...) and header UART (/dev/ttyAMA0,
// /dev/serial0). Same event contract as the ESP32 Transport, no ESP-IDF or FreeRTOS: the host calls poll() from its loop.
#pragma once
#include "usb_device_identity.hpp"
#include <smoothie_control/contracts.hpp>
#include <functional>
#include <string>
namespace smoothie_control::linux_host {
using MachineSink = std::function<bool(MachineEvent)>;
class SerialTransport {
    MachineSink sink_;
    TransportLimits limits_;
    int fd_ = -1;
    RequestKey key_{};
    std::string device_;
    std::optional<std::string> expected_usb_serial_;
    std::optional<UsbDeviceIdentity> verified_usb_device_;
    void emit(std::variant<TransportOpened, TransportData, TransportWriteCompleted, TransportClosed, TransportError> event);
    void drop(const char* code, const char* message, bool report_error);
public:
    SerialTransport(MachineSink sink, TransportLimits limits, std::optional<std::string> expected_usb_serial = {})
        : sink_(std::move(sink)), limits_(limits), expected_usb_serial_(std::move(expected_usb_serial)) {}
    ~SerialTransport() { close_now(); }
    SerialTransport(const SerialTransport&) = delete;
    SerialTransport& operator=(const SerialTransport&) = delete;
    /// Resolves by-id symlinks, opens non-blocking and exclusive (TIOCEXCL plus flock), sets raw 8N1 at config.baud_rate.
    void open(const OpenTransport&);
    /// Writes every byte before returning (bounded by limits.write_timeout_ms), then reports TransportWriteCompleted.
    void write(const WriteBytes&);
    void close(const CloseTransport&);
    /// Reads at most limits.max_receive_work_per_turn bytes; a hang-up or I/O error closes the port and reports it.
    void poll();
    bool is_open() const { return fd_ >= 0; }
    bool matches_read_only_usb_file(int file_fd) const;
    const std::string& device() const { return device_; }
    void close_now();
};
/// Pure helper, unit-tested: baud rate to termios speed constant, 0 when unsupported.
unsigned baud_to_speed(unsigned baud);
}
