#include "sc_platform/web_console.hpp"
#if CONFIG_SC_WEB_CONSOLE
#include "sc_platform/debug.hpp"
#include "sc_platform/http_file.hpp"
#include "sc_platform/shell_text.hpp"
#include <esp_http_server.h>
#include <esp_log.h>
#include <sstream>
#include <sys/socket.h>
#include <cerrno>
#include <cstdlib>
#include <string>
#include <vector>

extern const char console_html_start[] asm("_binary_console_html_start");
extern const char console_html_end[] asm("_binary_console_html_end");

namespace smoothie_control::platform {
namespace {
constexpr size_t max_body_bytes = 4000;      // one console command line, including a base64 file chunk
constexpr unsigned command_timeout_ms = 25000;
httpd_handle_t server = nullptr;

esp_err_t page(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    // The embedded text file is NUL-terminated; do not send the terminator.
    return httpd_resp_send(req, console_html_start, console_html_end - console_html_start - 1);
}

esp_err_t favicon(httpd_req_t* req) {
    httpd_resp_set_status(req, "204 No Content");
    return httpd_resp_send(req, nullptr, 0);
}

esp_err_t command(httpd_req_t* req) {
    if (req->content_len == 0 || req->content_len > max_body_bytes) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "body must be one console command");
        return ESP_OK;
    }
    std::string line(req->content_len, '\0');
    size_t got = 0;
    unsigned timeouts = 0;
    while (got < line.size()) {
        const int n = httpd_req_recv(req, &line[got], line.size() - got);
        if (n == HTTPD_SOCK_ERR_TIMEOUT) {
            // A client that stops sending mid-body must not hold the single server task forever.
            if (++timeouts >= 2) { httpd_resp_send_err(req, HTTPD_408_REQ_TIMEOUT, "request body incomplete"); return ESP_OK; }
            continue;
        }
        if (n <= 0) return ESP_FAIL;
        got += size_t(n);
    }
    // A client that gave up (browser timeout, closed tab, curl -m) leaves its request in the server's queue. Running it
    // anyway costs the single server task the whole command and made every later request wait behind a pile of dead
    // ones (measured: a few seconds of impatient clients froze the API for 45 s up to 14 minutes). The body is already
    // read, so a peer that has closed shows as end-of-stream here: drop the request without executing it.
    {
        char probe;
        const int peek = recv(httpd_req_to_sockfd(req), &probe, 1, MSG_PEEK | MSG_DONTWAIT);
        if (peek == 0 || (peek < 0 && errno != EWOULDBLOCK && errno != EAGAIN)) return ESP_FAIL;
    }
    std::string reply;
    bool taken = true;
    // "--machine" anywhere in the line selects the compact machine format that programs (and this page) parse;
    // otherwise the reply is formatted for a person, like the real ls/df/cat tools.
    std::string machine_line;
    bool machine = false;
    {
        std::istringstream words(line);
        std::string w;
        while (words >> w) {
            if (w == "--machine") { machine = true; continue; }
            machine_line += (machine_line.empty() ? "" : " ") + w;
        }
    }
    // Both formats go through ShellText: the board only knows its own commands, so host-side ones (free, uptime,
    // help, man, aliases, optional "fs" prefix) are answered by ShellText in the machine format when --machine is set.
    ShellText text([&](const std::string& l) {
        std::string r;
        if (!debug_remote_command(l, r, command_timeout_ms)) { taken = false; return std::string("ERR busy"); }
        return r;
    });
    reply = machine ? text.execute_machine(machine_line) : text.execute(line);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    if (!taken) reply = "ERR busy";
    return httpd_resp_send(req, reply.data(), reply.size());
}

