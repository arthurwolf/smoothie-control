// Serial transport contract test over a pseudo-terminal: the test is the "Smoothieboard" on the master end.
#include "../transport/serial_transport.hpp"
#include "../transport/serial_consoles.hpp"
#include <sstream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <sys/file.h>
#include <sys/inotify.h>
#include <unistd.h>
#include <vector>
using namespace smoothie_control;
using namespace smoothie_control::linux_host;
static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "FAIL %s:%d %s\n", __func__, __LINE__, #c); std::_Exit(1); } } while (0)
struct Recorder {
    std::vector<MachineEvent> events;
    bool sink(MachineEvent e) { events.push_back(std::move(e)); return true; }
    template<class T> const T* last() const { for (auto it = events.rbegin(); it != events.rend(); ++it) if (auto* v = std::get_if<T>(&it->data)) return v; return nullptr; }
    template<class T> int count() const { int n = 0; for (auto& e : events) if (std::holds_alternative<T>(e.data)) ++n; return n; }
};
struct Pty {
    int master = -1; std::string slave;
    Pty() { master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK); if (master < 0 || grantpt(master) || unlockpt(master)) std::_Exit(2); slave = ptsname(master); }
    ~Pty() { if (master >= 0) ::close(master); }
    std::string read_all() { std::string s; char b[256]; ssize_t n; while ((n = ::read(master, b, sizeof b)) > 0) s.append(b, size_t(n)); return s; }
    void say(const std::string& s) { CHECK(::write(master, s.data(), s.size()) == ssize_t(s.size())); }
};
static OpenTransport open_request(const std::string& port, unsigned baud = 115200) {
    OpenTransport r; r.key = {1, 1}; r.config.kind = TransportConfig::Kind::serial; r.config.port_id = port; r.config.baud_rate = baud; return r;
}
static std::string link_to(const std::string& target, const char* name) {
    const char* temp = std::getenv("TMPDIR");
    const std::string link = std::string(temp && *temp ? temp : "/tmp") + "/" + name + "-" + std::to_string(getpid());
    CHECK(symlink(target.c_str(), link.c_str()) == 0); return link;
}
static void open_write_read_through_by_id_symlink() {
    Pty pty; Recorder rec; SerialTransport t([&](MachineEvent e) { return rec.sink(std::move(e)); }, TransportLimits{});
    const auto link = link_to(pty.slave, "sc-by-id");
    t.open(open_request(link));
    CHECK(rec.last<TransportOpened>() && t.is_open() && t.device() == pty.slave);
    WriteBytes w; w.key = {1, 1}; const std::string line = "M105\n"; w.bytes.assign(line.begin(), line.end());
    t.write(w);
    CHECK(rec.last<TransportWriteCompleted>() && rec.last<TransportWriteCompleted>()->accepted_bytes == 5);
    CHECK(rec.last<TransportWriteCompleted>()->delivery_state == DeliveryState::sent_unacknowledged);
    usleep(20000); CHECK(pty.read_all() == "M105\n");
    pty.say("ok T:21.5 /0\n"); usleep(20000); t.poll();
    const auto* data = rec.last<TransportData>();
    CHECK(data && std::string(data->bytes.begin(), data->bytes.end()) == "ok T:21.5 /0\n");
    CloseTransport c; c.key = {1, 1}; t.close(c); CHECK(!t.is_open() && rec.last<TransportClosed>());
    unlink(link.c_str());
}
static void second_open_is_refused_while_first_holds_the_port() {
    Pty pty; Recorder a, b; SerialTransport first([&](MachineEvent e) { return a.sink(std::move(e)); }, TransportLimits{});
    SerialTransport second([&](MachineEvent e) { return b.sink(std::move(e)); }, TransportLimits{});
    first.open(open_request(pty.slave)); CHECK(first.is_open());
    second.open(open_request(pty.slave));
    CHECK(!second.is_open() && b.last<TransportError>() && b.last<TransportError>()->error.code == "transport_busy");
    CHECK(b.last<TransportError>()->delivery_state == DeliveryState::not_sent);
    first.close_now(); second.open(open_request(pty.slave)); CHECK(second.is_open()); // released: the next owner succeeds
}
static void busy_cooperative_lock_leaves_tty_reopenable() {
    Pty pty; Recorder rec;
    SerialTransport transport([&](MachineEvent e) { return rec.sink(std::move(e)); }, TransportLimits{});
    const int owner = ::open(pty.slave.c_str(), O_RDWR | O_NOCTTY);
    CHECK(owner >= 0 && flock(owner, LOCK_EX | LOCK_NB) == 0);
    transport.open(open_request(pty.slave));
    const auto* error = rec.last<TransportError>();
    CHECK(!transport.is_open() && error && error->error.code == "transport_busy");
    ::close(owner);
    transport.open(open_request(pty.slave));
    CHECK(transport.is_open());
}
static void missing_device_reports_unavailable_then_reconnects_when_it_appears() {
    Recorder rec; SerialTransport t([&](MachineEvent e) { return rec.sink(std::move(e)); }, TransportLimits{});
    const char* temp = std::getenv("TMPDIR");
    const std::string link = std::string(temp && *temp ? temp : "/tmp") + "/sc-missing-" + std::to_string(getpid());
    CHECK(access(link.c_str(), F_OK) != 0 && errno == ENOENT);
    t.open(open_request(link));
    CHECK(!t.is_open() && rec.last<TransportError>() && rec.last<TransportError>()->error.code == "transport_unavailable" && rec.last<TransportError>()->error.retryable);
    Pty pty; CHECK(symlink(pty.slave.c_str(), link.c_str()) == 0); // the board is plugged in
    t.open(open_request(link)); CHECK(t.is_open() && rec.count<TransportOpened>() == 1);
    unlink(link.c_str());
}
static void stalled_write_retires_the_channel() {
    Pty pty;
    Recorder rec;
    TransportLimits limits;
    limits.write_timeout_ms = 25;
    limits.max_write_bytes = 1024 * 1024;
    SerialTransport transport([&](MachineEvent e) { return rec.sink(std::move(e)); }, limits);
    const auto connection = open_request(pty.slave);
    transport.open(connection);
    CHECK(transport.is_open());
    WriteBytes write;
    write.key = {1, 25};
    write.bytes.assign(limits.max_write_bytes, 'x');
    transport.write(write);
    const auto* error = rec.last<TransportError>();
    CHECK(error && error->key == write.key && error->error.code == "timeout");
    CHECK(error && error->delivery_state == DeliveryState::partially_sent);
    CHECK(!transport.is_open() && !rec.last<TransportWriteCompleted>());
    CHECK(rec.last<TransportClosed>() && rec.last<TransportClosed>()->key == connection.key);
    write.key = {1, 26};
    write.bytes = {'?', '\n'};
    transport.write(write);
    CHECK(rec.last<TransportError>()->delivery_state == DeliveryState::not_sent);
    CHECK(rec.count<TransportClosed>() == 1 && !rec.last<TransportWriteCompleted>());
}
static void usb_serial_requires_the_entire_attribute() {
    const auto parse = [](const std::string& value) {
        std::istringstream input(value);
        return usb_identity_detail::read_usb_serial(input);
    };
    CHECK(parse("board-1\n") == "board-1");
    CHECK(parse("board-1") == "board-1");
    CHECK(parse(std::string(256, 'x') + "\n") == std::string(256, 'x'));
    CHECK(!parse(std::string(257, 'x')));
    CHECK(!parse(std::string(257, 'x') + "\n"));
    CHECK(!parse(""));
    CHECK(!parse("\n"));
    CHECK(!parse("board-1\nother"));
    CHECK(!parse("board-1\r\n"));
    CHECK(!parse(std::string("board-1\0other", 13)));
}
static void console_filter_follows_device_numbers() {
    const auto resolve = [](const std::string& name) -> std::optional<dev_t> {
        if (name == "ttyAMA0") return makedev(204, 64);
        if (name == "tty0") return makedev(4, 0);
        return {};
    };
    std::istringstream active("tty0 ttyAMA0\n");
    const auto consoles = serial_consoles(active, resolve);
    CHECK(consoles && consoles->size() == 2);
    CHECK(reserved_terminal(makedev(204, 64), *consoles));
    CHECK(reserved_terminal(makedev(4, 1), *consoles));
    CHECK(reserved_terminal(makedev(5, 1), *consoles));
    CHECK(!reserved_terminal(makedev(4, 64), *consoles));
    CHECK(!reserved_terminal(makedev(204, 65), *consoles));
    std::istringstream incomplete("tty0 unknown");
    CHECK(!serial_consoles(incomplete, resolve));
    std::istringstream failed;
    failed.setstate(std::ios::badbit);
    CHECK(!serial_consoles(failed, resolve));
}
static void invalid_endpoints_are_not_busy_controllers() {
    Recorder rec;
    SerialTransport transport([&](MachineEvent e) { return rec.sink(std::move(e)); }, TransportLimits{});
    Pty pty;
    for (const auto& endpoint : {std::string("/dev/null"), std::string("/dev/tty"),
                                 std::string("/dev/ptmx"), pty.slave + std::string("\0other", 6)}) {
        transport.open(open_request(endpoint));
        const auto* error = rec.last<TransportError>();
        CHECK(!transport.is_open() && error && error->error.code == "invalid_transport");
        CHECK(error && error->delivery_state == DeliveryState::not_sent);
    }
    transport.open(open_request(pty.slave));
    CHECK(transport.is_open() && rec.count<TransportOpened>() == 1);
}
static void device_removal_is_reported_as_error_then_closed() {
    auto pty = std::make_unique<Pty>(); Recorder rec; SerialTransport t([&](MachineEvent e) { return rec.sink(std::move(e)); }, TransportLimits{});
    t.open(open_request(pty->slave)); CHECK(t.is_open());
    pty.reset(); // master closed: the cable was pulled
    usleep(20000); t.poll();
    CHECK(!t.is_open() && rec.last<TransportError>() && rec.last<TransportError>()->error.code == "transport_closed" && rec.last<TransportClosed>());
}
static void write_without_open_port_and_bad_baud_are_rejected_without_sending() {
    Recorder rec; SerialTransport t([&](MachineEvent e) { return rec.sink(std::move(e)); }, TransportLimits{});
    WriteBytes w; w.key = {1, 1}; w.bytes = {'x'}; t.write(w);
    CHECK(rec.last<TransportError>() && rec.last<TransportError>()->delivery_state == DeliveryState::not_sent);
    Pty pty; t.open(open_request(pty.slave, 12345));
    CHECK(!t.is_open() && rec.last<TransportError>()->error.code == "invalid_transport");
    CHECK(baud_to_speed(115200) != 0 && baud_to_speed(250000) == 0);
}
static void oversize_write_is_refused_before_any_byte_leaves() {
    Pty pty; Recorder rec; TransportLimits limits; limits.max_write_bytes = 8;
    SerialTransport t([&](MachineEvent e) { return rec.sink(std::move(e)); }, limits);
    t.open(open_request(pty.slave)); WriteBytes w; w.key = {1, 1}; w.bytes.assign(9, 'a'); t.write(w);
    CHECK(rec.last<TransportError>() && rec.last<TransportError>()->error.code == "resource_limit");
    usleep(10000); CHECK(pty.read_all().empty());
}
static void missing_usb_identity_prevents_connection() {
    Pty pty;
    const int watcher = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    CHECK(watcher >= 0);
    const int watch = inotify_add_watch(watcher, pty.slave.c_str(), IN_OPEN);
    CHECK(watch >= 0);
    Recorder rec;
    SerialTransport transport([&](MachineEvent event) { return rec.sink(std::move(event)); },
                              TransportLimits{}, std::string("expected-board"));
    transport.open(open_request(pty.slave));
    CHECK(!transport.is_open() && !rec.last<TransportOpened>());
    const auto* error = rec.last<TransportError>();
    CHECK(error && error->error.code == "controller_identity_mismatch");
    struct inotify_event event {};
    CHECK(::read(watcher, &event, sizeof event) == -1 && errno == EAGAIN);
    const int control = ::open(pty.slave.c_str(), O_RDONLY | O_NONBLOCK | O_NOCTTY);
    CHECK(control >= 0);
    CHECK(::read(watcher, &event, sizeof event) == sizeof event && event.wd == watch && (event.mask & IN_OPEN));
    ::close(control);
    ::close(watcher);
    CHECK(error->delivery_state == DeliveryState::not_sent && pty.read_all().empty());
}
static void unpinned_serial_cannot_claim_mounted_files() {
    Pty pty;
    Recorder rec;
    SerialTransport transport([&](MachineEvent event) { return rec.sink(std::move(event)); },
                              TransportLimits{});
    const int file = ::open("/proc/self/exe", O_RDONLY | O_CLOEXEC);
    CHECK(file >= 0);
    transport.open(open_request(pty.slave));
    CHECK(transport.is_open());
    CHECK(!transport.matches_read_only_usb_file(file));
    transport.close_now();
    CHECK(!transport.matches_read_only_usb_file(file));
    ::close(file);
}
int main() {
    open_write_read_through_by_id_symlink(); second_open_is_refused_while_first_holds_the_port();
    busy_cooperative_lock_leaves_tty_reopenable();
    console_filter_follows_device_numbers();
    usb_serial_requires_the_entire_attribute();
    invalid_endpoints_are_not_busy_controllers();
    stalled_write_retires_the_channel();
    missing_device_reports_unavailable_then_reconnects_when_it_appears(); device_removal_is_reported_as_error_then_closed();
    write_without_open_port_and_bad_baud_are_rejected_without_sending(); oversize_write_is_refused_before_any_byte_leaves();
    missing_usb_identity_prevents_connection();
    unpinned_serial_cannot_claim_mounted_files();
    std::printf("Linux serial transport: %d checks passed\n", checks);
}
