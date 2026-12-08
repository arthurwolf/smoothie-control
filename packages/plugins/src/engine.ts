import type { PluginEvent, RequestKey, Result } from '@smoothie-control/contracts';
import type { Budgets } from './limits';
import type { GrantSnapshot } from './policy';
import type { Json } from './abi/codec';
/** Engine callbacks enqueue canonical records; they must never recursively call dispatch. */
export interface EnginePort {
  readonly hard_interruption_supported: boolean;
  /** The adapter enforces separate host setup and guest load deadlines. */
  readonly owns_load_deadline?: boolean;
  load(input: { session_id: number; key: RequestKey; bytes: Uint8Array; limits: Budgets; grants: GrantSnapshot; delivery_mode: 'push'|'pull' }): Result<void>;
  call(input: { session_id: number; key: RequestKey; method: 'sc_init'|'sc_on_event'|'sc_shutdown'; envelope?: Json }): Result<void>;
  update_grants(session_id: number, grants: GrantSnapshot): void;
  terminate(session_id: number): boolean;
  dispose(): void;
}
export type EnqueuePluginEvent = (event: PluginEvent) => void;
