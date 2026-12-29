#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <future>
#include <memory>
#include <netdb.h>
#include <string>
#include <thread>

namespace smoothie_control::linux_host::resolution {
using Clock = std::chrono::steady_clock;
using Addresses = std::unique_ptr<addrinfo, decltype(&freeaddrinfo)>;

inline Addresses lookup(const std::string& host, unsigned port, int flags) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_NUMERICSERV | flags;
    addrinfo* list = nullptr;
    if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &list) != 0) list = nullptr;
    return Addresses(list, freeaddrinfo);
}

// libc resolution can outlive a controller session. Only the address lookup
// can continue after expiry. It owns its inputs and cannot open a machine
// connection or publish a result to a later request. Bound abandoned work
// across reconnects and allow a numeric endpoint even if both slots are busy.
inline std::atomic<unsigned> active_lookups{0};
inline Addresses resolve(const std::string& host, unsigned port, Clock::time_point deadline,
                         decltype(&lookup) resolver = lookup, const std::function<bool()>& stopping = {}) {
    Addresses empty(nullptr, freeaddrinfo);
    if (Clock::now() >= deadline || (stopping && stopping())) return empty;
    if (auto numeric = lookup(host, port, AI_NUMERICHOST)) return numeric;
    std::promise<Addresses> promise;
    auto answer = promise.get_future();
    if (active_lookups.fetch_add(1) >= 2) {
        --active_lookups;
        return empty;
    }
    try {
        std::thread([host, port, resolver, result = std::move(promise)]() mutable {
            auto addresses = resolver(host, port, 0);
            --active_lookups;
            result.set_value(std::move(addresses));
        }).detach();
    } catch (const std::system_error&) {
        --active_lookups;
        return empty;
    }
    while (Clock::now() < deadline && !(stopping && stopping())) {
        const auto wake = std::min(deadline, Clock::now() + std::chrono::milliseconds(50));
        if (answer.wait_until(wake) == std::future_status::ready) {
            if (Clock::now() >= deadline || (stopping && stopping())) return empty;
            return answer.get();
        }
    }
    return empty;
}
} // namespace smoothie_control::linux_host::resolution