// GET /f?p=<percent-encoded absolute SD path>[&dl=1]: streams the raw file.
//
// Design:
//  * Reads go through the same path as the console's "fs cat": debug_remote_command() runs "fs stat" / "fs cat" on the
//    scheduler thread, inside the storage layer's SD ownership mutex (with_writable_sd). A direct fopen from this HTTP
//    task would bypass that mutex and race with maintenance/USB-storage handoff, so it is not done. No lock is held
//    here, in particular none across socket sends. The price is throughput: one scheduler round trip per 1152-byte
//    slice (base64 on the wire, decoded here), so a large video streams slowly.
//  * The response is written with raw send() on the socket after hand-built headers, because esp_http_server's chunk
//    API forces "Transfer-Encoding: chunked" and cannot produce an exact Content-Length (needed for 206 seeking).
//    Memory: one 1152-byte slice buffer plus the console's own reply string; nothing is buffered per file.
//  * Without a Range header the whole file is answered with 200 and its true Content-Length, whatever its size (never a
//    truncated 200). Each slice send is checked; a stalled client (SO_SNDTIMEO = send_wait_timeout, 8 s), a short read,
//    or an "ERR" from storage mid-stream aborts the response by returning ESP_FAIL so httpd closes the connection and
//    the client sees a truncated body. A valid single "Range: bytes=a-b | a- | -n" answers 206 with Content-Range;
//    multi-range or malformed Range headers are ignored (200); an unsatisfiable one gets 416.
//  * Limit: the single server task is busy for the whole stream, so other web requests wait (one big download blocks
//    the console); clients should use Range for large media.
constexpr size_t slice_bytes = 1152;  // same slice size the console's file reader uses

void reply_status(httpd_req_t* req, const char* status, const char* body, const char* extra_name = nullptr, const char* extra_value = nullptr) {
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    if (extra_name) httpd_resp_set_hdr(req, extra_name, extra_value);
    httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
}

bool send_all(int fd, const char* data, size_t len) {
    while (len) {
        const int n = send(fd, data, len, 0);  // blocks up to the socket's send timeout, then fails with EAGAIN
        if (n <= 0) return false;
        data += n; len -= size_t(n);
    }
    return true;
}

