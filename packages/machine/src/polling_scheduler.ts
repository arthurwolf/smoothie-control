/** Tick-driven, coalesced polling: missed intervals never accumulate a backlog. */
export class PollingScheduler {
  private last_poll = 0;
  private cursor = 0;
  /** Cadence zero disables polling. A due poll gets only one query slot. */
  due(now_ms: number, interval_ms: number, queries: readonly string[]): string | undefined {
    if (!interval_ms || !queries.length || now_ms - this.last_poll < interval_ms) return undefined;
    this.last_poll = now_ms;
    // Status and position decide whether a jog is allowed and go stale quickly, so they take two of every three slots; the other queries share the third.
    const urgent = queries.filter(kind => kind === 'status' || kind === 'position');
    const others = queries.filter(kind => kind !== 'status' && kind !== 'position');
    if (!urgent.length || !others.length) { const query = queries[this.cursor % queries.length]; this.cursor = (this.cursor+1) % queries.length; return query; }
    const slot = this.cursor++;
    const phase = slot % (urgent.length + 1);
    if (phase < urgent.length) return urgent[phase];
    return others[Math.floor(slot / (urgent.length + 1)) % others.length];
  }
  /** Detached scheduling state for atomic dispatch. */
  copy(): PollingScheduler { const next = new PollingScheduler(); next.last_poll = this.last_poll; next.cursor = this.cursor; return next; }
  /** Reconnect does not replay polls missed during disconnection. */
  reset(now_ms: number): void { this.last_poll = now_ms; this.cursor = 0; }
}
