#include "serial_transport.hpp"
#include <cerrno>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <poll.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <termios.h>
#include <unistd.h>
namespace smoothie_control::linux_host {
namespace {
std::uint64_t now_ms() {
    return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
ScError errno_error(const char* code, const char* what) {
    auto e = sc_error(code, std::string(what) + ": " + std::strerror(errno));
    e.retryable = true;
    return e;
}
std::optional<std::string> opened_usb_serial(int fd) {
    struct stat info {};
    if (fstat(fd, &info) != 0 || !S_ISCHR(info.st_mode)) return {};
    const auto key = std::to_string(major(info.st_rdev)) + ":" + std::to_string(minor(info.st_rdev));
    std::error_code error;
    auto device = std::filesystem::canonical(std::filesystem::path("/sys/dev/char") / key, error);
    while (!error && device != "/sys" && device != device.root_path()) {
        // The nearest USB device ancestor owns the serial number. Do not
        // continue to a hub if that device has no serial attribute.
        if (std::filesystem::is_regular_file(device / "idVendor", error) &&
            std::filesystem::is_regular_file(device / "idProduct", error)) {
            std::ifstream serial(device / "serial");
            char line[257]{};
            if (!serial.getline(line, sizeof line) || !*line) return {};
            return std::string(line);
        }
        error.clear();
        device = device.parent_path();
    }
    return {};
}
}
unsigned baud_to_speed(unsigned baud) {
    switch (baud) {
    case 9600: return B9600; case 19200: return B19200; case 38400: return B38400; case 57600: return B57600;
    case 115200: return B115200; case 230400: return B230400; case 460800: return B460800; case 921600: return B921600;
    default: return 0;
    }
}
void SerialTransport::emit(std::variant<TransportOpened, TransportData, TransportWriteCompleted, TransportClosed, TransportError> event) {
    MachineEvent out;
    out.now_ms = now_ms();
    std::visit([&](auto&& value) { out.data = std::move(value); }, std::move(event));
    sink_(std::move(out));
}
void SerialTransport::drop(const char* code, const char* message, bool report_error) {
    const RequestKey key = key_;
    const int error = errno;
    close_now();
    if (report_error) {
        errno = error;
        emit(TransportError{key, errno_error(code, message), DeliveryState::outcome_unknown});
    }
    emit(TransportClosed{key});
}
void SerialTransport::open(const OpenTransport& request) {
    if (fd_ >= 0) { emit(TransportError{request.key, sc_error("busy", "Serial transport already open"), DeliveryState::not_sent}); return; }
    if (request.config.kind != TransportConfig::Kind::serial || !request.config.port_id || request.config.port_id->empty()) {
        emit(TransportError{request.key, sc_error("invalid_transport", "Serial transport needs a port_id"), DeliveryState::not_sent}); return; }
    const unsigned speed = baud_to_speed(request.config.baud_rate);
    if (!speed) { emit(TransportError{request.key, sc_error("invalid_transport", "Unsupported baud rate"), DeliveryState::not_sent}); return; }
    char resolved[PATH_MAX];
    if (!realpath(request.config.port_id->c_str(), resolved)) { // by-id symlinks resolve here; a missing device is a normal reconnect case
        emit(TransportError{request.key, errno_error("transport_unavailable", "Resolve serial port"), DeliveryState::not_sent}); return; }
    const int fd = ::open(resolved, O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) { // EBUSY: another process holds the tty exclusively (TIOCEXCL)
        emit(TransportError{request.key, errno_error(errno == EBUSY ? "transport_busy" : "transport_unavailable", errno == EBUSY ? "Serial port is in use" : "Open serial port"), DeliveryState::not_sent}); return; }
    if (expected_usb_serial_ && opened_usb_serial(fd) != expected_usb_serial_) {
        ::close(fd);
        emit(TransportError{request.key, sc_error("controller_identity_mismatch", "Serial endpoint does not match the saved USB serial"), DeliveryState::not_sent});
        return;
    }
    // Acquire the cooperative lock before changing tty-wide exclusivity.
    if (flock(fd, LOCK_EX | LOCK_NB) != 0 || ioctl(fd, TIOCEXCL) != 0) {
        const auto error = errno_error("transport_busy", "Serial port is in use");
        ::close(fd); emit(TransportError{request.key, error, DeliveryState::not_sent}); return; }
    const auto fail_configuration = [&](const char* operation) {
        const auto error = errno_error("transport_unavailable", operation);
        ioctl(fd, TIOCNXCL);
        ::close(fd);
        emit(TransportError{request.key, error, DeliveryState::not_sent});
    };
    termios tio{};
    if (tcgetattr(fd, &tio) != 0) { fail_configuration("Read serial attributes"); return; }
    cfmakeraw(&tio);
    tio.c_cflag |= CLOCAL | CREAD; tio.c_cflag &= ~(CRTSCTS | CSTOPB | PARENB); // 3.3 V UART, no flow control: Smoothie paces by ok
    tio.c_cc[VMIN] = 0; tio.c_cc[VTIME] = 0;
    cfsetispeed(&tio, speed); cfsetospeed(&tio, speed);
    if (tcsetattr(fd, TCSANOW, &tio) != 0) { fail_configuration("Configure serial port"); return; }
    tcflush(fd, TCIOFLUSH);
    fd_ = fd; key_ = request.key; device_ = resolved;
    emit(TransportOpened{request.key});
}
void SerialTransport::write(const WriteBytes& request) {
    if (fd_ < 0 || request.key.session_id != key_.session_id) { emit(TransportError{request.key, sc_error("stale_callback", "No open serial port for this key"), DeliveryState::not_sent}); return; }
    if (request.bytes.size() > limits_.max_write_bytes) { emit(TransportError{request.key, sc_error("resource_limit", "Serial write too large"), DeliveryState::not_sent}); return; }
    std::size_t done = 0;
    const auto deadline = now_ms() + limits_.write_timeout_ms;
    while (done < request.bytes.size()) {
        const ssize_t n = ::write(fd_, request.bytes.data() + done, request.bytes.size() - done);
        if (n > 0) { done += std::size_t(n); continue; }
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) {
            const auto now = now_ms();
            if (now >= deadline) { emit(TransportError{request.key, sc_error("timeout", "Serial write timed out"), done ? DeliveryState::partially_sent : DeliveryState::not_sent}); return; }
            pollfd p{fd_, POLLOUT, 0}; ::poll(&p, 1, int(std::min<std::uint64_t>(deadline - now, 100))); continue; }
        const auto sent = done ? DeliveryState::partially_sent : DeliveryState::not_sent;
        const RequestKey key = key_; const int error = errno; close_now(); errno = error;
        emit(TransportError{key, errno_error("transport_closed", "Serial write failed"), sent}); emit(TransportClosed{key}); return;
    }
    emit(TransportWriteCompleted{request.key, done, DeliveryState::sent_unacknowledged});
}
void SerialTransport::close(const CloseTransport& request) {
    if (fd_ < 0 || request.key.session_id != key_.session_id) return;
    const RequestKey key = key_; close_now(); emit(TransportClosed{key});
}
void SerialTransport::poll() {
    if (fd_ < 0) return;
    Bytes data; std::size_t budget = limits_.max_receive_work_per_turn;
    while (budget) {
        std::uint8_t buffer[512];
        const ssize_t n = ::read(fd_, buffer, std::min<std::size_t>(sizeof buffer, budget));
        if (n > 0) { data.insert(data.end(), buffer, buffer + n); budget -= std::size_t(n); continue; }
        if (n == 0) break; // VMIN=0: no data now
        if (errno == EAGAIN || errno == EINTR) break;
        if (!data.empty()) emit(TransportData{key_, std::move(data)});
        drop("transport_closed", "Serial read failed (device removed?)", true); // EIO/ENODEV: unplugged
        return;
    }
    if (!data.empty()) emit(TransportData{key_, std::move(data)});
    pollfd p{fd_, 0, 0};
    if (::poll(&p, 1, 0) > 0 && (p.revents & (POLLHUP | POLLERR | POLLNVAL))) { errno = EIO; drop("transport_closed", "Serial hang-up", true); }
}
void SerialTransport::close_now() {
    if (fd_ >= 0) { ioctl(fd_, TIOCNXCL); flock(fd_, LOCK_UN); ::close(fd_); fd_ = -1; } // release exclusivity explicitly: a tty keeps TIOCEXCL after close while its other end lives
    device_.clear();
}
}
