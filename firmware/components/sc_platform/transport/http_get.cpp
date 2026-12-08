#include "sc_platform/http_get.hpp"
#include <algorithm>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <strings.h>
namespace smoothie_control::platform {
namespace {
HttpResult request(const std::string& url, size_t max_body, unsigned timeout_ms,
                   std::string_view json, const Operation* operation) {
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
    if (operation) {
        config.user_data = &result;
        config.event_handler = [](esp_http_client_event_t* event) -> esp_err_t {
            if (event->event_id != HTTP_EVENT_ON_HEADER || !event->header_key || !event->header_value ||
                strcasecmp(event->header_key, "Retry-After") != 0) return ESP_OK;
            auto& reply = *static_cast<HttpResult*>(event->user_data);
            unsigned seconds = 0;
            for (const char digit : std::string_view(event->header_value)) {
                if (digit < '0' || digit > '9') {
                    reply.retry_after_ms = 0;
                    return ESP_OK;
                }
                seconds = std::min(5u, seconds * 10 + unsigned(digit - '0'));
            }
            reply.retry_after_ms = seconds * 1000;
            return ESP_OK;
        };
    }
    if (secure) config.crt_bundle_attach = esp_crt_bundle_attach;
    struct Client {
        esp_http_client_handle_t value;
        ~Client() { if (value) esp_http_client_cleanup(value); }
    } client{esp_http_client_init(&config)};
    if (!client.value) {
        result.status = Status::failure("resource_limit", "HTTP client");
        return result;
    }
    const auto cancelled = [&] { return operation && (operation->cancelled() || operation->expired()); };
    const auto cancellation = [&] { return Status::failure(operation->cancelled() ? "cancelled" : "timeout", "HTTP request ended"); };
    if (cancelled()) { result.status = cancellation(); return result; }
    if (operation) {
        result.status = idf_status(esp_http_client_set_method(client.value, HTTP_METHOD_POST), "HTTP method");
        if (result.status.ok()) result.status = idf_status(esp_http_client_set_header(client.value, "Content-Type", "application/json"), "HTTP header");
        if (result.status.ok()) result.status = idf_status(esp_http_client_set_header(client.value, "Accept", "application/json"), "HTTP header");
        if (!result.status.ok()) return result;
    }
    result.status = idf_status(esp_http_client_open(client.value, static_cast<int>(json.size())), "HTTP open");
    if (!result.status.ok())
        return result;
    for (size_t sent = 0; sent < json.size();) {
        if (cancelled()) { result.status = cancellation(); return result; }
        const auto count = esp_http_client_write(client.value, json.data() + sent, static_cast<int>(json.size() - sent));
        if (count <= 0) { result.status = Status::failure("http_write_failed", "JSON body write failed"); return result; }
        sent += static_cast<size_t>(count);
    }
    if (cancelled()) { result.status = cancellation(); return result; }
    const auto length = esp_http_client_fetch_headers(client.value);
    result.code = esp_http_client_get_status_code(client.value);
    if (length > 0 && uint64_t(length) > max_body)
        result.status = Status::failure("http_response_too_large", "Content-Length above bound");
    char buffer[512];
    while (result.status.ok()) {
        if (cancelled()) { result.status = cancellation(); break; }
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
} // namespace

HttpResult http_get(const std::string& url, size_t max_body, unsigned timeout_ms) {
    return request(url, max_body, timeout_ms, {}, nullptr);
}

HttpResult http_post_json(const std::string& url, std::string_view json, size_t max_body,
                         unsigned timeout_ms, const Operation& operation) {
    if (url.compare(0, 8, "https://") != 0 || url.find_first_of("@#\\ \t\r\n") != std::string::npos)
        return {Status::failure("http_url_invalid", "Generation requires an HTTPS service URL without credentials"), 0, {}};
    if (json.empty() || json.size() > 2 * 1024 * 1024 || !timeout_ms || timeout_ms > 60000)
        return {Status::failure("http_request_limit", "Generation request exceeds the HTTP limits"), 0, {}};
    return request(url, max_body, timeout_ms, json, &operation);
}
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
HttpResult http_post_kilo_screen_json(std::string_view json, size_t max_body, const Operation& operation) {
    constexpr auto url = "https://ai-gateway.kilo.ai/api/v1/chat/completions";
    return request(url, max_body, 55000, json, &operation);
}
#endif
} // namespace smoothie_control::platform
