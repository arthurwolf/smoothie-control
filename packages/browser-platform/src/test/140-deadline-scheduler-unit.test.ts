import { describe, expect, it } from 'bun:test';
import { DEFAULT_LIMITS, type CoreEffect, type NodeDefinition, type Runtime } from '@smoothie-control/contracts';
import { DeadlineScheduler } from '../platform/deadline_scheduler';
import { config, encode, required, screen } from '../../../core/src/test/runtime_helpers';
import { create_runtime } from '@smoothie-control/core';

/** Virtual clock with timeouts and 60 Hz animation frames; no real timers, so the tests are deterministic. */
class VirtualHost {
 now = 0; hidden = false; wakeups = 0; frame_requests = 0;
 private next_id = 1;
 private readonly timeouts = new Map<number, { at: number; run: () => void }>();
 private readonly frames = new Map<number, { at: number; run: () => void }>();
 constructor(private readonly on_due: () => void, options: { frames?: boolean; min_gap_ms?: number; frame_ms?: number } = {}) {
  const frame_ms = options.frame_ms ?? 16;
  this.scheduler = new DeadlineScheduler({
   now_ms: () => this.now, hidden: () => this.hidden,
   set_timeout: (callback, delay) => { const id = this.next_id++; this.timeouts.set(id, { at: this.now + Math.max(0, delay), run: callback }); return id; },
   clear_timeout: id => { this.timeouts.delete(id); },
   ...(options.frames === false ? {} : {
    request_frame: callback => { const id = this.next_id++; this.frame_requests++; this.frames.set(id, { at: Math.floor(this.now / frame_ms) * frame_ms + frame_ms, run: callback }); return id; },
    cancel_frame: id => { this.frames.delete(id); },
   }),
   on_due: () => { this.wakeups++; this.on_due(); },
   ...(options.min_gap_ms === undefined ? {} : { min_gap_ms: options.min_gap_ms }),
  });
 }
 readonly scheduler: DeadlineScheduler;
 get pending_timeouts(): number { return this.timeouts.size + this.frames.size; }
 /** Run everything due up to and including `time`, in time order. */
 advance_to(time: number): void {
  for (;;) {
   const candidates = [...[...this.timeouts].map(([id, item]) => ({ id, item, frame: false })), ...[...this.frames].map(([id, item]) => ({ id, item, frame: true }))];
   const first = candidates.sort((a, b) => a.item.at - b.item.at || a.id - b.id)[0];
   if (!first || first.item.at > time) break;
   this.now = Math.max(this.now, first.item.at);
   (first.frame ? this.frames : this.timeouts).delete(first.id);
   first.item.run();
  }
  this.now = time;
 }
}

