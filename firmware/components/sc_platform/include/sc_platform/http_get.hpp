#pragma once
#include "base.hpp"
namespace smoothie_control::platform {
struct HttpResult {
    Status status;
    int code = 0;
    std::string body;
    unsigned retry_after_ms = 0;
};
// Bounded HTTP(S) GET for small public status documents. HTTPS authenticates
// the endpoint with the configured certificate bundle. No redirects; a body
// above max_body fails instead of truncating.
// Blocking; call from a worker, never from the UI turn.
HttpResult http_get(const std::string &url, size_t max_body = 4096, unsigned timeout_ms = 5000);
/** Send bounded JSON to a configured HTTPS service. No redirects or credentials. */
HttpResult http_post_json(const std::string& url, std::string_view json, size_t max_body,
                          unsigned timeout_ms, const Operation& operation);
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
HttpResult http_post_kilo_screen_json(std::string_view json, size_t max_body, const Operation& operation);
#endif
} // namespace smoothie_control::platform
