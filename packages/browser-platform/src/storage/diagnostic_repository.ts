import type { ScError, RequestKey } from '@smoothie-control/contracts';
import type { BrowserDatabase, DiagnosticRecord } from './browser_database';

/** Only this private handle is mutable. A repeat can arrive while the
 * first transaction is still assigning the database key. */
interface PendingReport {
 record: DiagnosticRecord;
 id?: number;
}

/** Bounded diagnostics with independent in-memory availability on storage failure. */
export class DiagnosticRepository {
 private readonly records: DiagnosticRecord[] = [];
 private published?: readonly DiagnosticRecord[];
 private disposed = false;
 private pending: PendingReport[] = [];
 private latest?: PendingReport;
 private draining?: Promise<void>;
 constructor(private readonly database: BrowserDatabase, private readonly now_ms: () => number, private readonly limit = 200) {}

 /** Store each distinct report once. Replace a repeated row without mutating any published history. */
 record(component: string, operation: string, error: ScError, key?: RequestKey): void {
  if (this.disposed || this.limit <= 0) return;
  const now_ms = this.now_ms();
  const previous = this.records.at(-1);
  const path = error.path?.slice(0, 512) || undefined;
  const message = error.message.slice(0, 1024);
  this.published = undefined;
  if (previous && this.latest && previous.component === component && previous.code === error.code &&
      previous.operation === operation && previous.session_id === key?.session_id &&
      previous.request_id === key?.request_id && previous.path === path && previous.message === message) {
   const repeated = Object.freeze({ ...previous, count: previous.count + 1, last_ms: now_ms });
   this.records[this.records.length - 1] = repeated;
   this.latest.record = repeated;
   // Repeated reports between batches can be frequent. Keep one dirty row
   // and flush it with the next distinct event or on shutdown.
   if (this.pending.at(-1) !== this.latest) this.pending.push(this.latest);
   return;
  }
  const record: DiagnosticRecord = Object.freeze({
   component, operation, code: error.code, severity: 'error', message, now_ms, last_ms: now_ms, count: 1,
   ...(key ? { session_id: key.session_id, request_id: key.request_id } : {}), ...(path ? { path } : {}),
  });
  this.records.push(record);
  if (this.records.length > this.limit) this.records.shift();
  this.latest = { record };
  this.pending.push(this.latest);
  if (this.pending.length > this.limit) this.pending.shift();
  this.start_drain();
 }

 /** Group one synchronous burst before opening a transaction. The next batch
  * has its own queue so a failed write cannot discard reports that arrived later. */
 private start_drain(): void {
  if (this.draining || !this.pending.length) return;
  this.draining = Promise.resolve().then(async () => {
   while (this.pending.length) {
    const batch = this.pending;
    this.pending = [];
    try { await this.persist(batch); } catch { /* Keep the bounded memory history. */ }
   }
  }).finally(() => {
   this.draining = undefined;
   if (this.pending.length) this.start_drain();
  });
 }

 /** Only the last report in a batch can repeat. Assign its key only
  * after commit, keeping it off the immutable public snapshot. */
 private async persist(batch: readonly PendingReport[]): Promise<void> {
  const table = this.database.diagnostics;
  const last = batch[batch.length - 1]!;
  const id = await this.database.transaction('rw', table, async () => {
   const rows: DiagnosticRecord[] = batch.map(({ record, id }) => ({
    ...(id === undefined ? {} : { id }),
    component: record.component, operation: record.operation, code: record.code, severity: record.severity,
    message: record.message, now_ms: record.now_ms, last_ms: record.last_ms, count: record.count,
    session_id: record.session_id, request_id: record.request_id, path: record.path,
   }));
   const last_key = await table.bulkPut(rows);
   const count = await table.count();
   if (count > this.limit) await table.orderBy('id').limit(count - this.limit).delete();
   return last_key;
  });
  last.id = id;
 }

 /** Flush coalesced repeats at a lifecycle boundary without closing the writer. */
 async flush(): Promise<void> {
  this.start_drain();
  while (this.draining) await this.draining;
 }

 /** The history stays valid across updates and is safe to share with all subscribers. */
 snapshot(): readonly DiagnosticRecord[] { return this.published ??= Object.freeze(this.records.slice()); }

 /** Reject further writes before waiting for outstanding batches. */
 async dispose(): Promise<void> {
  this.disposed = true;
  await this.flush();
 }
}