describe('deadline scheduler', () => {
 it('should request the next display frame before the delivery gap ends', () => {
  const times: number[] = [];
  const host: VirtualHost = new VirtualHost(() => {
   times.push(host.now);
   host.scheduler.update(host.now + 16);
  });
  host.scheduler.update(16);
  host.advance_to(96);
  expect(times).toEqual([16, 32, 48, 64, 80, 96]);
  expect(host.pending_timeouts).toBe(1);
 });
 it('should never dispatch early when four display frames fit inside the lead time', () => {
  const host = new VirtualHost(() => undefined, { frame_ms: 2 });
  host.scheduler.update(16);
  host.advance_to(15);
  expect(host.wakeups).toBe(0);
  host.advance_to(18);
  expect(host.wakeups).toBe(1);
 });
 it('should ignore late callbacks even on hosts without frame cancellation', () => {
  let now = 0, deliveries = 0;
  const frames: (() => void)[] = [];
  const scheduler = new DeadlineScheduler({
   now_ms: () => now, hidden: () => false, request_frame: next => frames.push(next),
   set_timeout: () => { throw new Error('unexpected timer'); }, clear_timeout: () => undefined,
   on_due: () => { ++deliveries; },
  });
  scheduler.update(8);
  scheduler.update(12);
  now = 16;
  frames[0]!();
  expect(deliveries).toBe(0);
  expect(scheduler.pending).toBe(true);
  frames[1]!();
  expect(deliveries).toBe(1);
  expect(scheduler.pending).toBe(false);
 });
 it('should split long browser timeouts and retire future work when an overdue tick repeats', () => {
  const host = new VirtualHost(() => undefined, { frames: false });
  host.scheduler.update(3_000_000_000);
  host.advance_to(2_999_999_999);
  expect(host.wakeups).toBe(0);
  host.advance_to(3_000_000_000);
  expect(host.wakeups).toBe(1);
  host.scheduler.update(3_000_001_000);
  host.scheduler.update(3_000_000_000);
  expect(host.pending_timeouts).toBe(0);
 });
 it('should arm nothing when no deadline exists and wake exactly at a deadline', () => {
  const host = new VirtualHost(() => undefined, { frames: false });
  host.scheduler.update(undefined);
  expect(host.pending_timeouts).toBe(0);
  host.scheduler.update(500);
  expect(host.pending_timeouts).toBe(1);
  host.advance_to(499); expect(host.wakeups).toBe(0);
  host.advance_to(500); expect(host.wakeups).toBe(1);
 });
 it('should align the dispatch with the next animation frame rather than the timeout', () => {
  const host = new VirtualHost(() => undefined);
  host.scheduler.update(500);
  host.advance_to(483); expect(host.frame_requests).toBe(0);
  // The timeout fires one frame early; the frame at 496 is still before the deadline, so the tick waits for the one at 512.
  host.advance_to(511); expect(host.wakeups).toBe(0); expect(host.frame_requests).toBe(2);
  host.advance_to(512); expect(host.wakeups).toBe(1);
 });
 it('should not rearm for an unchanged deadline and should replace a moved one', () => {
  const host = new VirtualHost(() => undefined, { frames: false });
  host.scheduler.update(500); host.scheduler.update(500); expect(host.pending_timeouts).toBe(1);
  host.scheduler.update(300); expect(host.pending_timeouts).toBe(1);
  host.advance_to(300); expect(host.wakeups).toBe(1);
  host.advance_to(1000); expect(host.wakeups).toBe(1);
 });
 it('should not spin when a dispatched deadline does not move', () => {
  const host = new VirtualHost(() => undefined, { frames: false });
  host.scheduler.update(100); host.advance_to(100); expect(host.wakeups).toBe(1);
  for (let step = 0; step < 50; step++) { host.advance_to(100 + step); host.scheduler.update(100); }
  expect(host.wakeups).toBe(1); expect(host.pending_timeouts).toBe(0);
  host.scheduler.update(250); host.advance_to(250); expect(host.wakeups).toBe(2);
 });
 it('should bound wake-ups for a deadline that repeats every millisecond', () => {
  let host!: VirtualHost; let deadline = 1;
  host = new VirtualHost(() => { deadline = host.now + 1; host.scheduler.update(deadline); }, { frames: false });
  host.scheduler.update(deadline); host.advance_to(1000);
  expect(host.wakeups).toBeLessThanOrEqual(Math.ceil(1000 / 16) + 1);
  expect(host.wakeups).toBeGreaterThan(40);
 });
 it('should floor the delay of a hidden page and skip animation frames', () => {
  const host = new VirtualHost(() => undefined); host.hidden = true;
  host.scheduler.update(10);
  host.advance_to(999); expect(host.wakeups).toBe(0);
  host.advance_to(1000); expect(host.wakeups).toBe(1); expect(host.frame_requests).toBe(0);
 });
 it('should re-arm without the hidden floor when the page becomes visible', () => {
  const host = new VirtualHost(() => undefined); host.hidden = true;
  host.scheduler.update(300); host.hidden = false; host.scheduler.refresh();
  host.advance_to(320); expect(host.wakeups).toBe(1);
 });
 it('should cancel every pending wake-up on dispose and ignore later updates', () => {
  const host = new VirtualHost(() => undefined);
  host.scheduler.update(500); host.advance_to(490); expect(host.frame_requests).toBe(1);
  host.scheduler.dispose(); expect(host.pending_timeouts).toBe(0);
  host.scheduler.update(900); host.scheduler.refresh(); expect(host.pending_timeouts).toBe(0); host.advance_to(2000); expect(host.wakeups).toBe(0);
 });
});

