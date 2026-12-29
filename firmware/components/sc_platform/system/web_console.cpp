#include "sc_platform/web_console.hpp"
#if CONFIG_SC_WEB_CONSOLE
#include "sc_platform/debug.hpp"
#include "sc_platform/http_file.hpp"
#include "sc_platform/shell_text.hpp"
#include <esp_http_server.h>
#include <esp_log.h>
#include <sys/socket.h>
#include <cerrno>
#include <cstdlib>
#include <string>
#include <vector>

#if defined(SC_CONSOLE_DEFLATE)
#include "sc_platform/http_encoding.hpp"
#include "web_console.generated.hpp"
#include <miniz.h>
#include <memory>
#include <new>
#else
extern const char console_html_start[] asm("_binary_console_html_start");
extern const char console_html_end[] asm("_binary_console_html_end");
#endif

namespace smoothie_control::platform {
namespace {
constexpr size_t max_body_bytes = 4000;      // one console command line, including a base64 file chunk
constexpr unsigned command_timeout_ms = 25000;
httpd_handle_t server = nullptr;

esp_err_t page(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
#if defined(SC_CONSOLE_DEFLATE)
    char accept[256]{};
    const auto length = httpd_req_get_hdr_value_len(req, "Accept-Encoding");
    if (length >= sizeof(accept) ||
        (length && httpd_req_get_hdr_value_str(req, "Accept-Encoding", accept, sizeof(accept)) != ESP_OK))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid Accept-Encoding");
    if (httpd_resp_set_hdr(req, "Vary", "Accept-Encoding") != ESP_OK) return ESP_FAIL;
    const auto coding = http_encoding::choose({accept, length});
    if (coding == http_encoding::Coding::unacceptable) {
        httpd_resp_set_status(req, "406 Not Acceptable");
        return httpd_resp_send(req, nullptr, 0);
    }
    if (coding == http_encoding::Coding::deflate) {
        if (httpd_resp_set_hdr(req, "Content-Encoding", "deflate") != ESP_OK) return ESP_FAIL;
        return httpd_resp_send(req, reinterpret_cast<const char*>(console_deflate), sizeof(console_deflate));
    }
    // Diagnostic clients may require plain HTML. Keep the ROM decoder's
    // workspace off the small HTTP task stack and check the whole zlib stream.
    std::unique_ptr<tinfl_decompressor> decoder(new (std::nothrow) tinfl_decompressor);
    std::unique_ptr<uint8_t[]> html(new (std::nothrow) uint8_t[console_html_size]);
    if (!decoder || !html) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Console memory");
    tinfl_init(decoder.get());
    size_t input = sizeof(console_deflate), output = console_html_size;
    const auto result = tinfl_decompress(decoder.get(), console_deflate, &input, html.get(), html.get(), &output,
                                        TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    if (result != TINFL_STATUS_DONE || output != console_html_size || input != sizeof(console_deflate))
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Console decompression");
    return httpd_resp_send(req, reinterpret_cast<const char*>(html.get()), output);
#else
    // The embedded text file is NUL-terminated; do not send the terminator.
    return httpd_resp_send(req, console_html_start, console_html_end - console_html_start - 1);
#endif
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
    bool taken = true;
    ShellText text([&](const std::string& l) {
        std::string r;
        if (!debug_remote_command(l, r, command_timeout_ms)) { taken = false; return std::string("ERR busy"); }
        return r;
    });
    auto reply = text.execute_web(line);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    if (!taken) reply = "ERR busy";
    return httpd_resp_send(req, reply.data(), reply.size());
}

// GET /f?p=<absolute SD path>[&dl=1]. Read binary slices on the scheduler
// with ContentFiles, then send them outside the volume guard. Exact lengths
// support media seeking. Abort the socket on a changed file or a short read.
// A long stream still occupies the single HTTP server task.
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
        if (n < 0 && errno == EINTR) continue;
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

    hf::Download stream(path);
    if (!debug_remote_download(stream, command_timeout_ms)) {
        if (stream.missing()) reply_status(req, "404 Not Found", "not a file");
        else reply_status(req, "503 Service Unavailable", "storage unavailable");
        return ESP_OK;
    }
    const uint64_t size = stream.size();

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
    std::string head;
    head.reserve(256 + (download ? path.size() : 0));
    head = partial ? "HTTP/1.1 206 Partial Content\r\n" : "HTTP/1.1 200 OK\r\n";
    head += "Content-Type: " + hf::content_type(path) + "\r\n";
    head += "Content-Length: " + std::to_string(length) + "\r\n";
    head += "Accept-Ranges: bytes\r\nX-SC-Stamp: " + stream.stamp() + "\r\n";
    if (partial) head += "Content-Range: bytes " + std::to_string(first) + "-" + std::to_string(last) + "/" + std::to_string(size) + "\r\n";
    if (download) {
        head += "Content-Disposition: attachment; filename=\"";
        head.append(path, path.rfind('/') + 1, std::string::npos);
        head += "\"\r\n";
    } else {
        head += "Content-Disposition: inline\r\n";
    }
    head += "Cache-Control: no-store\r\n\r\n";
    const int fd = httpd_req_to_sockfd(req);
    if (!send_all(fd, head.data(), head.size())) return ESP_FAIL;

    uint64_t offset = first, remaining = length;
    while (remaining) {
        const auto want = size_t(std::min<uint64_t>(remaining, hf::Download::block_size));
        if (!stream.range(offset, want) || !debug_remote_download(stream, command_timeout_ms)) return ESP_FAIL;
        if (!send_all(fd, reinterpret_cast<const char*>(stream.data().data()), want)) return ESP_FAIL;
        offset += want;
        remaining -= want;
    }
    return ESP_OK;
}
}  // namespace

static bool start_server() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 4608;
    config.max_open_sockets = 2;
    config.max_uri_handlers = 5;
    config.lru_purge_enable = true;
    config.recv_wait_timeout = 4;
    config.send_wait_timeout = 8;
    if (httpd_start(&server, &config) != ESP_OK) {
        server = nullptr;
        ESP_LOGW("sc_web", "web console failed to start");
        return false;
    }
    return true;
}

bool web_console_start() {
    // The scheduler retries startup after resource pressure. Resume with
    // the missing route and register the command endpoint last.
    static const httpd_uri_t routes[]{
        {.uri = "/", .method = HTTP_GET, .handler = page, .user_ctx = nullptr},
        {.uri = "/favicon.ico", .method = HTTP_GET, .handler = favicon, .user_ctx = nullptr},
        {.uri = "/f", .method = HTTP_GET, .handler = file, .user_ctx = nullptr},
        {.uri = "/api/cmd", .method = HTTP_POST, .handler = command, .user_ctx = nullptr},
    };
    static size_t registered = 0;
    constexpr size_t count = sizeof(routes) / sizeof(routes[0]);
    if (registered == count) return true;
    if (!server && !start_server()) return false;
    while (registered < count) {
        const auto status = httpd_register_uri_handler(server, &routes[registered]);
        if (status != ESP_OK) {
            ESP_LOGW("sc_web", "cannot register %s: %s", routes[registered].uri, esp_err_to_name(status));
            return false;
        }
        ++registered;
    }
    ESP_LOGI("sc_web", "web console listening on port 80");
    return true;
}
}
#endif
