// End-to-end: PortableMachineService -> Linux SerialTransport -> pseudo-terminal acting as a Smoothieboard header UART.
// Proves the one-line-in-flight rule: the fake board fails if it ever sees a second line before it answered the first.
#include "../transport/serial_transport.hpp"
#include <smoothie_control/machine.hpp>
#include <atomic>
#include <cstdio>
#include <deque>
#include <fcntl.h>
#include <thread>
#include <unistd.h>
using namespace smoothie_control; using namespace smoothie_control::linux_host;
static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "FAIL %s:%d %s\n", __func__, __LINE__, #c); std::_Exit(1); } } while (0)
struct Authority final : AuthorizationPort {
    Result<AuthorizationDecision> authorize(const HostGrantRef&, const Origin&, const MachineIntent&, std::uint64_t) override { AuthorizationDecision d; d.allowed = true; return Result<AuthorizationDecision>::success(d); } };
struct FakeBoard { // the "Smoothieboard": answers each line, records what it saw
    int master; std::atomic<bool> stop{false}; std::vector<std::string> lines; std::atomic<int> pipelined{0}; std::thread th;
    explicit FakeBoard(int m) : master(m) { th = std::thread([this] { std::string buf; char b[256];
        while (!stop) { ssize_t n = ::read(master, b, sizeof b); if (n <= 0) { usleep(2000); continue; } buf.append(b, size_t(n));
            auto nl = buf.find('\n'); if (nl == std::string::npos) continue;
            if (buf.find('\n', nl + 1) != std::string::npos) ++pipelined; // second line arrived before our ok
            std::string line = buf.substr(0, nl); buf.erase(0, nl + 1); lines.push_back(line);
            std::string reply = line == "M105" ? "ok T:21.5 /0 @0\n" : line == "$G" ? "[GC:G0 G54 G17 G21 G90 G94 M5 M9 T0 F0 S0]\nok\n" : "ok\n"; if (::write(master, reply.data(), reply.size()) < 0) break; } }); }
    ~FakeBoard() { stop = true; th.join(); } };
int main() {
    int master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK); CHECK(master >= 0 && !grantpt(master) && !unlockpt(master)); const std::string slave = ptsname(master);
    Authority authority; MachineConfig cfg; cfg.authorization_port = &authority; cfg.profile.id = "pty-v1"; cfg.profile.firmware_generation = MachineProfile::Generation::v1;
    cfg.profile.transport.kind = TransportConfig::Kind::serial; cfg.profile.transport.port_id = slave; cfg.profile.transport.baud_rate = 115200;
    for (const char* k : {"query.status", "query.temperature", "console", "stop"}) cfg.profile.capabilities[k] = true;
    cfg.profile.capabilities["protocol.grbl_mode"] = false; cfg.limits.read_timeout_ms = 2000; cfg.limits.write_timeout_ms = 1000; cfg.limits.connect_timeout_ms = 2000;
    cfg.telemetry_policy.stale_after_ms = 100000; cfg.telemetry_policy.poll_interval_ms = 0;
    auto made = create_machine_service(cfg); CHECK(made.ok); auto service = std::move(made.value);
    std::deque<MachineEvent> queue; std::uint64_t t = 1; std::vector<MachineRequestCompleted> done;
    SerialTransport transport([&](MachineEvent e) { queue.push_back(std::move(e)); return true; }, cfg.limits);
    auto pump = [&](int ms) { for (int spent = 0; spent < ms; spent += 5) { transport.poll();
            while (!queue.empty()) { MachineEvent e = std::move(queue.front()); queue.pop_front(); e.now_ms = ++t; auto r = service->dispatch(e); CHECK(r.ok);
                for (auto& fx : r.value) std::visit([&](auto&& v) { using T = std::decay_t<decltype(v)>;
                    if constexpr (std::is_same_v<T, OpenTransport>) transport.open(v); else if constexpr (std::is_same_v<T, WriteBytes>) transport.write(v);
                    else if constexpr (std::is_same_v<T, CloseTransport>) transport.close(v); else if constexpr (std::is_same_v<T, MachineRequestCompleted>) done.push_back(v); }, fx); }
            usleep(5000); } };
    auto submit = [&](U32 id, MachineIntent i) { MachineRequest r; r.key = {1, id}; r.intent = std::move(i); r.origin.service = Origin::Service::platform; r.origin.session_id = 1; r.grant_ref = {1, "test-only-host-grant"};
        MachineEvent e; e.data = MachineRequestEvent{std::move(r)}; queue.push_back(std::move(e)); };
    FakeBoard board(master);
    MachineIntent connect; connect.kind = MachineIntent::Kind::connect; submit(1, connect); pump(300);
    for (U32 id = 2; id < 5; ++id) { MachineIntent c; c.kind = MachineIntent::Kind::query; c.query_kind = id == 4 ? "status" : "temperature"; submit(id, c); }
    pump(1500);
    CHECK(board.pipelined == 0);                           // never two lines in flight on a UART without flow control
    int completed_ok = 0; for (auto& d : done) if (d.key.request_id >= 2 && d.result.ok) ++completed_ok;
    for (auto& d : done) std::fprintf(stderr, "completion %u ok=%d code=%s msg=%s\n", d.key.request_id, int(d.result.ok), d.result.ok ? "" : d.result.error.code.c_str(), d.result.ok ? "" : d.result.error.message.c_str());
    std::fprintf(stderr, "board saw %zu lines, %zu completions, %d ok\n", board.lines.size(), done.size(), completed_ok);
    for (auto& l : board.lines) std::fprintf(stderr, "line: %s\n", l.c_str());
    CHECK(done.size() == 4 && board.lines.size() == 4 && completed_ok == 2 && board.lines[2] == "$G"); // each query is its own line, answered before the next left the host
    std::printf("Linux machine replay over pty: %d checks passed\n", checks);
}
