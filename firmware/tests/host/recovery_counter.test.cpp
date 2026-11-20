#include "sc_recovery_policy.h"
#include <cassert>
#include <cstdint>

int main() {
    uint32_t next = 99;
    assert(sc_recovery_next_attempt(0, &next) && next == 1);
    assert(sc_recovery_next_attempt(2, &next) && next == 3);
    assert(sc_recovery_next_attempt(3, &next) && next == 3);
    assert(!sc_recovery_may_launch(next, false, true));
    sc_recovery_metadata metadata{true, true, true, next, 1, 1};
    assert(sc_recovery_metadata_valid(&metadata));
    next = 99;
    assert(!sc_recovery_next_attempt(4, &next) && next == 99);
    assert(!sc_recovery_next_attempt(UINT32_MAX, &next) && next == 99);
    assert(!sc_recovery_next_attempt(0, nullptr));
}
