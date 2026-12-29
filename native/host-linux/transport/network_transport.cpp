#include "network_transport.hpp"
#include "network_resolution.hpp"
#include <climits>
#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <arpa/inet.h>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <random>
#include <sys/socket.h>
#include <unistd.h>
namespace smoothie_control::linux_host {
namespace {
std::uint64_t now_ms() { return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
// SHA-1 and base64 exist only for the WebSocket handshake (RFC 3174, RFC 4648).
std::array<std::uint8_t, 20> sha1(const std::string& in) {
    std::uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    std::string m = in; const std::uint64_t bits = std::uint64_t(in.size()) * 8; m += char(0x80);
    while (m.size() % 64 != 56) m += char(0);
    for (int i = 7; i >= 0; --i) m += char(bits >> (8 * i));
    auto rol = [](std::uint32_t v, int s) { return (v << s) | (v >> (32 - s)); };
    for (std::size_t o = 0; o < m.size(); o += 64) {
        std::uint32_t w[80];
        for (int i = 0; i < 16; ++i) w[i] = (std::uint32_t(std::uint8_t(m[o + 4 * i])) << 24) | (std::uint32_t(std::uint8_t(m[o + 4 * i + 1])) << 16) | (std::uint32_t(std::uint8_t(m[o + 4 * i + 2])) << 8) | std::uint8_t(m[o + 4 * i + 3]);
        for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            std::uint32_t f, k;
            if (i < 20) { f = (b & c) | (~b & d); k = 0x5A827999u; } else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1u; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDCu; } else { f = b ^ c ^ d; k = 0xCA62C1D6u; }
            const std::uint32_t t = rol(a, 5) + f + e + k + w[i]; e = d; d = c; c = rol(b, 30); b = a; a = t;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    }
    std::array<std::uint8_t, 20> out{};
    for (int i = 0; i < 5; ++i) for (int j = 0; j < 4; ++j) out[std::size_t(4 * i + j)] = std::uint8_t(h[i] >> (24 - 8 * j));
    return out;
}
std::string base64(const std::uint8_t* p, std::size_t n) {
    static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string s;
    for (std::size_t i = 0; i < n; i += 3) {
        const std::uint32_t v = (std::uint32_t(p[i]) << 16) | (i + 1 < n ? std::uint32_t(p[i + 1]) << 8 : 0) | (i + 2 < n ? p[i + 2] : 0);
        s += t[(v >> 18) & 63]; s += t[(v >> 12) & 63]; s += i + 1 < n ? t[(v >> 6) & 63] : '='; s += i + 2 < n ? t[v & 63] : '=';
    }
    return s;
}
std::string lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c + 32); return s; }
// Connects with a deadline: resolver, non-blocking connect and poll. Returns -1 and sets error.
int connect_tcp(const std::function<bool()>& stopping, const ParsedUrl& url, std::uint64_t timeout_ms, std::string& error) {
    using resolution::Clock;
    const auto deadline = Clock::now() + std::chrono::milliseconds(std::min<std::uint64_t>(INT_MAX, timeout_ms));
    auto list = resolution::resolve(url.host, url.port, deadline, resolution::lookup, stopping);
    if (!list) { error = "Cannot resolve " + url.host; return -1; }
    int fd = -1; error = "Cannot connect to " + url.host;
    for (auto* a = list.get(); a && fd < 0 && !(stopping && stopping()) && Clock::now() < deadline; a = a->ai_next) {
        const int s = ::socket(a->ai_family, a->ai_socktype | SOCK_CLOEXEC | SOCK_NONBLOCK, a->ai_protocol); if (s < 0) continue;
        int rc = ::connect(s, a->ai_addr, a->ai_addrlen);
        if (rc != 0 && errno == EINPROGRESS) {
            pollfd p{s, POLLOUT, 0};
            while (!(stopping && stopping())) {
                const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now());
                if (left.count() <= 0) break;
                const int ready = ::poll(&p, 1, std::min(100, int(left.count())));
                if (ready > 0) { rc = 0; break; }
                if (ready < 0 && errno != EINTR) break;
            }
            int err = 0; socklen_t len = sizeof err;
            if (rc == 0 && (getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len) != 0 || err)) rc = -1;
        }
        if (rc == 0 && !(stopping && stopping()) && Clock::now() < deadline) { int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one); fd = s; } else ::close(s);
    }
    return fd;
}
bool send_all(const std::function<bool()>& stopping, int fd, const std::uint8_t* d, std::size_t n, std::uint64_t timeout_ms) {
    const auto deadline = now_ms() + timeout_ms; std::size_t done = 0;
    while (done < n) {
        if ((stopping && stopping()) || now_ms() >= deadline) return false;
        const ssize_t w = ::send(fd, d + done, n - done, MSG_NOSIGNAL);
        if (w > 0) { done += std::size_t(w); continue; }
        if (w < 0 && (errno == EAGAIN || errno == EINTR)) { const auto now = now_ms(); if (now >= deadline) return false; pollfd p{fd, POLLOUT, 0}; ::poll(&p, 1, int(std::min<std::uint64_t>(deadline - now, 100))); continue; }
        return false;
    }
    return true;
}
// Reads until `done(buffer)` is true, EOF (returns true with eof set) or the deadline. False on error/timeout/limit.
bool read_until(const std::function<bool()>& stopping, int fd, Bytes& buf, std::size_t limit, std::uint64_t deadline, bool& eof, const std::function<bool(const Bytes&)>& done) {
    eof = false;
    while (!done(buf)) {
        if ((stopping && stopping()) || buf.size() > limit || now_ms() >= deadline) return false;
        std::uint8_t tmp[4096]; const ssize_t r = ::recv(fd, tmp, sizeof tmp, 0);
        if (r > 0) { buf.insert(buf.end(), tmp, tmp + r); continue; }
        if (r == 0) { eof = true; return true; }
        if (errno == EAGAIN || errno == EINTR) { const auto now = now_ms(); if (now >= deadline) return false; pollfd p{fd, POLLIN, 0}; ::poll(&p, 1, int(std::min<std::uint64_t>(deadline - now, 100))); continue; }
        return false;
    }
    return true;
}
std::size_t find(const Bytes& b, const char* needle, std::size_t from = 0) {
    const std::size_t n = std::strlen(needle); if (b.size() < n) return std::string::npos;
    for (std::size_t i = from; i + n <= b.size(); ++i) if (std::memcmp(&b[i], needle, n) == 0) return i;
    return std::string::npos;
}
bool token_ok(const std::string& s, const char* bad) { return !s.empty() && s.find('\0') == std::string::npos && s.find_first_of(bad) == std::string::npos; }
struct Head { unsigned status = 0; std::map<std::string, std::string> headers; };
bool parse_head(const std::string& text, Head& out, std::string& error) {
    std::size_t line_end = text.find("\r\n"); if (line_end == std::string::npos || text.compare(0, 5, "HTTP/") != 0) { error = "Malformed status line"; return false; }
    const auto sp = text.find(' '); if (sp == std::string::npos || sp + 4 > text.size()) { error = "Malformed status line"; return false; }
    out.status = unsigned(std::atoi(text.c_str() + sp + 1)); if (out.status < 100 || out.status > 599) { error = "Invalid status"; return false; }
    std::size_t pos = line_end + 2; std::size_t bytes = 0;
    while (pos < text.size()) {
        const auto e = text.find("\r\n", pos); if (e == std::string::npos || e == pos) break;
        const auto line = text.substr(pos, e - pos); pos = e + 2; const auto colon = line.find(':');
        if (colon == std::string::npos || colon == 0) { error = "Malformed header"; return false; }
        std::string name = lower(line.substr(0, colon)), value = line.substr(colon + 1);
        value.erase(0, value.find_first_not_of(" \t")); while (!value.empty() && (value.back() == ' ' || value.back() == '\t')) value.pop_back();
        bytes += name.size() + value.size(); if (bytes > 8192 || out.headers.size() >= 32) { error = "Response headers over limit"; return false; }
        auto it = out.headers.find(name); if (it == out.headers.end()) out.headers[name] = value; else it->second += ", " + value;
    }
    return true;
}
bool dechunk(const Bytes& in, std::size_t start, std::size_t limit, Bytes& out, bool& complete) {
    std::size_t pos = start; complete = false;
    for (;;) {
        std::size_t e = find(in, "\r\n", pos); if (e == std::string::npos) return true; // need more
        const std::string size_text(in.begin() + long(pos), in.begin() + long(e)); char* end = nullptr; const unsigned long n = std::strtoul(size_text.c_str(), &end, 16);
        if (end == size_text.c_str()) return false;
        if (n == 0) { complete = in.size() >= e + 4; return true; }
        if (out.size() + n > limit) return false;
        if (in.size() < e + 2 + n + 2) return true;
        out.insert(out.end(), in.begin() + long(e + 2), in.begin() + long(e + 2 + n)); pos = e + 2 + n + 2;
    }
}
}
bool parse_url(const std::string& url, const std::string& scheme, ParsedUrl& out, std::string& error) {
    const std::string prefix = scheme + "://";
    if (url.compare(0, 8, "https://") == 0 || url.compare(0, 6, "wss://") == 0) { error = "transport_unsupported: TLS is not built into the Linux host"; return false; }
    if (url.compare(0, prefix.size(), prefix) != 0) { error = "invalid_transport: expected " + prefix; return false; }
    for (unsigned char c : url) if (c < 0x21 || c == 0x7f) { error = "invalid_transport: control or space in URL"; return false; }
    std::string rest = url.substr(prefix.size()); const auto slash = rest.find('/');
    std::string authority = rest.substr(0, slash); out.path = slash == std::string::npos ? "/" : rest.substr(slash);
    if (authority.empty() || authority.find_first_of("@?#[]\\") != std::string::npos) {
        error = "invalid_transport: bad authority";
        return false;
    }
    out.port = 80;
    const auto colon = authority.find(':');
    if (colon != std::string::npos) {
        const auto* end = authority.data() + authority.size();
        unsigned port = 0;
        const auto converted = std::from_chars(authority.data() + colon + 1, end, port);
        if (converted.ec != std::errc{} || converted.ptr != end || port < 1 || port > 65535) {
            error = "invalid_transport: bad port";
            return false;
        }
        out.port = port;
        authority.resize(colon);
    }
    out.host = authority; if (out.host.empty()) { error = "invalid_transport: empty host"; return false; }
    return true;
}
std::string websocket_accept(const std::string& key) {
    const auto digest = sha1(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"); return base64(digest.data(), digest.size());
}
void NetworkTransport::emit(std::variant<TransportOpened, TransportData, TransportWriteCompleted, TransportResponseEvent, TransportClosed, TransportError> event) {
    MachineEvent out; out.now_ms = now_ms(); std::visit([&](auto&& v) { out.data = std::move(v); }, std::move(event)); sink_(std::move(out));
}
void NetworkTransport::fail(RequestKey key, const char* code, const std::string& message, DeliveryState delivery) {
    auto e = sc_error(code, message); e.retryable = std::strcmp(code, "transport_unavailable") == 0 || std::strcmp(code, "timeout") == 0; emit(TransportError{key, std::move(e), delivery});
}
void NetworkTransport::ws_close(bool send_close_frame) {
    if (ws_fd_ >= 0) { if (send_close_frame) ws_send_frame(8, nullptr, 0); ::close(ws_fd_); ws_fd_ = -1; }
    rx_.clear(); message_.clear(); fragmented_ = false;
}
void NetworkTransport::open(const OpenTransport& request) {
    if (open_) { fail(request.key, "busy", "Transport already open", DeliveryState::not_sent); return; }
    key_ = request.key; config_ = request.config; ParsedUrl url; std::string error;
    if (config_.kind == TransportConfig::Kind::http) {
        if (!parse_url(config_.base_url, "http", url, error)) { fail(key_, error.compare(0, 11, "transport_u") == 0 ? "transport_unsupported" : "invalid_transport", error, DeliveryState::not_sent); return; }
        open_ = true; emit(TransportOpened{key_}); return;
    }
    if (config_.kind != TransportConfig::Kind::websocket) { fail(key_, "invalid_transport", "Network transport handles http and websocket only", DeliveryState::not_sent); return; }
    if (!parse_url(config_.url, "ws", url, error)) { fail(key_, error.compare(0, 11, "transport_u") == 0 ? "transport_unsupported" : "invalid_transport", error, DeliveryState::not_sent); return; }
    const int fd = connect_tcp(stopping_, url, limits_.connect_timeout_ms, error); if (fd < 0) { fail(key_, "transport_unavailable", error, DeliveryState::not_sent); return; }
    std::random_device rd; std::uint8_t raw[16]; for (auto& b : raw) b = std::uint8_t(rd()); const std::string wskey = base64(raw, sizeof raw);
    const std::string req = "GET " + url.path + " HTTP/1.1\r\nHost: " + url.host + ":" + std::to_string(url.port) + "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: " + wskey + "\r\nSec-WebSocket-Version: 13\r\n\r\n";
    Bytes buf; bool eof = false;
    if (!send_all(stopping_, fd, reinterpret_cast<const std::uint8_t*>(req.data()), req.size(), limits_.write_timeout_ms) ||
        !read_until(stopping_, fd, buf, 16384, now_ms() + limits_.read_timeout_ms, eof, [](const Bytes& b) { return find(b, "\r\n\r\n") != std::string::npos; }) || find(buf, "\r\n\r\n") == std::string::npos) {
        ::close(fd); fail(key_, "transport_unavailable", "WebSocket handshake failed", DeliveryState::not_sent); return; }
    const std::size_t head_end = find(buf, "\r\n\r\n"); Head head;
    if (!parse_head(std::string(buf.begin(), buf.begin() + long(head_end + 2)), head, error) || head.status != 101 || lower(head.headers["upgrade"]) != "websocket" || head.headers["sec-websocket-accept"] != websocket_accept(wskey)) {
        ::close(fd); fail(key_, "transport_unavailable", "WebSocket upgrade refused or accept key wrong", DeliveryState::not_sent); return; }
    ws_fd_ = fd; open_ = true; rx_.assign(buf.begin() + long(head_end + 4), buf.end()); emit(TransportOpened{key_});
}
void NetworkTransport::http(const HttpRequest& r) {
    ParsedUrl url; std::string error;
    if (!open_ || config_.kind != TransportConfig::Kind::http || r.key.session_id != key_.session_id) { fail(r.key, "transport_unavailable", "HTTP session unavailable", DeliveryState::not_sent); return; }
    if (r.body.size() > limits_.max_write_bytes || r.path.empty() || r.path[0] != '/' || r.path.rfind("//", 0) == 0 || !token_ok(r.path, "\r\n \t")) { fail(r.key, "http_request_invalid", "Request body/path bound", DeliveryState::not_sent); return; }
    if (r.method != "GET" && r.method != "POST" && r.method != "PUT" && r.method != "DELETE") { fail(r.key, "http_method_unsupported", r.method, DeliveryState::not_sent); return; }
    if (r.headers.size() > 32) { fail(r.key, "resource_limit", "HTTP header count", DeliveryState::not_sent); return; }
    std::string headers; std::size_t header_bytes = 0;
    for (const auto& h : r.headers) {
        header_bytes += h.first.size() + h.second.size(); const std::string n = lower(h.first);
        if (header_bytes > 8192 || h.first.size() > 128 || h.second.size() > 4096 || !token_ok(h.first, "\r\n:") || h.second.find_first_of("\r\n") != std::string::npos || h.second.find('\0') != std::string::npos) { fail(r.key, "http_header_invalid", "Header injection/bound", DeliveryState::not_sent); return; }
        if (n == "host" || n == "content-length" || n == "connection" || n == "transfer-encoding") continue; // owned by this client
        headers += h.first + ": " + h.second + "\r\n";
    }
    parse_url(config_.base_url, "http", url, error); std::string base = url.path; while (base.size() > 1 && base.back() == '/') base.pop_back(); if (base == "/") base.clear();
    const std::string target = base + r.path;
    const int fd = connect_tcp(stopping_, url, limits_.connect_timeout_ms, error); if (fd < 0) { fail(r.key, "transport_unavailable", error, DeliveryState::not_sent); return; }
    std::string req = r.method + " " + target + " HTTP/1.1\r\nHost: " + url.host + ":" + std::to_string(url.port) + "\r\nConnection: close\r\nContent-Length: " + std::to_string(r.body.size()) + "\r\n" + headers + "\r\n";
    Bytes wire(req.begin(), req.end()); wire.insert(wire.end(), r.body.begin(), r.body.end());
    if (!send_all(stopping_, fd, wire.data(), wire.size(), limits_.write_timeout_ms)) { ::close(fd); fail(r.key, "transport_write_failed", "HTTP send incomplete", DeliveryState::outcome_unknown); return; }
    // A trickle of partial chunks must not renew the response budget.
    const auto response_deadline = now_ms() + limits_.read_timeout_ms;
    const std::size_t limit = limits_.max_response_bytes.value_or(1u << 20); Bytes buf; bool eof = false;
    if (!read_until(stopping_, fd, buf, limit + 16384, response_deadline, eof, [](const Bytes& b) { return find(b, "\r\n\r\n") != std::string::npos; }) || find(buf, "\r\n\r\n") == std::string::npos) {
        ::close(fd); fail(r.key, "timeout", "HTTP response headers incomplete", DeliveryState::outcome_unknown); return; }
    const std::size_t head_end = find(buf, "\r\n\r\n"); Head head;
    if (!parse_head(std::string(buf.begin(), buf.begin() + long(head_end + 2)), head, error)) { ::close(fd); fail(r.key, "http_response_invalid", error, DeliveryState::outcome_unknown); return; }
    TransportResponse response; response.status = head.status; response.headers = head.headers; response.delivery_state = DeliveryState::acknowledged;
    const std::size_t body_start = head_end + 4; const bool chunked = lower(head.headers["transfer-encoding"]).find("chunked") != std::string::npos;
    const auto cl = head.headers.find("content-length");
    if (chunked) {
        bool complete = false; Bytes body;
        for (;;) {
            body.clear(); if (!dechunk(buf, body_start, limit, body, complete)) { ::close(fd); fail(r.key, "resource_limit", "HTTP chunked body invalid or over limit", DeliveryState::outcome_unknown); return; }
            if (complete) break;
            const auto previous_size = buf.size();
            if (eof || !read_until(stopping_, fd, buf, limit * 2 + 16384, response_deadline, eof, [previous_size](const Bytes& b) { return b.size() > previous_size; })) { ::close(fd); fail(r.key, "timeout", "HTTP chunked body incomplete", DeliveryState::outcome_unknown); return; }
        }
        response.body = std::move(body);
    } else if (cl != head.headers.end()) {
        const unsigned long expected = std::strtoul(cl->second.c_str(), nullptr, 10);
        if (expected > limit) { ::close(fd); fail(r.key, "resource_limit", "HTTP response over limit", DeliveryState::outcome_unknown); return; }
        if (!read_until(stopping_, fd, buf, limit + head_end + 4 + 16384, response_deadline, eof, [&](const Bytes& b) { return b.size() >= body_start + expected; }) || buf.size() < body_start + expected) { ::close(fd); fail(r.key, "timeout", "HTTP body shorter than Content-Length", DeliveryState::outcome_unknown); return; }
        response.body.assign(buf.begin() + long(body_start), buf.begin() + long(body_start + expected));
    } else {
        if (!read_until(stopping_, fd, buf, limit + body_start, response_deadline, eof, [](const Bytes&) { return false; }) && !eof) { ::close(fd); fail(r.key, buf.size() > limit + body_start ? "resource_limit" : "timeout", "HTTP body unbounded or timed out", DeliveryState::outcome_unknown); return; }
        response.body.assign(buf.begin() + long(std::min(body_start, buf.size())), buf.end());
    }
    ::close(fd); emit(TransportResponseEvent{r.key, std::move(response)});
}
bool NetworkTransport::ws_send_frame(unsigned opcode, const std::uint8_t* data, std::size_t size) {
    if (ws_fd_ < 0) return false;
    Bytes f; f.push_back(std::uint8_t(0x80 | opcode));
    if (size < 126) f.push_back(std::uint8_t(0x80 | size)); else if (size <= 0xffff) { f.push_back(0x80 | 126); f.push_back(std::uint8_t(size >> 8)); f.push_back(std::uint8_t(size)); }
    else { f.push_back(0x80 | 127); for (int i = 7; i >= 0; --i) f.push_back(std::uint8_t(std::uint64_t(size) >> (8 * i))); }
    std::random_device rd; std::uint8_t mask[4]; for (auto& m : mask) m = std::uint8_t(rd()); f.insert(f.end(), mask, mask + 4);
    for (std::size_t i = 0; i < size; ++i) f.push_back(std::uint8_t(data[i] ^ mask[i % 4]));
    return send_all(stopping_, ws_fd_, f.data(), f.size(), limits_.write_timeout_ms);
}
void NetworkTransport::websocket_send(const WebsocketSend& r, WebsocketFrameType type) {
    if (r.bytes.size() > limits_.max_write_bytes) { fail(r.key, "resource_limit", "WebSocket message bound", DeliveryState::not_sent); return; }
    if (ws_fd_ < 0 || !(r.key.session_id == key_.session_id)) { fail(r.key, "transport_unavailable", "WebSocket unavailable", DeliveryState::not_sent); return; }
    const unsigned opcode = type == WebsocketFrameType::binary ? 2 : 1;
    if (!ws_send_frame(opcode, r.bytes.data(), r.bytes.size())) { fail(r.key, "transport_write_failed", "WebSocket send incomplete", DeliveryState::outcome_unknown); return; }
    emit(TransportWriteCompleted{r.key, r.bytes.size(), DeliveryState::sent_unacknowledged});
}
void NetworkTransport::close(const CloseTransport& r) {
    if (!open_ || !(r.key == key_)) return;
    ws_close(true); open_ = false; emit(TransportClosed{key_});
}
void NetworkTransport::poll() {
    if (ws_fd_ < 0) return;
    const char* read_failure = nullptr;
    std::size_t remaining = limits_.max_receive_work_per_turn;
    while (remaining) {
        std::uint8_t tmp[2048]; const ssize_t n = ::recv(ws_fd_, tmp, std::min(sizeof tmp, remaining), 0);
        if (n > 0) { remaining -= std::size_t(n); rx_.insert(rx_.end(), tmp, tmp + n); if (rx_.size() > limits_.max_receive_bytes + 14) break; continue; }
        if (n == 0) { read_failure = "WebSocket peer closed"; break; }
        if (errno == EAGAIN || errno == EINTR) break;
        read_failure = "WebSocket read failed";
        break;
    }
    while (rx_.size() >= 2) { // frame parser
        const bool fin = rx_[0] & 0x80; const unsigned op = rx_[0] & 15; const bool masked = rx_[1] & 0x80; std::uint64_t len = rx_[1] & 127; std::size_t off = 2;
        if ((rx_[0] & 0x70) || masked) { ws_close(true); open_ = false; fail(key_, "protocol_error", "Invalid WebSocket frame", DeliveryState::outcome_unknown); emit(TransportClosed{key_}); return; }
        if (len == 126) { if (rx_.size() < 4) break; len = (std::uint64_t(rx_[2]) << 8) | rx_[3]; off = 4; }
        else if (len == 127) { if (rx_.size() < 10) break; len = 0; for (int i = 0; i < 8; ++i) len = (len << 8) | rx_[std::size_t(2 + i)]; off = 10; }
        if (len > limits_.max_receive_bytes) { ws_close(true); open_ = false; fail(key_, "resource_limit", "WebSocket message over limit", DeliveryState::outcome_unknown); emit(TransportClosed{key_}); return; }
        if (rx_.size() < off + len) break;
        Bytes payload(rx_.begin() + long(off), rx_.begin() + long(off + len)); rx_.erase(rx_.begin(), rx_.begin() + long(off + len));
        if (op >= 8) { // control frames never reach the machine protocol
            if (op == 9) ws_send_frame(10, payload.data(), payload.size());
            if (op == 8) { ws_close(true); open_ = false; emit(TransportClosed{key_}); return; }
            continue;
        }
        if (op == 1 || op == 2) { if (fragmented_) { ws_close(true); open_ = false; fail(key_, "protocol_error", "Data frame inside fragmented message", DeliveryState::outcome_unknown); emit(TransportClosed{key_}); return; } message_.clear(); binary_ = op == 2; }
        else if (op != 0 || !fragmented_) { ws_close(true); open_ = false; fail(key_, "protocol_error", "Unexpected continuation", DeliveryState::outcome_unknown); emit(TransportClosed{key_}); return; }
        if (message_.size() + payload.size() > limits_.max_receive_bytes) { ws_close(true); open_ = false; fail(key_, "resource_limit", "WebSocket message over limit", DeliveryState::outcome_unknown); emit(TransportClosed{key_}); return; }
        message_.insert(message_.end(), payload.begin(), payload.end()); fragmented_ = !fin;
        if (fin) emit(TransportData{key_, std::move(message_)}), message_.clear();
    }
    // A controller can send its last reply and close before the next poll.
    if (read_failure) {
        ws_close(false);
        open_ = false;
        fail(key_, "transport_closed", read_failure, DeliveryState::outcome_unknown);
        emit(TransportClosed{key_});
    }
}
}
