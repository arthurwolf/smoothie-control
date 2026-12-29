#include "sc_platform/online.hpp"
#include <cmath>
#include <cstdlib>
#include <set>
namespace smoothie_control::platform {
std::optional<std::string> parse_public_ipv4(const std::string &body) {
    const auto whitespace = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    size_t begin = 0, end = body.size();
    while (begin < end && whitespace(body[begin])) ++begin;
    while (end > begin && whitespace(body[end - 1])) --end;
    size_t at = begin;
    for (unsigned part = 0; part < 4; ++part) {
        const size_t start = at;
        unsigned value = 0;
        while (at < end && body[at] >= '0' && body[at] <= '9') {
            value = value * 10 + unsigned(body[at++] - '0');
            if (at - start > 3 || value > 255) return std::nullopt;
        }
        if (at == start || (at - start > 1 && body[start] == '0')) return std::nullopt;
        if (part < 3) {
            if (at == end || body[at++] != '.') return std::nullopt;
        }
    }
    return at == end ? std::optional<std::string>(body.substr(begin, end - begin)) : std::nullopt;
}
namespace {
// Raw text of the value after "key": a quoted string without escapes, or a number token.
std::optional<std::string> field(const std::string &body, const std::string &key, size_t from = 0, size_t *after = nullptr) {
    const auto name = "\"" + key + "\"";
    auto at = body.find(name, from);
    if (at == std::string::npos)
        return std::nullopt;
    at += name.size();
    while (at < body.size() && (body[at] == ' ' || body[at] == '\n' || body[at] == '\r' || body[at] == '\t'))
        ++at;
    if (at >= body.size() || body[at] != ':')
        return std::nullopt;
    ++at;
    while (at < body.size() && (body[at] == ' ' || body[at] == '\n' || body[at] == '\r' || body[at] == '\t'))
        ++at;
    if (at >= body.size())
        return std::nullopt;
    std::string value;
    if (body[at] == '"') {
        const auto close = body.find('"', at + 1);
        if (close == std::string::npos)
            return std::nullopt;
        value = body.substr(at + 1, close - at - 1);
        if (value.find('\\') != std::string::npos)
            return std::nullopt;
        at = close + 1;
    } else {
        const auto start = at;
        while (at < body.size() && std::string("+-0123456789.eE").find(body[at]) != std::string::npos)
            ++at;
        value = body.substr(start, at - start);
    }
    if (after)
        *after = at;
    return value.empty() ? std::nullopt : std::optional<std::string>(value);
}
std::optional<double> number(const std::optional<std::string> &text) {
    if (!text)
        return std::nullopt;
    char *end = nullptr;
    const double value = strtod(text->c_str(), &end);
    if (*end || !std::isfinite(value))
        return std::nullopt;
    return value;
}
bool succeeded(const std::string &body) {
    const auto message = field(body, "message");
    return message && *message == "success";
}
} // namespace
std::optional<IssPosition> parse_iss_position(const std::string &body) {
    if (!succeeded(body))
        return std::nullopt;
    const auto lat = number(field(body, "latitude")), lon = number(field(body, "longitude")), time = number(field(body, "timestamp"));
    if (!lat || !lon || !time || std::fabs(*lat) > 90 || std::fabs(*lon) > 180 || *time < 0)
        return std::nullopt;
    return IssPosition{*lat, *lon, *time};
}
std::optional<Astros> parse_astros(const std::string &body) {
    if (!succeeded(body))
        return std::nullopt;
    const auto people = number(field(body, "number"));
    if (!people || *people < 0 || *people > 100 || *people != std::floor(*people))
        return std::nullopt;
    std::set<std::string> crafts;
    size_t from = 0, after = 0;
    while (auto craft = field(body, "craft", from, &after)) {
        crafts.insert(*craft);
        from = after;
    }
    return Astros{unsigned(*people), unsigned(crafts.size())};
}
JsonValue live_root(const LiveData &data) {
    static const char *const names[] = {"idle", "loading", "ok", "error"};
    JsonValue::Object root{{"status", names[int(data.state)]}};
    if (data.ip_test != LiveData::IpTest::idle) {
        static const char *const states[] = {"idle", "checking", "success", "failure"};
        root["ip_test"] = states[int(data.ip_test)];
        if (!data.public_ip.empty()) root["public_ip"] = data.public_ip;
        if (!data.ip_test_error.empty()) root["ip_test_error"] = data.ip_test_error;
    }
    if (data.has_data) {
        root["iss_lat"] = data.iss_lat;
        root["iss_lon"] = data.iss_lon;
        root["iss_time"] = data.iss_time;
        root["people_in_space"] = data.people_in_space;
        root["craft_count"] = data.craft_count;
        root["updated_ms"] = double(data.updated_ms);
    }
    return root;
}
void OnlineServices::live_enabled(bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (enabled == live_enabled_) return;
    live_enabled_ = enabled;
    ++live_revision_;
    if (!enabled) live_state_locked(LiveData::State::idle);
}
void OnlineServices::request_public_ip() {
    const auto link = network_.link();
    const bool connected = link.state == NetworkStatus::State::connected;
    const auto generation = link.generation;
    std::lock_guard<std::mutex> lock(mutex_);
    ++ip_test_request_;
    ip_test_generation_ = generation;
    ip_test_pending_ = connected;
    live_.ip_test = connected ? LiveData::IpTest::checking : LiveData::IpTest::failure;
    live_.public_ip.clear();
    live_.ip_test_error = connected ? "" : "Not connected";
    live_dirty_.store(true);
}
LiveData OnlineServices::live() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return live_;
}
void OnlineServices::live_state_locked(LiveData::State state) {
    if (live_.state == state) return;
    live_.state = state;
    live_dirty_.store(true);
}
void OnlineServices::tick(uint64_t now) {
    const auto status = network_.link();
    const auto generation = status.generation;
    uint32_t revision;
    bool live_wanted = false;
    bool ip_pending = false;
    uint32_t ip_request = 0;
    uint32_t probed = 0;
    uint64_t next_probe = 0, next_live = 0;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (status.state != NetworkStatus::State::connected)
            probed_generation_ = 0;
        if ((live_.ip_test == LiveData::IpTest::checking || live_.ip_test == LiveData::IpTest::success) &&
            (status.state != NetworkStatus::State::connected || generation != ip_test_generation_)) {
            ++ip_test_request_;
            ip_test_pending_ = false;
            live_.ip_test = LiveData::IpTest::failure;
            live_.public_ip.clear();
            live_.ip_test_error = "Connection changed";
            live_dirty_.store(true);
        }
        ip_pending = ip_test_pending_;
        ip_request = ip_test_request_;
        live_wanted = live_enabled_;
        revision = live_revision_;
        probed = probed_generation_;
        next_probe = next_probe_;
        next_live = next_live_;
    }
    if (in_flight_.load()) return;
    if (status.state != NetworkStatus::State::connected) {
        std::lock_guard<std::mutex> lock(mutex_);
        live_state_locked(LiveData::State::idle);
        return;
    }
    if (ip_pending) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (ip_request != ip_test_request_) return;
            ip_test_pending_ = false;
        }
        in_flight_.store(true);
        if (!submit_([this, ip_request, generation] { run_public_ip(ip_request, generation); })) {
            in_flight_.store(false);
            std::lock_guard<std::mutex> lock(mutex_);
            if (ip_request == ip_test_request_) {
                live_.ip_test = LiveData::IpTest::failure;
                live_.ip_test_error = "Request unavailable";
                live_dirty_.store(true);
            }
        }
        return;
    }
    if (generation != probed || now >= next_probe) {
        in_flight_.store(true);
        if (generation != probed && status.internet == NetworkStatus::Internet::unknown)
            network_.set_internet(NetworkStatus::Internet::checking, generation);
        if (!submit_([this, generation] { run_probe(generation); }))
            in_flight_.store(false);
        return;
    }
    if (status.internet != NetworkStatus::Internet::online || !live_wanted) {
        std::lock_guard<std::mutex> lock(mutex_);
        live_state_locked(LiveData::State::idle);
        return;
    }
    if (now >= next_live) {
        in_flight_.store(true);
        if (!submit_([this, generation, revision] { run_live(generation, revision); }))
            in_flight_.store(false);
    }
}
void OnlineServices::run_public_ip(uint32_t request, uint32_t generation) {
    ScopeExit finish([this] { in_flight_.store(false); });
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (request != ip_test_request_) return;
    }
    if (!network_.link().current(generation)) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (request == ip_test_request_) {
            live_.ip_test = LiveData::IpTest::failure;
            live_.ip_test_error = "Connection changed";
            live_dirty_.store(true);
        }
        return;
    }
    const auto reply = get_(public_ip_url);
    const auto ip = reply.status.ok() && reply.code == 200 ? parse_public_ipv4(reply.body) : std::nullopt;
    const bool same_link = network_.link().current(generation);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (request == ip_test_request_) {
            live_.ip_test = same_link && ip ? LiveData::IpTest::success : LiveData::IpTest::failure;
            live_.public_ip = same_link && ip ? *ip : "";
            live_.ip_test_error = !same_link ? "Connection changed" : ip ? "" :
                reply.status.code == "time_sync_timeout" ? "Time sync timed out" :
                reply.status.code == "time_sync_unavailable" ? "Time sync unavailable" :
                reply.status.code.compare(0, 10, "time_sync_") == 0 ? "Time sync failed" : "Internet request failed";
            live_dirty_.store(true);
        }
    }
}
void OnlineServices::run_probe(uint32_t generation) {
    ScopeExit finish([this] { in_flight_.store(false); });
    if (!network_.link().current(generation)) return;
    const auto reply = get_(probe_url);
    const bool online = reply.status.ok() && reply.code == 204;
    // Apply the answer and check the generation under the same radio lock.
    if (!network_.set_internet(online ? NetworkStatus::Internet::online : NetworkStatus::Internet::offline,
                               generation)) return;
    std::lock_guard<std::mutex> lock(mutex_);
    probed_generation_ = generation;
    next_probe_ = now_ms() + probe_interval_ms;
    if (online && !live_.has_data) next_live_ = 0;
}
void OnlineServices::run_live(uint32_t generation, uint32_t revision) {
    ScopeExit finish([this] { in_flight_.store(false); });
    const auto current = [&] {
        const auto link = network_.link();
        return link.current(generation) && link.internet == NetworkStatus::Internet::online;
    };
    if (!current()) return;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!live_enabled_ || live_revision_ != revision) return;
        if (!live_.has_data) live_state_locked(LiveData::State::loading);
    }
    std::optional<IssPosition> position;
    {
        const auto reply = get_(iss_url);
        if (reply.status.ok() && reply.code == 200) position = parse_iss_position(reply.body);
    }
    std::optional<Astros> crew;
    if (position && current()) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!live_enabled_ || live_revision_ != revision) return;
        }
        const auto reply = get_(astros_url);
        if (reply.status.ok() && reply.code == 200) crew = parse_astros(reply.body);
    }
    const auto finished = now_ms();
    const bool same_link = current();
    std::lock_guard<std::mutex> lock(mutex_);
    if (!live_enabled_ || live_revision_ != revision) return;
    if (!same_link) {
        live_state_locked(LiveData::State::idle);
        return;
    }
    next_live_ = finished + live_interval_ms;
    if (!position || !crew) {
        live_state_locked(LiveData::State::error);
        return;
    }
    live_.state = LiveData::State::ok;
    live_.has_data = true;
    live_.iss_lat = position->lat;
    live_.iss_lon = position->lon;
    live_.iss_time = position->time;
    live_.people_in_space = crew->people;
    live_.craft_count = crew->crafts;
    live_.updated_ms = finished;
    live_dirty_.store(true);
}
} // namespace smoothie_control::platform
