#include "../src/controller_identity.hpp"
#include "smoothieware_v2_staging.hpp"
#include "network_transport.hpp"
#include "../../core/src/internal.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <chrono>
#include <random>
#include <thread>

namespace smoothie_control::linux_host {
namespace {

using Clock = std::chrono::steady_clock;

bool controller_origin(const std::string& origin, ParsedUrl& endpoint) {
    std::string error;
    in_addr address{};
    return parse_url(origin, "http", endpoint, error) && endpoint.path == "/" &&
           inet_pton(AF_INET, endpoint.host.c_str(), &address) == 1;
}

TransportLimits transfer_limits() {
    TransportLimits limits;
    limits.max_write_bytes = 1024;
    limits.max_receive_bytes = 1024;
    limits.connect_timeout_ms = limits.read_timeout_ms = limits.write_timeout_ms = 2000;
    return limits;
}

template<class Match>
bool verify_http_readback(const std::string& origin, const std::string& path, std::size_t expected_size,
                          Match match, const std::function<bool()>& may_continue) {
    auto limits = transfer_limits();
    limits.max_response_bytes = std::max<std::size_t>(4096, expected_size);
    bool matched = false;
    bool retryable = false;
    NetworkTransport readback([&](MachineEvent event) {
        if (const auto* response = std::get_if<TransportResponseEvent>(&event.data)) {
            matched = match(response->response);
        }
        if (const auto* error = std::get_if<TransportError>(&event.data)) {
            const auto& code = error->error.code;
            retryable = code == "transport_unavailable" || code == "transport_write_failed" || code == "timeout";
        }
        return true;
    }, limits, [&] { return !may_continue(); });
    const RequestKey key{1, 1};
    readback.open({key, {TransportConfig::Kind::http, 115200, {}, origin, {}}});
    // V2 may briefly reset new connections after the previous socket closes.
    for (unsigned attempt = 0; attempt < 3 && may_continue(); ++attempt) {
        if (attempt) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (!may_continue()) break;
        retryable = false;
        readback.http({key, "GET", path.substr(7), {{"Cache-Control", "no-cache"}}, {}});
        if (!retryable) break;
    }
    return matched && may_continue();
}

bool verify_http_file(const std::string& origin, const std::string& path, const Bytes* expected,
                      const std::function<bool()>& may_continue) {
    return verify_http_readback(origin, path, expected ? expected->size() : 0, [&](const auto& response) {
        return expected ? response.status == 200 && response.body == *expected : response.status == 404;
    }, may_continue);
}

bool generated_program_path(const std::string& path, std::string_view extension) {
    constexpr std::string_view prefix = "/sd/www/sc-stage-";
    constexpr auto suffix = prefix.size() + 32;
    return path.size() == suffix + extension.size() && path.compare(0, prefix.size(), prefix) == 0 &&
           path.compare(suffix, extension.size(), extension) == 0 &&
           path.find_first_not_of("0123456789abcdef", prefix.size()) == suffix;
}

std::string staging_name() {
    constexpr char hex[] = "0123456789abcdef";
    std::random_device random;
    std::string name = "sc-stage-";
    for (unsigned i = 0; i < 16; ++i) {
        const auto byte = static_cast<unsigned char>(random());
        name += hex[byte >> 4];
        name += hex[byte & 15];
    }
    return name + ".part";
}

}

bool verify_v2_installation_file(const std::string& origin, const std::string& installation_id,
                                 const std::function<bool()>& still_current) {
    ParsedUrl endpoint;
    if (!still_current || !controller_origin(origin, endpoint) || !valid_installation_id(installation_id)) return false;
    const auto line = "sc-installation-v1:" + installation_id + "\n";
    const Bytes expected(line.begin(), line.end());
    return verify_http_file(origin, "/sd/www/sc-installation-id.txt", &expected, still_current);
}

bool verify_v2_published_program_digest(const std::string& origin, const std::string& path,
                                        std::size_t reviewed_size, std::string_view reviewed_sha256,
                                        const std::function<bool()>& still_current) {
    ParsedUrl endpoint;
    if (!still_current || reviewed_size == 0 || reviewed_size > max_program_bytes ||
        reviewed_sha256.size() != 64 ||
        reviewed_sha256.find_first_not_of("0123456789abcdef") != std::string_view::npos ||
        !generated_program_path(path, ".gcode") || !controller_origin(origin, endpoint)) return false;
    return verify_http_readback(origin, path, reviewed_size, [&](const auto& response) {
        return response.status == 200 && response.body.size() == reviewed_size &&
               detail::sha256(response.body) == reviewed_sha256;
    }, still_current);
}

V2StagingResult stage_v2_program(const std::string& http_origin, const Bytes& bytes,
                                 const V2WriteChecks& checks) {
    const auto& still_authorized = checks.current;
    constexpr std::size_t frame_bytes = 1024;
    ParsedUrl endpoint;
    if (!controller_origin(http_origin, endpoint)) {
        return {{}, "Staging requires a controller HTTP origin with a numeric IPv4 address"};
    }
    if (bytes.empty() || bytes.size() > max_program_bytes) {
        return {{}, "Program size is outside the staging limit"};
    }
    if (!still_authorized || !still_authorized()) return {{}, "Staging authorization unavailable"};

    const auto deadline = Clock::now() + std::chrono::seconds(60);
    const auto may_continue = [&] { return Clock::now() < deadline && still_authorized(); };
    const auto name = staging_name();
    const auto remote_path = "/sd/www/" + name;
    const auto limits = transfer_limits();
    bool acknowledged = false;
    bool failed = false;
    const auto receive = [&](MachineEvent event) {
        if (const auto* data = std::get_if<TransportData>(&event.data)) {
            const std::string message(data->bytes.begin(), data->bytes.end());
            // V2 sends only the first 17 bytes of its completion string.
            if (message == "ok upload success") acknowledged = true;
            else failed = true;
        }
        if (const auto* transport_error = std::get_if<TransportError>(&event.data)) {
            const auto& code = transport_error->error.code;
            if (!acknowledged || code != "transport_closed") failed = true;
        }
        return true;
    };
    const RequestKey key{1, 1};
    {
        NetworkTransport upload(receive, limits, [&] { return !may_continue(); });
        OpenTransport request;
        request.key = key;
        request.config.kind = TransportConfig::Kind::websocket;
        request.config.url = "ws://" + endpoint.host + ":" + std::to_string(endpoint.port) + "/upload";
        upload.open(request);
        if (!upload.is_open()) return {{}, "Controller upload socket unavailable"};
        if (!may_continue() || !checks.idle_fresh || !checks.idle_fresh())
            return {{}, "Staging canceled or idle confirmation expired"};
        upload.websocket_send({key, Bytes(remote_path.begin(), remote_path.end())});
        if (failed || !may_continue() || !checks.idle_fresh())
            return {remote_path, "Staging filename unconfirmed or idle confirmation expired"};
        const auto size = std::to_string(bytes.size());
        upload.websocket_send({key, Bytes(size.begin(), size.end())});
        if (failed || !may_continue() || !checks.idle_fresh())
            return {remote_path, "Staging size unconfirmed or idle confirmation expired"};
        for (std::size_t offset = 0; offset < bytes.size() && !failed && may_continue(); offset += frame_bytes) {
            const auto end = std::min(bytes.size(), offset + frame_bytes);
            upload.websocket_send({key, Bytes(bytes.begin() + offset, bytes.begin() + end)},
                                  WebsocketFrameType::binary);
            if (!failed && checks.sent_bytes) checks.sent_bytes(end);
        }
        while (!failed && !acknowledged && upload.is_open() && may_continue()) {
            upload.poll();
            if (!acknowledged && upload.is_open()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
    if (failed || !acknowledged || !may_continue()) return {remote_path, "Controller upload unconfirmed or canceled"};

    if (!verify_http_file(http_origin, remote_path, &bytes, may_continue)) {
        return {remote_path, "Controller staging readback failed or was canceled"};
    }
    return {remote_path, {}, true, http_origin};
}

V2StagingResult publish_v2_program(const std::string& origin, const V2StagingResult& staged,
                                   const Bytes& bytes, const V2WriteChecks& checks) {
    const auto& still_authorized = checks.current;
    const auto& source = staged.remote_path;
    ParsedUrl endpoint;
    if (!staged.verified || staged.verified_origin != origin || bytes.empty() || bytes.size() > max_program_bytes ||
        !controller_origin(origin, endpoint) || !generated_program_path(source, ".part")) {
        return {{}, "Invalid verified staging input"};
    }
    const auto deadline = Clock::now() + std::chrono::seconds(30);
    const auto may_continue = [&] { return still_authorized && Clock::now() < deadline && still_authorized(); };
    const auto destination = source.substr(0, 49) + ".gcode";
    if (!verify_http_file(origin, source, &bytes, may_continue) ||
        !verify_http_file(origin, destination, nullptr, may_continue)) {
        return {source, "Publication requires the exact staged bytes and an absent destination"};
    }
    {
        std::string reply;
        NetworkTransport command([&](MachineEvent event) {
            if (const auto* data = std::get_if<TransportData>(&event.data)) {
                if (reply.size() + data->bytes.size() <= 1024) reply.append(data->bytes.begin(), data->bytes.end());
                else reply = "invalid response";
            }
            return true;
        }, transfer_limits(), [&] { return !may_continue(); });
        const RequestKey key{1, 1};
        command.open({key, {TransportConfig::Kind::websocket, 115200, {}, {},
                            "ws://" + endpoint.host + ":" + std::to_string(endpoint.port) + "/command"}});
        if (!command.is_open() || !may_continue()) return {source, "Controller publication socket unavailable or canceled"};
        const auto request = "mv " + source + " " + destination + "\n";
        if (!checks.idle_fresh || !checks.idle_fresh())
            return {source, "Idle confirmation expired before publication"};
        command.websocket_send({key, Bytes(request.begin(), request.end())});
        const auto reply_deadline = Clock::now() + std::chrono::seconds(5);
        while (command.is_open() && may_continue() && Clock::now() < reply_deadline) {
            command.poll();
            if (reply.find('\n') != std::string::npos) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        if (reply != "ok\n") return {destination, "Controller rename was rejected or unconfirmed"};
    }
    if (!verify_v2_published_program_digest(origin, destination, bytes.size(), detail::sha256(bytes), may_continue) ||
        !verify_http_file(origin, source, nullptr, may_continue)) {
        return {destination, "Controller publication readback failed or was canceled"};
    }
    return {destination, {}, true, origin};
}

}
