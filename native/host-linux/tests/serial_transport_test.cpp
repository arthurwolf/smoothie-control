// Serial transport contract test over a pseudo-terminal: the test is the "Smoothieboard" on the master end.
#include "../transport/serial_transport.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <sys/file.h>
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
    const std::string link = std::string("/tmp/") + name + "-" + std::to_string(getpid());
    unlink(link.c_str()); CHECK(symlink(target.c_str(), link.c_str()) == 0); return link;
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
    const std::string link = std::string("/tmp/sc-missing-") + std::to_string(getpid()); unlink(link.c_str());
    t.open(open_request(link));
    CHECK(!t.is_open() && rec.last<TransportError>() && rec.last<TransportError>()->error.code == "transport_unavailable" && rec.last<TransportError>()->error.retryable);
    Pty pty; CHECK(symlink(pty.slave.c_str(), link.c_str()) == 0); // the board is plugged in
    t.open(open_request(link)); CHECK(t.is_open() && rec.count<TransportOpened>() == 1);
    unlink(link.c_str());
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
    Recorder rec;
    SerialTransport transport([&](MachineEvent event) { return rec.sink(std::move(event)); },
                              TransportLimits{}, std::string("expected-board"));
    transport.open(open_request(pty.slave));
    CHECK(!transport.is_open() && !rec.last<TransportOpened>());
    const auto* error = rec.last<TransportError>();
    CHECK(error && error->error.code == "controller_identity_mismatch");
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
    missing_device_reports_unavailable_then_reconnects_when_it_appears(); device_removal_is_reported_as_error_then_closed();
    write_without_open_port_and_bad_baud_are_rejected_without_sending(); oversize_write_is_refused_before_any_byte_leaves();
    missing_usb_identity_prevents_connection();
    unpinned_serial_cannot_claim_mounted_files();
    std::printf("Linux serial transport: %d checks passed\n", checks);
}
