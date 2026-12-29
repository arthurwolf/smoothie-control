#include "../src/wifi_forget_confirmation.hpp"
#include <cassert>
#include <chrono>

using smoothie_control::linux_host::WifiForgetConfirmation;
using namespace std::chrono_literals;

int main() {
    WifiForgetConfirmation confirmation;
    const auto now = WifiForgetConfirmation::Clock::time_point{};
    assert(!confirmation.activate("Workshop", 1, 2, now));
    assert(confirmation.active("Workshop", now));
    assert(!confirmation.active("Other", now));
    assert(!confirmation.activate("Workshop", 1, 3, now + 1s));
    assert(!confirmation.activate("Workshop", 4, 3, now + 2s));
    assert(!confirmation.activate("Other", 4, 3, now + 3s));
    assert(!confirmation.activate("Other", 4, 3, now + 23s));
    assert(confirmation.activate("Other", 4, 3, now + 24s));
    assert(!confirmation.active("Other", now + 24s));
    assert(!confirmation.activate("Other", 4, 3, now + 25s));
    assert(!confirmation.expire(now + 44s));
    assert(confirmation.expire(now + 45s));
    assert(!confirmation.expire(now + 46s));
    assert(!confirmation.activate("Other", 4, 3, now + 47s));
    assert(confirmation.retire());
    assert(!confirmation.retire());
}
