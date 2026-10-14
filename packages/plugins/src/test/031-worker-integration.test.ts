import { describe, it, expect } from 'bun:test';
import type { PluginEvent } from '../../../contracts/src/index';
import { BrowserWorkerEngine } from '../browser/worker_host';
import { DEFAULT_BUDGETS } from '../limits';
import { fixture_module } from './fixture-module';
function engine_harness() {
  const events: PluginEvent[] = []; const waiters: ((event: PluginEvent) => void)[] = [];
  const engine = new BrowserWorkerEngine({ worker_url: new URL('../browser/worker_entry.ts', import.meta.url), worker_factory: url => { const worker = new Worker(url, { type: 'module' }); worker.addEventListener('error', event => { console.error('Worker fixture error:', event.message, event.error); }); return worker; }, now_ms: () => performance.now(), enqueue: event => { const waiter = waiters.shift(); if (waiter) waiter(event); else events.push(event); } });
  const next = (): Promise<PluginEvent> => events.length ? Promise.resolve(events.shift()!) : new Promise(resolve => { waiters.push(resolve); });
  const load = (bytes = fixture_module(), deadline_ms = 1000) => engine.load({ session_id: 1, key: { session_id: 1, request_id: 1 }, bytes, limits: { ...DEFAULT_BUDGETS, deadline_ms }, grants: { declared: [], host: [], user: [], machine: [], active: true, revision: 1 }, delivery_mode: 'push' });
  return { engine, next, load };
}
describe('actual Worker Wasm execution', () => {
  it('should compile, initialize, deliver and shut down a bounded guest', async () => {
    const h = engine_harness();
    try {
      expect(h.load().ok).toBe(true); expect((await h.next()).kind).toBe('execution_finished');
      for (const [request_id, method] of [[2, 'sc_init'], [3, 'sc_on_event'], [4, 'sc_shutdown']] as const) {
        expect(h.engine.call({ session_id: 1, key: { session_id: 1, request_id }, method, ...(method === 'sc_shutdown' ? {} : { envelope: { abi_version: 1, request_id: 0 } }) }).ok).toBe(true);
        const event = await h.next(); expect(event).toMatchObject({ kind: 'execution_finished', key: { session_id: 1, request_id }, result: { ok: true } });
      }
    } finally { h.engine.dispose(); }
  });
  it('should report a real guest trap and retire its Worker', async () => {
    const h = engine_harness();
    try {
      expect(h.load(fixture_module({ trap_init: true })).ok).toBe(true); await h.next();
      expect(h.engine.call({ session_id: 1, key: { session_id: 1, request_id: 2 }, method: 'sc_init', envelope: {} }).ok).toBe(true);
      expect((await h.next()).kind).toBe('execution_trapped');
      expect(h.engine.call({ session_id: 1, key: { session_id: 1, request_id: 3 }, method: 'sc_shutdown' }).ok).toBe(false);
    } finally { h.engine.dispose(); }
  });
  it('should terminate an infinite guest export through the owning Worker deadline', async () => {
    const h = engine_harness();
    try {
      expect(h.load(fixture_module({ loop_init: true }), 500).ok).toBe(true);
      expect((await h.next()).kind).toBe('execution_finished');
      expect(h.engine.call({ session_id: 1, key: { session_id: 1, request_id: 2 }, method: 'sc_init', envelope: {} }).ok).toBe(true);
      expect(await h.next()).toMatchObject({ kind: 'deadline_expired', key: { session_id: 1, request_id: 2 } });
    } finally { h.engine.dispose(); }
  });
});
