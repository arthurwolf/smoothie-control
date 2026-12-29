#pragma once
#include "http_get.hpp"
#include "network.hpp"
namespace smoothie_control::platform {
struct LiveData {
    enum class State { idle, loading, ok, error };
    enum class IpTest { idle, checking, success, failure };
    State state = State::idle;
    IpTest ip_test = IpTest::idle;
    std::string public_ip, ip_test_error;
    bool has_data = false;
    double iss_lat = 0, iss_lon = 0, iss_time = 0, people_in_space = 0, craft_count = 0;
    uint64_t updated_ms = 0; // device uptime when the last successful poll finished
};
JsonValue live_root(const LiveData &data);
struct IssPosition { double lat = 0, lon = 0, time = 0; };
struct Astros { unsigned people = 0, crafts = 0; };
// Tolerant extractors for the two fixed open-notify documents (4 KiB at most).
std::optional<IssPosition> parse_iss_position(const std::string &body);
std::optional<Astros> parse_astros(const std::string &body);
std::optional<std::string> parse_public_ipv4(const std::string &body);

// Internet reachability probe and the live-data poller. tick() runs on the
// scheduler turn and only decides; at most one blocking job is ever in flight
// and it runs on the injected worker.
class OnlineServices {
  public:
    using Get = std::function<HttpResult(const std::string &url)>;
    using Submit = std::function<bool(std::function<void()>)>;
    static constexpr const char *probe_url = "http://connectivitycheck.gstatic.com/generate_204";
    static constexpr const char *iss_url = "http://api.open-notify.org/iss-now.json";
    static constexpr const char *astros_url = "http://api.open-notify.org/astros.json";
    static constexpr const char *public_ip_url = "https://api.ipify.org/";
    static constexpr uint64_t probe_interval_ms = 30000, live_interval_ms = 10000;
    OnlineServices(Network &network, Get get, Submit submit) : network_(network), get_(std::move(get)), submit_(std::move(submit)) {}
    void live_enabled(bool enabled);
    void request_public_ip();
    void tick(uint64_t now);
    bool take_live_dirty() { return live_dirty_.exchange(false); }
    LiveData live() const;
    bool busy() const { return in_flight_.load(); }

  private:
    Network &network_;
    Get get_;
    Submit submit_;
    mutable std::mutex mutex_;
    LiveData live_;
    bool live_enabled_ = true;
    uint32_t live_revision_ = 0;
    bool ip_test_pending_ = false;
    uint32_t ip_test_generation_ = 0, ip_test_request_ = 0;
    uint32_t probed_generation_ = 0;
    uint64_t next_probe_ = 0, next_live_ = 0;
    std::atomic<bool> in_flight_{false}, live_dirty_{false};
    void run_probe(uint32_t generation);
    void run_public_ip(uint32_t request, uint32_t generation);
    void run_live(uint32_t generation, uint32_t revision);
    void live_state_locked(LiveData::State state);
};
} // namespace smoothie_control::platform
