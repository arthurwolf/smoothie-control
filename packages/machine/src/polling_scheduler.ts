/** Tick-driven, coalesced polling: missed intervals never accumulate a backlog. */
export class PollingScheduler {
  private last_poll = 0;
  private cursor = 0;
  /** Cadence zero disables polling. A due poll gets only one query slot. */
  due(now_ms: number, interval_ms: number, queries: readonly string[]): string | undefined {
    if (!interval_ms || !queries.length || now_ms - this.last_poll < interval_ms) return undefined;
    this.last_poll = now_ms;
    const query = queries[this.cursor % queries.length];
    this.cursor = (this.cursor + 1) % queries.length;
    return query;
  }
  /** Detached scheduling state for atomic dispatch. */
  copy(): PollingScheduler { const next = new PollingScheduler(); next.last_poll = this.last_poll; next.cursor = this.cursor; return next; }
  /** Reconnect does not replay polls missed during disconnection. */
  reset(now_ms: number): void { this.last_poll = now_ms; this.cursor = 0; }
}
