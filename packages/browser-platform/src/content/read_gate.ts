import type { Result } from '@smoothie-control/contracts';
import { failure, success } from '../result';

interface Waiter {
 previous?: Waiter;
 next?: Waiter;
 readonly signal: AbortSignal;
 readonly abort: () => void;
 readonly resolve: (result: Result<() => void>) => void;
}

/** Bound simultaneous file buffers separately from the coordinator's inventory length. */
export class ReadGate {
 private active = 0;
 // Each waiter can unlink itself on abort without scanning or shifting the queue.
 private first?: Waiter;
 private last?: Waiter;
 private pending = 0;
 private closed = false;

 constructor(private readonly concurrency = 4, private readonly max_pending = 4096) {}

 /** Acquire one buffer or wait until a reader releases its permit. */
 enter(signal: AbortSignal): Promise<Result<() => void>> {
  if (this.closed || signal.aborted) return Promise.resolve(failure('cancelled', 'Package read ownership retired.'));
  if (this.active < this.concurrency) {
   this.active++;
   return Promise.resolve(success(this.release()));
  }
  if (this.pending >= this.max_pending) return Promise.resolve(failure('read_queue_limit', 'Too many queued package reads.'));
  return new Promise(resolve => {
   const abort = (): void => {
    this.unlink(waiter);
    resolve(failure('cancelled', 'Queued package read retired.'));
   };
   const waiter: Waiter = { signal, abort, resolve, previous: this.last };
   if (this.last) this.last.next = waiter;
   else this.first = waiter;
   this.last = waiter;
   this.pending++;
   signal.addEventListener('abort', abort, { once: true });
  });
 }

 /** Remove exactly one pending request before resolving it. */
 private unlink(waiter: Waiter): void {
  waiter.signal.removeEventListener('abort', waiter.abort);
  if (waiter.previous) waiter.previous.next = waiter.next;
  else this.first = waiter.next;
  if (waiter.next) waiter.next.previous = waiter.previous;
  else this.last = waiter.previous;
  this.pending--;
 }

 /** Return a single-use permit, transferring it to the oldest live request. */
 private release(): () => void {
  let released = false;
  return () => {
   if (released) return;
   released = true;
   this.active--;
   while (this.first) {
    const next = this.first;
    this.unlink(next);
    if (this.closed || next.signal.aborted) {
     next.resolve(failure('cancelled', 'Queued package read retired.'));
     continue;
    }
    this.active++;
    next.resolve(success(this.release()));
    return;
   }
  };
 }

 /** Reject waiting and future reads without disturbing active readers. */
 dispose(): void {
  this.closed = true;
  while (this.first) {
   const waiter = this.first;
   this.unlink(waiter);
   waiter.resolve(failure('cancelled', 'Package reader closed.'));
  }
 }
}