describe('deadline scheduler driving the real core runtime', () => {
 const set = (key: string, value: unknown) => ({ kind: 'set_state', scope: 'screen', key, value });
 const toast_screen = (extra: Record<string, unknown> = {}) => screen('t', [
  { id: 'r_toast', kind: 'value', bindings: { value: 'screen.toast' } },
  { id: 'clock', kind: 'value', bindings: { value: 'time.ms' } },
  { id: 'go', kind: 'button', text: 'Go', events: { activate: [set('toast', 1), { kind: 'start_timer', key: 'dismiss', delay_ms: 500, then: [set('toast', 0)] }] } },
 ] as unknown as NodeDefinition[], { initial_focus: 'go', state_defaults: { toast: 0 }, ...extra } as never);
 /** Runtime + scheduler wired exactly like create_browser_application: reschedule after each core dispatch, tick on due. */
 function boot(definition: ReturnType<typeof toast_screen>, max_animation_fps: number) {
  const runtime: Runtime = required(create_runtime(config({ limits: { ...DEFAULT_LIMITS, max_animation_fps } })));
  const state = { renders: 0, ticks: 0, toast: undefined as unknown, clock: undefined as unknown };
  let host!: VirtualHost;
  const apply = (effects: readonly CoreEffect[]): readonly CoreEffect[] => {
   for (const effect of effects) if (effect.kind === 'render') {
    state.renders++;
    state.toast = effect.frame.nodes.find(node => node.id === 'r_toast')?.value;
    state.clock = effect.frame.nodes.find(node => node.id === 'clock')?.value;
   }
   host.scheduler.update(runtime.get_snapshot().next_deadline_ms);
   return effects;
  };
  const send = (event: Record<string, unknown>): readonly CoreEffect[] => apply(required(runtime.dispatch({ ...event, now_ms: host.now } as never)));
  host = new VirtualHost(() => { state.ticks++; send({ kind: 'tick' }); }, { frame_ms: 10 });
  host.now = 1;
  const started = send({ kind: 'start', interface_id: 'r', entry_screen: 't.yaml' });
  const read = started.find(effect => effect.kind === 'read_content');
  if (!read || read.kind !== 'read_content') throw new Error('Expected content read');
  send({ kind: 'content_loaded', key: read.key, path: read.path, bytes: encode(JSON.stringify(definition)) });
  return { runtime, host, state, send };
 }
 it('should sleep with nothing pending when the screen has no timer and no animation', () => {
  const { host, state } = boot(toast_screen(), 20);
  expect(host.pending_timeouts).toBe(0);
  host.advance_to(60000);
  expect(state.ticks).toBe(0);
 });
 it('should fire a one-shot timer with a single wake-up and then sleep again', () => {
  const { host, state, send } = boot(toast_screen(), 20);
  host.advance_to(100);
  send({ kind: 'input', event: { kind: 'activate', source: 'button', timestamp: 100, repeat: false } });
  expect(state.toast).toBe(1); expect(host.pending_timeouts).toBe(1);
  host.advance_to(599); expect(state.toast).toBe(1); expect(state.ticks).toBe(0);
  host.advance_to(610); expect(state.toast).toBe(0); expect(state.ticks).toBe(1);
  expect(host.pending_timeouts).toBe(0);
  host.advance_to(60000); expect(state.ticks).toBe(1);
 });
 it('should cap animation frames at limits.max_animation_fps even when the screen asks for 60', () => {
  const { host, state } = boot(toast_screen({ animate: { fps: 60 } }), 20);
  const renders_before = state.renders;
  host.advance_to(1001);
  const frames = state.renders - renders_before;
  expect(frames).toBeGreaterThanOrEqual(18); expect(frames).toBeLessThanOrEqual(21);
  expect(state.ticks).toBeLessThanOrEqual(22);
  expect(typeof state.clock).toBe('number');
 });
 it('should render a slower animation at its own rate and keep one wake-up pending', () => {
  const { host, state } = boot(toast_screen({ animate: { fps: 4 } }), 20);
  const before = state.renders; host.advance_to(2001);
  expect(state.renders - before).toBeGreaterThanOrEqual(7); expect(state.renders - before).toBeLessThanOrEqual(9);
  expect(host.pending_timeouts).toBe(1);
 });
 it('should leave no wake-up behind after dispose', () => {
  const { host } = boot(toast_screen({ animate: { fps: 10 } }), 20);
  expect(host.pending_timeouts).toBe(1);
  host.scheduler.dispose(); expect(host.pending_timeouts).toBe(0);
 });
});
