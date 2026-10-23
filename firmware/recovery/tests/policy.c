#include "sc_recovery_policy.h"
#include <assert.h>
#include <stdio.h>
#undef assert
#define assert(condition) do { if (!(condition)) { printf("FAIL: %s at line %d\n", #condition, __LINE__); return 1; } } while (0)
int main(void) {
    sc_recovery_ticket ticket = {0};
    assert(!sc_recovery_take_launch(&ticket, true));
    sc_recovery_arm(&ticket);
    assert(sc_recovery_take_launch(&ticket, true));
    assert(!sc_recovery_take_launch(&ticket, true));
    sc_recovery_arm(&ticket);
    assert(!sc_recovery_take_launch(&ticket, false));
    assert(!sc_recovery_take_launch(&ticket, true));
    sc_recovery_arm(&ticket); ticket.inverse ^= 1;
    assert(!sc_recovery_take_launch(&ticket, true));
    assert(sc_recovery_may_launch(0, false, true));
    assert(sc_recovery_may_launch(2, false, true));
    assert(!sc_recovery_may_launch(3, false, true));
    assert(!sc_recovery_may_launch(UINT32_MAX, false, true));
    assert(!sc_recovery_may_launch(0, true, true));
    assert(!sc_recovery_may_launch(0, false, false));
    assert(sc_recovery_lease_alive(false, 999999, 0));
    assert(sc_recovery_lease_alive(true, 14999, 0));
    assert(!sc_recovery_lease_alive(true, 15000, 0));
    assert(sc_recovery_lease_alive(true, 20000, 10000));
    assert(!sc_recovery_lease_alive(true, 0, 10000));
    puts("SC_RECOVERY_POLICY_PASS");
}
