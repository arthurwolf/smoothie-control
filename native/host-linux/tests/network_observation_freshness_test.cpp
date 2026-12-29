#include "../src/network_observation_freshness.hpp"
#include <cassert>
#include <chrono>

using smoothie_control::linux_host::NetworkObservationFreshness;
using namespace std::chrono_literals;

int main() {
    NetworkObservationFreshness freshness;
    const auto at = NetworkObservationFreshness::Clock::time_point{} + 100s;
    assert(freshness.stale(at));
    freshness.observed(at);
    assert(!freshness.stale(at));
    assert(!freshness.stale(at + 14999ms));
    assert(freshness.stale(at + 15s));
    assert(freshness.stale(at - 1ms));
    freshness.observed(at + 20s);
    assert(!freshness.stale(at + 20s));
    freshness.clear();
    assert(freshness.stale(at + 20s));
    freshness.observed(at + 20s);
    assert(freshness.stale(at + 35s));
}
