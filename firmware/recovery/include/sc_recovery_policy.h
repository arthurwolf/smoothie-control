#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Shared wire-independent contract: bootloader, rescue and app use the same
 * fixed RTC reservation. This is a reliability ticket, not an access boundary. */
typedef struct {
    uint32_t magic;
    uint32_t command;
    uint32_t inverse;
    uint32_t reserved;
} sc_recovery_ticket;

static inline void sc_recovery_arm(sc_recovery_ticket *ticket) {
    ticket->command = 1;
    ticket->inverse = ~UINT32_C(1);
    ticket->reserved = 0;
    ticket->magic = UINT32_C(0x53435231);
}
static inline bool sc_recovery_take_launch(sc_recovery_ticket *ticket, bool software_reset) {
    const bool valid = software_reset && ticket->magic == UINT32_C(0x53435231) &&
                       ticket->command == 1 && ticket->inverse == ~UINT32_C(1) &&
                       ticket->reserved == 0;
    /* Consume before loading anything: an app reset can never replay it. */
    ticket->magic = 0;
    ticket->command = 0;
    ticket->inverse = 0;
    ticket->reserved = 0;
    return valid;
}
static inline bool sc_recovery_may_launch(uint32_t attempts, bool held, bool has_app) {
    return !held && has_app && attempts < 3;
}
/* Explicit retries retain the latch without creating invalid metadata. */
static inline bool sc_recovery_next_attempt(uint32_t attempts, uint32_t *next) {
    if (!next || attempts > 3) return false;
    *next = attempts < 3 ? attempts + 1 : 3;
    return true;
}
static inline bool sc_recovery_lease_alive(bool supervised, uint64_t now_ms, uint64_t heartbeat_ms) {
    return !supervised || (now_ms >= heartbeat_ms && now_ms-heartbeat_ms < 15000);
}

/* Rescue writes these independently. A partial write is not healthy metadata. */
typedef struct {
    bool has_attempts, has_lease, has_hold;
    uint32_t attempts, lease, hold;
} sc_recovery_metadata;
static inline bool sc_recovery_metadata_valid(const sc_recovery_metadata *state) {
    return state && state->has_attempts && state->has_lease && state->has_hold &&
           state->attempts <= 3 && state->lease <= 1 && state->hold <= 1 &&
           state->lease == state->hold;
}
