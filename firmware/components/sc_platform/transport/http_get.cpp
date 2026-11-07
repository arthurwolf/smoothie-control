#include "sc_platform/http_get.hpp"
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
namespace smoothie_control::platform {
HttpResult http_get(const std::string &url, size_t max_body, unsigned timeout_ms) {
    HttpResult result;
    const bool secure = url.compare(0, 8, "https://") == 0;
    const size_t scheme_size = secure ? 8 : 7;
    if ((!secure && url.compare(0, 7, "http://") != 0) || url.size() > 256 || url.size() <= scheme_size) {
        result.status = Status::failure("http_url_invalid", "Only http:// or https:// URLs up to 256 bytes");
        return result;
    }
    esp_http_client_config_t config{};
    config.url = url.c_str();
    config.timeout_ms = int(timeout_ms);
    config.buffer_size = 1024;
    config.disable_auto_redirect = true;
    if (secure) config.crt_bundle_attach = esp_crt_bundle_attach;
    struct Client {
        esp_http_client_handle_t value;
        ~Client() { if (value) esp_http_client_cleanup(value); }
    } client{esp_http_client_init(&config)};
    if (!client.value) {
        result.status = Status::failure("resource_limit", "HTTP client");
        return result;
    }
    result.status = idf_status(esp_http_client_open(client.value, 0), "HTTP open");
    if (!result.status.ok())
        return result;
    const auto length = esp_http_client_fetch_headers(client.value);
    result.code = esp_http_client_get_status_code(client.value);
    if (length > 0 && uint64_t(length) > max_body)
        result.status = Status::failure("http_response_too_large", "Content-Length above bound");
    char buffer[512];
    while (result.status.ok()) {
        const int count = esp_http_client_read(client.value, buffer, sizeof buffer);
        if (count < 0) {
            result.status = Status::failure("http_read_failed", "Body read");
            break;
        }
        if (count == 0) {
            if (!esp_http_client_is_complete_data_received(client.value))
                result.status = Status::failure("http_incomplete", "Body ended early");
            break;
        }
        if (result.body.size() + size_t(count) > max_body) {
            result.status = Status::failure("http_response_too_large", "Body above bound");
            break;
        }
        result.body.append(buffer, size_t(count));
    }
    esp_http_client_close(client.value);
    if (!result.status.ok())
        result.body.clear();
    return result;
}
} // namespace smoothie_control::platform
