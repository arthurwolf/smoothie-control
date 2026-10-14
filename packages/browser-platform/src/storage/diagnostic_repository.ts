import type { ScError, RequestKey } from '@smoothie-control/contracts';
import type { BrowserDatabase, DiagnosticRecord } from './browser_database';
/** Bounded redacted diagnostics, with independent in-memory availability on storage failure. */
export class DiagnosticRepository {
 private records: DiagnosticRecord[] = []; private disposed = false;
 private pending: DiagnosticRecord[] = []; private draining?: Promise<void>;
 constructor(private readonly database: BrowserDatabase, private readonly now_ms: () => number, private readonly limit = 200) {}
 record(component: string, operation: string, error: ScError, key?: RequestKey): void {
  if (this.disposed) return;
  const now_ms = this.now_ms(); const previous = this.records.at(-1);
  if (previous && previous.component === component && previous.code === error.code && previous.operation === operation && previous.session_id===key?.session_id && previous.request_id===key?.request_id && previous.path===error.path) { previous.count++; previous.last_ms = now_ms; return; }
  const record: DiagnosticRecord = { component, operation, code: error.code, severity: 'error', message: error.message.slice(0,1024), now_ms, last_ms: now_ms, count: 1, ...(key ? { session_id: key.session_id, request_id: key.request_id } : {}), ...(error.path ? { path: error.path.slice(0,512) } : {}) };
  this.records.push(record); if (this.records.length > this.limit) this.records.shift();
  this.pending.push({ ...record }); if (this.pending.length > this.limit) this.pending.shift();
  this.start_drain();
 }
 private start_drain(): void {
  if (this.draining || !this.pending.length) return;
  const drain = async (): Promise<void> => {
   while (this.pending.length) {
    const record = this.pending.shift()!;
    try { await this.persist(record); } catch { this.pending = []; break; }
   }
  };
  this.draining = drain().finally(() => { this.draining = undefined; if (this.pending.length) this.start_drain(); });
 }
 private async persist(record: DiagnosticRecord): Promise<void> {
  await this.database.transaction('rw', this.database.diagnostics, async () => {
   await this.database.diagnostics.add({ component: record.component, operation: record.operation, code: record.code, severity: record.severity, message: record.message, now_ms: record.now_ms, last_ms: record.last_ms, count: record.count, session_id: record.session_id, request_id: record.request_id, path: record.path });
   const count = await this.database.diagnostics.count(); if (count > this.limit) await this.database.diagnostics.orderBy('id').limit(count - this.limit).delete();
  });
 }
 snapshot(): readonly DiagnosticRecord[] { return this.records.map(record => ({ ...record })); }
 async dispose(): Promise<void> { this.disposed = true; this.start_drain(); await this.draining; }
}
