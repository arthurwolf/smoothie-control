import type { DeliveryState, Result } from '@smoothie-control/contracts';
import { failure } from './diagnostics';
/** Transport callback states never promote local bytes into firmware acknowledgement. */
export function write_receipt(expected: number, accepted: number, state: DeliveryState): Result<DeliveryState> {
  if (!Number.isSafeInteger(accepted) || accepted < 0 || accepted > expected) return failure('malformed_response', 'Adapter accepted-byte count is invalid');
  if (accepted === 0) return { ok:true,value:state === 'not_sent' ? 'not_sent' : 'outcome_unknown' };
  if (accepted < expected) return { ok:true,value:'partially_sent' };
  return { ok:true,value:'sent_unacknowledged' };
}
/** After handoff a missing receipt cannot establish not_sent. */
export function interrupted_delivery(state: DeliveryState): DeliveryState {
  return state === 'not_sent' ? 'not_sent' : 'outcome_unknown';
}
