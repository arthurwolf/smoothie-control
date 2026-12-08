// HTTP + WebSocket transport contract test against a loopback server thread.
#include "../transport/network_transport.hpp"
#include "../transport/smoothieware_v2_staging.hpp"
#include <arpa/inet.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>
using namespace smoothie_control; using namespace smoothie_control::linux_host;
static std::atomic<int> checks{0};
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "FAIL %s:%d %s\n", __func__, __LINE__, #c); std::_Exit(1); } } while (0)
struct Rec { std::vector<MachineEvent> ev; bool sink(MachineEvent e) { ev.push_back(std::move(e)); return true; }
    template<class T> const T* last() const { for (auto i = ev.rbegin(); i != ev.rend(); ++i) if (auto* v = std::get_if<T>(&i->data)) return v; return nullptr; } };
struct Server { int lfd = -1; unsigned port = 0; std::thread th;
    Server() { lfd = socket(AF_INET, SOCK_STREAM, 0); int one = 1; setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
        sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); bind(lfd, (sockaddr*)&a, sizeof a); listen(lfd, 4);
        socklen_t l = sizeof a; getsockname(lfd, (sockaddr*)&a, &l); port = ntohs(a.sin_port); }
    template<class F> void serve(F f) { th = std::thread([this, f] { int c = accept(lfd, nullptr, nullptr); f(c); close(c); }); }
    ~Server() { if (th.joinable()) th.join(); close(lfd); } };
