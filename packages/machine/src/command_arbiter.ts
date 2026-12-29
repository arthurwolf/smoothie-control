import type { MachineRequest, RequestKey, DeliveryState, JsonValue } from '@smoothie-control/contracts';
import type { WireCommand } from './protocol/profile_types';
import { ResponseAssembler } from './protocol/response_assembler';
export interface PendingOperation {
  origin_context?: string;
  readonly parent: MachineRequest | undefined;
  playback_path?: string;
  playback_revision?: number;
  readonly commands: readonly WireCommand[];
  readonly enqueued_at: number;
  index: number;
  wire_key: RequestKey | undefined;
  delivery: DeliveryState;
  submitted_at: number;
  receipt_received: boolean;
  accepted_commands: number;
  cancelled: boolean;
  preempted: boolean;
  pending_homing?: Record<string,import('@smoothie-control/contracts').Measurement>;
  pending_probe?: import('./telemetry_store').ProbeInputReply;
  response: ResponseAssembler;
  outcomes: Record<string,JsonValue>;
}
/** Single ordered owner for all untagged firmware responses, including telemetry polls. */
export class CommandArbiter {
  readonly queue: PendingOperation[] = [];
  active: PendingOperation | undefined;
  constructor(readonly capacity: number) {}
  /** Copy all mutable operation state before committing a service turn. */
  copy(): CommandArbiter { const next = new CommandArbiter(this.capacity); const copy_operation = (operation: PendingOperation): PendingOperation => ({...operation,outcomes:structuredClone(operation.outcomes),parent:operation.parent ? structuredClone(operation.parent) : undefined,wire_key:operation.wire_key ? {...operation.wire_key} : undefined,response:operation.response.copy()}); next.queue.push(...this.queue.map(copy_operation)); next.active = this.active ? copy_operation(this.active) : undefined; return next; }
  /** Admission never replaces or merges a mutation. Stop priority only affects unsent work. */
  enqueue(operation: PendingOperation, priority = false): boolean {
    // One reserved stop slot remains available even with a one-operation ordinary queue.
    if (this.queue.length + (this.active ? 1 : 0) >= this.capacity + (priority ? 1 : 0)) return false;
    if (priority) this.queue.unshift(operation); else this.queue.push(operation);
    return true;
  }
  /** At most one command is promoted; its response owner remains until a boundary or session retirement. */
  take(): PendingOperation | undefined {
    if (!this.active) this.active = this.queue.shift();
    return this.active;
  }
  /** Poll coalescing is restricted to identical read-only query kinds. */
  has_query(kind: string): boolean {
    return [this.active,...this.queue].some(operation => operation?.commands.some(command => !command.mutating && command.response_kind === kind));
  }
}
