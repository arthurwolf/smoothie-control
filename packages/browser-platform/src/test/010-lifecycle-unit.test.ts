import { describe, expect, it } from 'bun:test';
import type { RequestKey } from '@smoothie-control/contracts';
import { EventPump, type ServiceEvent } from '../composition/event_pump';
import { SessionRegistry } from '../composition/session_registry';
import { ReadGate } from '../content/read_gate';

const key: RequestKey = { session_id: 9, request_id: 1 };
const event = (now_ms: number): ServiceEvent => ({ service: 'core', event: { kind: 'tick', now_ms } });

describe('serial event ownership', () => {
 it('should preserve terminal ordering when replaceable work is superseded', () => {
  const callbacks: (() => void)[] = []; const consumed: number[] = [];
  const pump = new EventPump(callback => { callbacks.push(callback); return () => { callbacks.splice(callbacks.indexOf(callback), 1); }; }, value => {
   if (value.service === 'core' && value.event.kind === 'tick') consumed.push(value.event.now_ms);
  }, error => { throw new Error(error.code); }, 3, 1);
  expect(pump.enqueue(event(1), 'resize').ok).toBe(true);
  pump.enqueue(event(2)); pump.enqueue(event(3), 'resize');
  expect(callbacks.length).toBe(1);
  callbacks.shift()!(); expect(consumed).toEqual([2]);
  callbacks.shift()!(); expect(consumed).toEqual([2, 3]);
  pump.dispose(); expect(pump.enqueue(event(4)).ok).toBe(false);
 });
 it('should reject overflow without dropping accepted completions and continue after dispatch failure', () => {
  let run: (() => void) | undefined; const errors: string[] = []; const consumed: number[] = [];
  const pump = new EventPump(callback => { run = callback; return () => { run = undefined; }; }, value => {
   if (value.service !== 'core' || value.event.kind !== 'tick') return;
   consumed.push(value.event.now_ms); if (value.event.now_ms === 1) throw new Error('adapter failure');
  }, error => errors.push(error.code), 2);
  pump.enqueue(event(1)); pump.enqueue(event(2)); expect(pump.enqueue(event(3)).ok).toBe(false);
  run!(); expect(consumed).toEqual([1, 2]); expect(errors).toHaveLength(1); pump.dispose();
 });
 it('should namespace identical child keys and settle each route exactly once', () => {
  const registry = new SessionRegistry(); let released = 0;
  expect(registry.attach('plugin', key, 'core', key, 7).ok).toBe(true);
  expect(registry.attach('platform', key, 'machine', key).ok).toBe(true);
  registry.own('core', key, () => { released++; });
  expect(registry.settle('core', key)?.plugin_session_id).toBe(7);
  expect(registry.settle('core', key)).toBeUndefined(); expect(released).toBe(1);
  expect(registry.settle('machine', key)?.service_kind).toBe('platform'); registry.dispose();
 });
 it('should retire every owned route when one cleanup throws', () => {
  const registry = new SessionRegistry(); let released = 0;
  registry.own('core', key, () => { throw new Error('cleanup failure'); });
  registry.own('machine', key, () => { released++; });
  try { registry.dispose(); } catch { /* A boundary may report the first cleanup failure. */ }
  expect(released).toBe(1);
  registry.dispose(); expect(released).toBe(1);
 });
});

describe('bounded read ownership', () => {
 it('should preserve admission order and reclaim capacity after head, middle and tail cancellations', async () => {
  const gate = new ReadGate(1, 5);
  const permit = await gate.enter(new AbortController().signal);
  if (!permit.ok) throw new Error(permit.error.code);
  const readers = Array.from({ length: 5 }, () => new AbortController());
  const waiting = readers.map(reader => gate.enter(reader.signal));
  for (const index of [2, 0, 4]) {
   readers[index]!.abort();
   expect((await waiting[index]!).ok).toBe(false);
  }
  const more = readers.slice(0, 3).map(() => gate.enter(new AbortController().signal));
  expect((await gate.enter(new AbortController().signal)).ok).toBe(false);
  permit.value();
  for (const queued of [waiting[1]!, waiting[3]!, ...more]) {
   const acquired = await queued;
   if (!acquired.ok) throw new Error(acquired.error.code);
   acquired.value();
  }
  gate.dispose();
 });
 it('should remove cancelled waiters and release one permit only once', async () => {
  const gate = new ReadGate(1, 1); const first = await gate.enter(new AbortController().signal);
  if (!first.ok) throw new Error(first.error.code);
  const cancelled = new AbortController(); const waiting = gate.enter(cancelled.signal);
  expect((await gate.enter(new AbortController().signal)).ok).toBe(false);
  cancelled.abort(); expect((await waiting).ok).toBe(false);
  const next = gate.enter(new AbortController().signal); first.value(); first.value();
  const acquired = await next; expect(acquired.ok).toBe(true); if (acquired.ok) acquired.value(); gate.dispose();
 });
 it('should settle queued readers on disposal and refuse new readers', async () => {
  const gate = new ReadGate(1); const active = await gate.enter(new AbortController().signal);
  const queued = gate.enter(new AbortController().signal); gate.dispose();
  expect((await queued).ok).toBe(false); expect((await gate.enter(new AbortController().signal)).ok).toBe(false);
  if (active.ok) active.value();
 });
});
