/**
 * Wakes the host exactly when the core says something is due (components-v0.1 section 10.1: `next_deadline_ms` is the
 * earliest timer due time or next animation frame). One timeout is armed for the next deadline, never a polling loop.
 * The timeout is armed one display frame early (`frame_lead_ms`) and the dispatch then waits for the first animation frame
 * at or after the deadline, so a tick is processed right before a paint instead of just after one. A tick is never sent
 * before its deadline: the core would ignore it. The animation rate itself is capped by the core, which derives the
 * deadline from `min(requested fps, limits.max_animation_fps)`; `min_gap_ms` additionally bounds how often the host can
 * wake for runaway timer deadlines (a one-millisecond repeating timer must not wake the page a thousand times a second).
 */
export interface DeadlineSchedulerPorts {
 readonly now_ms: () => number;
 readonly hidden: () => boolean;
 readonly set_timeout: (callback: () => void, delay_ms: number) => number;
 readonly clear_timeout: (handle: number) => void;
 /** Absent when the environment has no animation frames; the dispatch then follows the timeout directly. */
 readonly request_frame?: (callback: () => void) => number;
 readonly cancel_frame?: (handle: number) => void;
 /** Called when the deadline is due. The host sends a `tick` and the next `update` carries the moved deadline. */
 readonly on_due: () => void;
 /** Smallest spacing between two scheduler wake-ups. Default 16 ms (about 60 Hz). */
 readonly min_gap_ms?: number;
 /** How long before the deadline the timeout fires so the next animation frame can carry the tick. Default 16 ms. */
 readonly frame_lead_ms?: number;
 /** A hidden page is throttled by the browser anyway; wake at most this often. Default 1000 ms. */
 readonly hidden_floor_ms?: number;
}
export class DeadlineScheduler {
 private timer: number | undefined;
 private frame: number | undefined;
 /** Deadline the pending timeout or frame is for. */
 private generation = 0;
 private armed_for: number | undefined;
 /** Last deadline value that was dispatched; the same value coming back while still due means the tick did not move it. */
 private dispatched_deadline: number | undefined;
 private last_dispatch_ms = Number.NEGATIVE_INFINITY;
 private latest: number | undefined;
 private disposed = false;
 constructor(private readonly ports: DeadlineSchedulerPorts) {}
 /** Set the deadline the core currently reports (`undefined` = nothing is due, sleep until the next event). */
 update(deadline: number | undefined): void {
  if (this.disposed) return;
  this.latest = deadline;
  if (deadline === undefined) { this.disarm(); this.dispatched_deadline = undefined; return; }
  // A deadline tick must advance the deadline. If the same overdue value is reported again the core did not act on the
  // tick (for example it was dropped); do not spin, the host's slow watchdog tick will pick it up.
  if (deadline === this.dispatched_deadline && deadline <= this.ports.now_ms()) { this.disarm(); return; }
  if (this.armed_for === deadline && (this.timer !== undefined || this.frame !== undefined)) return;
  this.arm(deadline);
 }
 /** Re-arm for the latest deadline, for example after the page became visible or hidden. */
 refresh(): void {
  if (this.disposed) return;
  this.disarm();
  if (this.latest !== undefined) this.arm(this.latest);
 }
 dispose(): void {
  this.disposed = true;
  this.disarm();
  this.latest = undefined;
 }
 /** True while a wake-up is pending (tests and diagnostics). */
 get pending(): boolean { return this.timer !== undefined || this.frame !== undefined; }
 private arm(deadline: number): void {
  this.disarm();
  const now = this.ports.now_ms();
  const hidden = this.ports.hidden();
  // The minimum gap applies to delivery. Waiting the gap before asking for
  // a frame loses every other refresh on a 16 ms display.
  const due = Math.max(deadline, this.last_dispatch_ms + (this.ports.min_gap_ms ?? 16));
  const lead = !hidden && this.ports.request_frame ? (this.ports.frame_lead_ms ?? 16) : 0;
  let delay = Math.max(0, due - now - lead);
  if (hidden) delay = Math.max(delay, this.ports.hidden_floor_ms ?? 1000);
  this.armed_for = deadline;
  if (!delay && !hidden && this.ports.request_frame) this.await_frame(due, 0);
  else this.wait_for_timer(due, delay);
 }
 /** A browser can clamp long timeouts. Always check the original target. */
 private wait_for_timer(due: number, delay: number): void {
  const generation = this.generation;
  this.timer = this.ports.set_timeout(() => {
   if (generation !== this.generation || this.disposed) return;
   this.timer = undefined;
   const remaining = due - this.ports.now_ms();
   const frames = !this.ports.hidden() && this.ports.request_frame;
   const lead = frames ? (this.ports.frame_lead_ms ?? 16) : 0;
   if (remaining > lead) this.wait_for_timer(due, remaining - lead);
   else if (frames) this.await_frame(due, 0);
   else this.fire();
  }, Math.min(2147483647, Math.ceil(delay)));
 }
 /** On high-refresh displays four frames can still arrive before the deadline.
  * Sleep out the remaining interval instead of dispatching a premature tick. */
 private await_frame(due: number, attempt: number): void {
  const request = this.ports.request_frame;
  if (!request) { this.wait_for_timer(due, Math.max(0, due - this.ports.now_ms())); return; }
  const generation = this.generation;
  this.frame = request(() => {
   if (generation !== this.generation || this.disposed) return;
   this.frame = undefined;
   const remaining = due - this.ports.now_ms();
   if (remaining <= 0) this.fire();
   else if (attempt >= 3 || this.ports.hidden()) this.wait_for_timer(due, remaining);
   else this.await_frame(due, attempt + 1);
  });
 }
 private fire(): void {
  if (this.disposed) return;
  this.dispatched_deadline = this.armed_for;
  this.armed_for = undefined;
  this.last_dispatch_ms = this.ports.now_ms();
  this.ports.on_due();
 }
 private disarm(): void {
  ++this.generation;
  if (this.timer !== undefined) { this.ports.clear_timeout(this.timer); this.timer = undefined; }
  if (this.frame !== undefined) { this.ports.cancel_frame?.(this.frame); this.frame = undefined; }
  this.armed_for = undefined;
 }
}