static std::string read_request(int c) { std::string s; char b[1024]; while (s.find("\r\n\r\n") == std::string::npos) { ssize_t n = recv(c, b, sizeof b, 0); if (n <= 0) break; s.append(b, size_t(n)); } return s; }
static void put(int c, const std::string& s) { send(c, s.data(), s.size(), MSG_NOSIGNAL); }
static OpenTransport http_open(unsigned port) { OpenTransport o; o.key = {1, 1}; o.config.kind = TransportConfig::Kind::http; o.config.base_url = "http://127.0.0.1:" + std::to_string(port) + "/api"; return o; }
static HttpRequest get(const std::string& p) { HttpRequest r; r.key = {1, 2}; r.method = "GET"; r.path = p; return r; }
static void rfc_vectors_and_url_rules() {
    CHECK(websocket_accept("dGhlIHNhbXBsZSBub25jZQ==") == "s3pPLMBiTxaQ9kYGzzhZRbK+xOo="); // RFC 6455 section 1.3
    ParsedUrl u; std::string e; CHECK(parse_url("http://host:8080/a/b", "http", u, e) && u.host == "host" && u.port == 8080 && u.path == "/a/b");
    CHECK(parse_url("ws://h/command", "ws", u, e) && u.port == 80);
    CHECK(!parse_url("https://h/", "http", u, e) && e.find("transport_unsupported") == 0);
    CHECK(!parse_url("http://user@h/", "http", u, e)); CHECK(!parse_url("http://h:99999/", "http", u, e)); CHECK(!parse_url("http://h/a b", "http", u, e));
    for (const char* malformed : {"http://h:8080junk/", "http://h:8080:80/", "http://h:+8080/",
                                 "http://h:/", "http://h?query", "http://h#fragment", "http://[::1]/"})
        CHECK(!parse_url(malformed, "http", u, e));
}
static void http_content_length_and_chunked_and_path_prefix() {
    for (int mode = 0; mode < 2; ++mode) {
        Server s; std::string seen; s.serve([&](int c) { seen = read_request(c);
            put(c, mode == 0 ? "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 5\r\n\r\nhello"
                             : "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nhel\r\n2\r\nlo\r\n0\r\n\r\n"); });
        Rec r; NetworkTransport t([&](MachineEvent e) { return r.sink(std::move(e)); }, TransportLimits{});
        t.open(http_open(s.port)); CHECK(r.last<TransportOpened>()); t.http(get("/status")); s.th.join();
        auto* resp = r.last<TransportResponseEvent>(); CHECK(resp && resp->response.status == 200 && std::string(resp->response.body.begin(), resp->response.body.end()) == "hello");
        CHECK(resp->response.headers.count("content-length") + resp->response.headers.count("transfer-encoding") == 1);
        CHECK(seen.rfind("GET /api/status HTTP/1.1\r\n", 0) == 0 && seen.find("Connection: close") != std::string::npos);
    }
}
static void http_rejects_injection_and_oversize_and_refused_connection() {
    Rec r; NetworkTransport t([&](MachineEvent e) { return r.sink(std::move(e)); }, TransportLimits{});
    t.open(http_open(1)); auto bad = get("/x\r\nX: y"); t.http(bad); CHECK(r.last<TransportError>()->error.code == "http_request_invalid" && r.last<TransportError>()->delivery_state == DeliveryState::not_sent);
    auto h = get("/x"); h.headers["A\r\nB"] = "v"; t.http(h); CHECK(r.last<TransportError>()->error.code == "http_header_invalid");
    auto m = get("/x"); m.method = "TRACE"; t.http(m); CHECK(r.last<TransportError>()->error.code == "http_method_unsupported");
    t.http(get("/x")); CHECK(r.last<TransportError>()->error.code == "transport_unavailable"); // nothing listens on port 1
    Server s; s.serve([&](int c) { read_request(c); put(c, "HTTP/1.1 200 OK\r\nContent-Length: 999999999\r\n\r\n"); });
    TransportLimits lim; lim.max_response_bytes = 1024; Rec r2; NetworkTransport t2([&](MachineEvent e) { return r2.sink(std::move(e)); }, lim);
    t2.open(http_open(s.port)); t2.http(get("/big")); CHECK(r2.last<TransportError>()->error.code == "resource_limit");
}
static void ws_handshake_text_roundtrip_fragments_ping_and_close() {
    Server s; std::string got; s.serve([&](int c) {
        std::string req = read_request(c); auto p = req.find("Sec-WebSocket-Key: "); std::string key = req.substr(p + 19, req.find("\r\n", p) - p - 19);
        put(c, "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + websocket_accept(key) + "\r\n\r\n");
        unsigned char h[2]; recv(c, h, 2, MSG_WAITALL); size_t n = h[1] & 127; unsigned char m[4]; recv(c, m, 4, MSG_WAITALL); std::string pl(n, 0); recv(c, pl.data(), n, MSG_WAITALL);
        for (size_t i = 0; i < n; ++i) pl[i] ^= m[i % 4];
        got = pl; CHECK((h[0] & 0x0f) == 1 && (h[1] & 0x80));
        CHECK(recv(c, h, sizeof h, MSG_WAITALL) == sizeof h);
        CHECK(h[0] == 0x82 && h[1] == 0x83);
        CHECK(recv(c, m, sizeof m, MSG_WAITALL) == sizeof m);
        unsigned char payload[3];
        CHECK(recv(c, payload, sizeof payload, MSG_WAITALL) == sizeof payload);
        CHECK((payload[0] ^ m[0]) == 0 && (payload[1] ^ m[1]) == 0xff && (payload[2] ^ m[2]) == '\n');
        put(c, std::string("\x89\x02hi", 4)); // ping: must be ignored by the machine protocol
        put(c, std::string("\x01\x03ok ", 5)); put(c, std::string("\x80\x02T:", 4)); // fragmented text "ok T:"
        put(c, std::string("\x81\x04ok\r\n", 6)); put(c, std::string("\x88\x00", 2)); });
    Rec r; NetworkTransport t([&](MachineEvent e) { return r.sink(std::move(e)); }, TransportLimits{});
    OpenTransport o; o.key = {7, 1}; o.config.kind = TransportConfig::Kind::websocket; o.config.url = "ws://127.0.0.1:" + std::to_string(s.port) + "/command";
    t.open(o); CHECK(r.last<TransportOpened>() && t.is_open());
    auto stale_open = o;
    stale_open.key = {6, 1};
    t.open(stale_open);
    CHECK(r.last<TransportError>()->key == stale_open.key);
    WebsocketSend stale_write;
    stale_write.key = {6, 2};
    stale_write.bytes = {'?'};
    t.websocket_send(stale_write);
    CHECK(r.last<TransportError>()->key == stale_write.key);
    auto stale_http = get("/status");
    t.http(stale_http);
    CHECK(r.last<TransportError>()->key == stale_http.key);
    t.close(CloseTransport{stale_open.key});
    CHECK(t.is_open());
    WebsocketSend w; w.key = {7, 2}; w.bytes = {'M', '1', '0', '5'}; t.websocket_send(w); CHECK(r.last<TransportWriteCompleted>()->accepted_bytes == 4);
    w.key = {7, 3};
    w.bytes = {0, 0xff, '\n'};
    t.websocket_send(w, WebsocketFrameType::binary);
    CHECK(r.last<TransportWriteCompleted>()->key == w.key && r.last<TransportWriteCompleted>()->accepted_bytes == 3);
    s.th.join();
    t.poll();
    CHECK(got == "M105");
    std::vector<std::string> msgs; for (auto& e : r.ev) if (auto* d = std::get_if<TransportData>(&e.data)) msgs.emplace_back(d->bytes.begin(), d->bytes.end());
    CHECK(msgs.size() == 2 && msgs[0] == "ok T:" && msgs[1] == "ok\r\n"); CHECK(!t.is_open() && r.last<TransportClosed>());
    CHECK(r.last<TransportClosed>()->key == o.key);
}
static void ws_bad_accept_and_tls_and_oversize_are_refused() {
    { Server s; s.serve([&](int c) { read_request(c); put(c, "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: AAAA\r\n\r\n"); });
      Rec r; NetworkTransport t([&](MachineEvent e) { return r.sink(std::move(e)); }, TransportLimits{});
      OpenTransport o; o.key = {1, 1}; o.config.kind = TransportConfig::Kind::websocket; o.config.url = "ws://127.0.0.1:" + std::to_string(s.port) + "/c"; t.open(o);
      CHECK(!t.is_open() && r.last<TransportError>()->error.code == "transport_unavailable"); }
    { Rec r; NetworkTransport t([&](MachineEvent e) { return r.sink(std::move(e)); }, TransportLimits{});
      OpenTransport o; o.key = {1, 1}; o.config.kind = TransportConfig::Kind::websocket; o.config.url = "wss://h/c"; t.open(o); CHECK(r.last<TransportError>()->error.code == "transport_unsupported"); }
    { Rec r; TransportLimits lim; lim.max_write_bytes = 4; NetworkTransport t([&](MachineEvent e) { return r.sink(std::move(e)); }, lim);
      WebsocketSend w; w.key = {1, 1}; w.bytes.assign(5, 'a'); t.websocket_send(w); CHECK(r.last<TransportError>()->error.code == "resource_limit"); }
}

static void v2_staging_requires_exact_readback() {
    CHECK(!stage_v2_program("http://127.0.0.1", {}, [] { return true; }).verified);
    CHECK(!stage_v2_program("http://127.0.0.1", {1}, [] { return false; }).verified);
    enum class Scenario { exact, corrupt, storage_full, truncated_before_publication, lost_ack, canceled, readback_reset };
    for (const auto scenario : {Scenario::exact, Scenario::corrupt, Scenario::lost_ack, Scenario::canceled,
                                Scenario::readback_reset, Scenario::storage_full, Scenario::truncated_before_publication}) {
        Server server;
        Bytes program(1027, 0xa5);
        std::string staged_path;
        std::atomic<bool> authorized{true};
        server.serve([&](int upload) {
            const auto request = read_request(upload);
            CHECK(request.find("GET /upload HTTP/1.1") == 0);
            const auto start = request.find("Sec-WebSocket-Key: ") + 19;
            put(upload, "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
                        "Sec-WebSocket-Accept: " + websocket_accept(request.substr(start, request.find("\r\n", start) - start)) + "\r\n\r\n");
            const auto frame = [&](unsigned opcode, std::size_t size) {
                unsigned char header[2], mask[4];
                CHECK(recv(upload, header, 2, MSG_WAITALL) == 2);
                CHECK(header[0] == (0x80 | opcode) && (header[1] & 0x80));
                std::size_t length = header[1] & 127;
                if (length == 126) {
                    CHECK(recv(upload, header, 2, MSG_WAITALL) == 2);
                    length = std::size_t(header[0]) * 256 + header[1];
                }
                CHECK(length == size);
                CHECK(recv(upload, mask, 4, MSG_WAITALL) == 4);
                std::string data(size, '\0');
                CHECK(recv(upload, data.data(), size, MSG_WAITALL) == static_cast<ssize_t>(size));
                for (std::size_t i = 0; i < size; ++i) data[i] ^= mask[i % 4];
                return data;
            };
            staged_path = frame(1, 54);
            CHECK(staged_path.find("/sd/www/sc-stage-") == 0 && staged_path.substr(49) == ".part");
            CHECK(frame(1, 4) == "1027");
            auto payload = frame(2, 1024);
            payload += frame(2, 3);
            CHECK(payload == std::string(program.begin(), program.end()));
            if (scenario == Scenario::canceled) authorized = false;
            if (scenario != Scenario::lost_ack) put(upload, std::string("\x81\x11ok upload success", 19));
            shutdown(upload, SHUT_RDWR);
            pollfd listener{server.lfd, POLLIN, 0};
            const auto ready = poll(&listener, 1, 1000);
            if (scenario == Scenario::lost_ack || scenario == Scenario::canceled) {
                CHECK(ready == 0);
                return;
            }
            CHECK(ready == 1);
            if (scenario == Scenario::readback_reset) {
                const int dropped = accept(server.lfd, nullptr, nullptr);
                CHECK(dropped >= 0);
                CHECK(read_request(dropped).find("GET " + staged_path.substr(7) + " HTTP/1.1") == 0);
                close(dropped);
                CHECK(poll(&listener, 1, 1000) == 1);
            }
            const int readback = accept(server.lfd, nullptr, nullptr);
            CHECK(readback >= 0);
            CHECK(read_request(readback).find("GET " + staged_path.substr(7) + " HTTP/1.1") == 0);
            std::string body(program.begin(), program.end());
            if (scenario == Scenario::corrupt) body.back() = 'x';
            // A controller that fills storage can acknowledge the upload yet
            // retain only the bytes written before it ran out of space.
            if (scenario == Scenario::storage_full) body.resize(1024);
            put(readback, "HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(body.size()) +
                          "\r\n\r\n" + body);
            close(readback);
            if (scenario == Scenario::truncated_before_publication) {
                CHECK(poll(&listener, 1, 1000) == 1);
                const int recheck = accept(server.lfd, nullptr, nullptr);
                CHECK(recheck >= 0);
                CHECK(read_request(recheck).find("GET " + staged_path.substr(7) + " HTTP/1.1") == 0);
                body.resize(1024);
                put(recheck, "HTTP/1.1 200 OK\r\nContent-Length: 1024\r\n\r\n" + body);
                close(recheck);
                CHECK(poll(&listener, 1, 1000) == 0);
            }
        });
        const std::string origin = "http://127.0.0.1:" + std::to_string(server.port);
        const auto current = [&] { return authorized.load(); };
        const auto result = stage_v2_program(origin, program, current);
        if (scenario == Scenario::truncated_before_publication) {
            CHECK(result.verified);
            const auto published = publish_v2_program(origin, result, program, current);
            CHECK(!published.verified && published.remote_path == result.remote_path);
            CHECK(published.error == "Publication requires the exact staged bytes and an absent destination");
        }
        server.th.join();
        const bool expect_verified = scenario == Scenario::exact || scenario == Scenario::readback_reset ||
                                     scenario == Scenario::truncated_before_publication;
        CHECK(result.verified == expect_verified && result.remote_path == staged_path);
        if (scenario == Scenario::storage_full) {
            CHECK(result.error == "Controller staging readback failed or was canceled");
        }
    }
}

int main() { v2_staging_requires_exact_readback(); rfc_vectors_and_url_rules(); http_content_length_and_chunked_and_path_prefix(); http_rejects_injection_and_oversize_and_refused_connection();
    ws_handshake_text_roundtrip_fragments_ping_and_close(); ws_bad_accept_and_tls_and_oversize_are_refused(); std::printf("Linux network transport: %d checks passed\n", checks.load()); }
