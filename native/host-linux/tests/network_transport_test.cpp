// HTTP + WebSocket transport contract test against a loopback server thread.
#include "../transport/network_transport.hpp"
#include <arpa/inet.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>
using namespace smoothie_control; using namespace smoothie_control::linux_host;
static int checks = 0;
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
        put(c, std::string("\x89\x02hi", 4)); // ping: must be ignored by the machine protocol
        put(c, std::string("\x01\x03ok ", 5)); put(c, std::string("\x80\x02T:", 4)); // fragmented text "ok T:"
        put(c, std::string("\x81\x04ok\r\n", 6)); put(c, std::string("\x88\x00", 2)); usleep(100000); });
    Rec r; NetworkTransport t([&](MachineEvent e) { return r.sink(std::move(e)); }, TransportLimits{});
    OpenTransport o; o.key = {7, 1}; o.config.kind = TransportConfig::Kind::websocket; o.config.url = "ws://127.0.0.1:" + std::to_string(s.port) + "/command";
    t.open(o); CHECK(r.last<TransportOpened>() && t.is_open());
    WebsocketSend w; w.key = {7, 2}; w.bytes = {'M', '1', '0', '5'}; t.websocket_send(w); CHECK(r.last<TransportWriteCompleted>()->accepted_bytes == 4);
    for (int i = 0; i < 50 && t.is_open(); ++i) { usleep(10000); t.poll(); }
    s.th.join(); CHECK(got == "M105");
    std::vector<std::string> msgs; for (auto& e : r.ev) if (auto* d = std::get_if<TransportData>(&e.data)) msgs.emplace_back(d->bytes.begin(), d->bytes.end());
    CHECK(msgs.size() == 2 && msgs[0] == "ok T:" && msgs[1] == "ok\r\n"); CHECK(!t.is_open() && r.last<TransportClosed>());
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
int main() { rfc_vectors_and_url_rules(); http_content_length_and_chunked_and_path_prefix(); http_rejects_injection_and_oversize_and_refused_connection();
    ws_handshake_text_roundtrip_fragments_ping_and_close(); ws_bad_accept_and_tls_and_oversize_are_refused(); std::printf("Linux network transport: %d checks passed\n", checks); }
