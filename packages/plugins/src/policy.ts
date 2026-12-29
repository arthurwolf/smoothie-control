import type { Result } from '@smoothie-control/contracts';
import {is_record, type GuestRequest, type Json } from './abi/codec';
import { failure } from './abi/errors';
export interface GrantSnapshot { declared: readonly string[]; host: readonly string[]; user: readonly string[]; machine: readonly string[]; active: boolean; revision: number; }
import {CAPABILITIES, families, machine_grants} from './capability_tables';
export {CAPABILITIES};
/** All supported machine operations must have explicit grants in the contract. */
export function required_capability(request: GuestRequest): string {
  if (request.operation !== 'machine.request') return families[request.operation];
  const intent = request.payload.intent as { [key: string]: Json } | undefined;
  return typeof intent?.kind === 'string' ? machine_grants.get(intent.kind) ?? '' : '';
}
/** No wildcard or allow-all default; all authority sources must intersect. */
export function authorize(request: GuestRequest, snapshot: GrantSnapshot): Result<void> {
  if (!snapshot.active) return failure('permission_denied', 'Plugin session is inactive');
  if (request.operation === 'lifecycle.finish') return { ok: true, value: undefined };
  const capability = required_capability(request);
  if (!capability) return failure('unsupported_operation', 'Unknown operation');
  if (![snapshot.declared,snapshot.host,snapshot.user,snapshot.machine].every(set => set.includes(capability))) return failure('permission_denied', `Plugin capability denied: ${capability}`);
  return { ok: true, value: undefined };
}

/** Host snapshots and replicated Worker snapshots have the same bounded registry. */
export function valid_grants(value:unknown):value is GrantSnapshot{
 if(!is_record(value)||!Number.isSafeInteger(value.revision)||(value.revision as number)<0||(value.revision as number)>0xffffffff||typeof value.active!=='boolean')return false;
 return ['declared','host','user','machine'].every(name=>{const values=value[name];return Array.isArray(values)&&values.length<=32&&new Set(values).size===values.length&&values.every(cap=>typeof cap==='string'&&CAPABILITIES.includes(cap));});
}
