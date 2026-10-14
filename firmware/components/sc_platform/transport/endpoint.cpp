#include "sc_platform/endpoint.hpp"
#include "http_parser.h"
#ifdef ESP_PLATFORM
#include "lwip/inet.h"
#include "lwip/sockets.h"
#else
#include <arpa/inet.h>
#endif

namespace smoothie_control::platform {
Status validate_endpoint(const std::string &url, bool websocket) {
    const auto invalid = [] { return Status::failure("endpoint_invalid", "Invalid credential-free endpoint URL"); };
    if (url.empty() || url.size() > 2048)
        return invalid();
    const auto hexadecimal = [](unsigned char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    };
    for (size_t i = 0; i < url.size(); ++i) {
        const auto c = static_cast<unsigned char>(url[i]);
        // Reject ambiguous URL normalization and unescaped non-ASCII bytes;
        // adapters must send exactly the admitted endpoint, without rewriting it.
        if (c <= 0x20 || c >= 0x7f || c == '\\' || c == '#')
            return invalid();
        if (c == '%' && (i + 2 >= url.size() || !hexadecimal(url[i + 1]) || !hexadecimal(url[i + 2])))
            return invalid();
    }
    const auto scheme_end = url.find("://");
    if (scheme_end == std::string::npos)
        return invalid();
    const auto scheme = url.substr(0, scheme_end);
    if (websocket ? (scheme != "ws" && scheme != "wss") : (scheme != "http" && scheme != "https"))
        return invalid();
    http_parser_url parsed{};
    if (http_parser_parse_url(url.data(), url.size(), 0, &parsed) != 0)
        return invalid();
    const auto present = [&parsed](http_parser_url_fields field) { return (parsed.field_set & (1u << field)) != 0; };
    if (!present(UF_SCHEMA) || !present(UF_HOST) || parsed.field_data[UF_HOST].len == 0 || present(UF_USERINFO) ||
        present(UF_FRAGMENT) || (present(UF_PORT) && parsed.port == 0))
        return invalid();
    const auto host = url.substr(parsed.field_data[UF_HOST].off, parsed.field_data[UF_HOST].len);
    // The SDK parser checks brackets and characters but not IPv6 group counts.
    // Scoped IPv6 addresses are deliberately excluded until adapter scope
    // handling is specified; no DNS query or socket is opened during admission.
    if (parsed.field_data[UF_HOST].off > 0 && url[parsed.field_data[UF_HOST].off - 1] == '[') {
#if defined(ESP_PLATFORM) && !CONFIG_LWIP_IPV6
        return invalid(); // This firmware configuration cannot connect IPv6.
#else
        in6_addr address{};
        if (inet_pton(AF_INET6, host.c_str(), &address) != 1)
            return invalid();
#endif
    }
    return {};
}
} // namespace smoothie_control::platform