esp_err_t file(httpd_req_t* req) {
    namespace hf = http_file;
    const size_t qlen = httpd_req_get_url_query_len(req);
    if (qlen == 0 || qlen > 600) { reply_status(req, "400 Bad Request", "missing or oversized query"); return ESP_OK; }
    std::string query(qlen + 1, '\0');
    if (httpd_req_get_url_query_str(req, &query[0], query.size()) != ESP_OK) { reply_status(req, "400 Bad Request", "bad query"); return ESP_OK; }
    char raw[368] = {0};
    if (httpd_query_key_value(query.c_str(), "p", raw, sizeof raw) != ESP_OK) { reply_status(req, "400 Bad Request", "missing p"); return ESP_OK; }
    char dlv[8] = {0};
    const bool download = httpd_query_key_value(query.c_str(), "dl", dlv, sizeof dlv) == ESP_OK && dlv[0] == '1';
    std::string path;
    if (!hf::percent_decode(raw, path) || !hf::valid_path(path)) { reply_status(req, "400 Bad Request", "invalid path"); return ESP_OK; }

    std::string r;
    if (!debug_remote_command("fs stat " + path, r, command_timeout_ms) || r == "ERR busy") { reply_status(req, "503 Service Unavailable", "storage busy"); return ESP_OK; }
    if (r.rfind("OK f ", 0) != 0) {
        if (r == "ERR missing" || r.rfind("OK d", 0) == 0) reply_status(req, "404 Not Found", "not a file");
        else reply_status(req, "503 Service Unavailable", "storage unavailable");  // e.g. card not mounted or handed to USB
        return ESP_OK;
    }
    const uint64_t size = strtoull(r.c_str() + 5, nullptr, 10);

    hf::Range range;
    {
        const size_t hlen = httpd_req_get_hdr_value_len(req, "Range");
        if (hlen > 0 && hlen < 100) {
            std::string h(hlen + 1, '\0');
            if (httpd_req_get_hdr_value_str(req, "Range", &h[0], h.size()) == ESP_OK) { h.resize(hlen); range = hf::parse_range(h, size); }
        }
    }
    if (range.kind == hf::RangeKind::unsatisfiable) {
        const std::string cr = "bytes */" + std::to_string(size);
        reply_status(req, "416 Range Not Satisfiable", "range not satisfiable", "Content-Range", cr.c_str());
        return ESP_OK;
    }
    // Do not start a long stream for a client that already left.
    {
        char probe;
        const int peek = recv(httpd_req_to_sockfd(req), &probe, 1, MSG_PEEK | MSG_DONTWAIT);
        if (peek == 0 || (peek < 0 && errno != EWOULDBLOCK && errno != EAGAIN)) return ESP_FAIL;
    }

    const bool partial = range.kind == hf::RangeKind::partial;
    const uint64_t first = partial ? range.first : 0;
    const uint64_t last = partial ? range.last : (size ? size - 1 : 0);
    const uint64_t length = size == 0 ? 0 : last - first + 1;
    const std::string name = path.substr(path.rfind('/') + 1);
    std::string head = partial ? "HTTP/1.1 206 Partial Content\r\n" : "HTTP/1.1 200 OK\r\n";
    head += "Content-Type: " + hf::content_type(path) + "\r\n";
    head += "Content-Length: " + std::to_string(length) + "\r\n";
    head += "Accept-Ranges: bytes\r\n";
    if (partial) head += "Content-Range: bytes " + std::to_string(first) + "-" + std::to_string(last) + "/" + std::to_string(size) + "\r\n";
    head += download ? "Content-Disposition: attachment; filename=\"" + name + "\"\r\n" : std::string("Content-Disposition: inline\r\n");
    head += "Cache-Control: no-store\r\n\r\n";
    const int fd = httpd_req_to_sockfd(req);
    if (!send_all(fd, head.data(), head.size())) return ESP_FAIL;

    std::vector<uint8_t> data;
    data.reserve(slice_bytes);
    uint64_t offset = first, remaining = length;
    while (remaining) {
        const size_t want = size_t(remaining < slice_bytes ? remaining : slice_bytes);
        if (!debug_remote_command("fs cat " + path + " " + std::to_string(offset) + " " + std::to_string(want), r, command_timeout_ms)) return ESP_FAIL;
        // Reply: "OK <count> <base64>".
        if (r.rfind("OK ", 0) != 0) return ESP_FAIL;
        char* end = nullptr;
        const unsigned long count = strtoul(r.c_str() + 3, &end, 10);
        const std::string b64 = end && *end == ' ' ? std::string(end + 1) : std::string();
        if (count != want || !SdShell::b64_decode(b64, data) || data.size() != want) return ESP_FAIL;  // file shrank or storage error: truncate by closing
        if (!send_all(fd, reinterpret_cast<const char*>(data.data()), data.size())) return ESP_FAIL;
        offset += want; remaining -= want;
    }
    return ESP_OK;
}
}  // namespace

bool web_console_start() {
    if (server) return true;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 6144;
    config.max_open_sockets = 3;
    config.max_uri_handlers = 5;
    config.lru_purge_enable = true;
    config.recv_wait_timeout = 4;
    config.send_wait_timeout = 8;
    if (httpd_start(&server, &config) != ESP_OK) {
        server = nullptr;
        ESP_LOGW("sc_web", "web console failed to start");
        return false;
    }
    const httpd_uri_t root{.uri = "/", .method = HTTP_GET, .handler = page, .user_ctx = nullptr};
    const httpd_uri_t cmd{.uri = "/api/cmd", .method = HTTP_POST, .handler = command, .user_ctx = nullptr};
    const httpd_uri_t icon{.uri = "/favicon.ico", .method = HTTP_GET, .handler = favicon, .user_ctx = nullptr};
    httpd_register_uri_handler(server, &root);
    httpd_register_uri_handler(server, &icon);
    httpd_register_uri_handler(server, &cmd);
    const httpd_uri_t raw_file{.uri = "/f", .method = HTTP_GET, .handler = file, .user_ctx = nullptr};
    httpd_register_uri_handler(server, &raw_file);
    ESP_LOGI("sc_web", "web console listening on port 80");
    return true;
}
}
#endif
