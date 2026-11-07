#pragma once
#include "base.hpp"
namespace smoothie_control::platform {
struct HttpResult {
    Status status;
    int code = 0;
    std::string body;
};
// Bounded HTTP(S) GET for small public status documents. HTTPS authenticates
// the endpoint with the configured certificate bundle. No redirects; a body
// above max_body fails instead of truncating.
// Blocking; call from a worker, never from the UI turn.
HttpResult http_get(const std::string &url, size_t max_body = 4096, unsigned timeout_ms = 5000);
} // namespace smoothie_control::platform
