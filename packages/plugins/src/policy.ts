import type { Result } from '@smoothie-control/contracts';
import {is_record, type GuestRequest, type Json, type Operation } from './abi/codec';
import { failure } from './abi/errors';
export interface GrantSnapshot { declared: readonly string[]; host: readonly string[]; user: readonly string[]; machine: readonly string[]; active: boolean; revision: number; }
export const CAPABILITIES:readonly string[]=['scene','navigation','dialogs','state','assets','sound','machine.observe','machine.movement','machine.homing','machine.output','machine.console','machine.job','machine.connection'];
const FAMILY: Record<Operation,string> = { 'scene.present':'scene', 'navigation.request':'navigation', 'dialog.open':'dialogs', 'dialog.close':'dialogs', 'state.get':'state', 'state.set':'state', 'machine.request':'machine.observe', 'sound.play':'sound', 'asset.read':'assets', 'lifecycle.finish':'lifecycle' };
/** Mutation permissions remain distinct; downstream machine policy is always authoritative. */
export function required_capability(request: GuestRequest): string {
  if (request.operation !== 'machine.request') return FAMILY[request.operation];
  const intent = request.payload.intent as { [key: string]: Json } | undefined;
  switch (intent?.kind) {
    case 'jog': case 'set_babystep': return 'machine.movement'; case 'home': return 'machine.homing';
    case 'set_override': case 'set_z_offset': case 'set_tool': case 'set_work_offset': return 'machine.output';
    case 'set_output': return 'machine.output'; case 'console_command': return 'machine.console';
    case 'job_select': case 'job_start': case 'job_pause': case 'job_resume': case 'job_cancel': case 'stop': return 'machine.job';
    case 'connect': case 'disconnect': return 'machine.connection'; default: return 'machine.observe';
  }
}
/** No wildcard or allow-all default; all authority sources must intersect. */
export function authorize(request: GuestRequest, snapshot: GrantSnapshot): Result<void> {
  if (!snapshot.active) return failure('permission_denied', 'Plugin session is inactive');
  if (request.operation === 'lifecycle.finish') return { ok: true, value: undefined };
  const capability = required_capability(request);
  if (![snapshot.declared,snapshot.host,snapshot.user,snapshot.machine].every(set => set.includes(capability))) return failure('permission_denied', `Plugin capability denied: ${capability}`);
  return { ok: true, value: undefined };
}

/** Host snapshots and replicated Worker snapshots have the same bounded registry. */
export function valid_grants(value:unknown):value is GrantSnapshot{
 if(!is_record(value)||!Number.isSafeInteger(value.revision)||(value.revision as number)<0||(value.revision as number)>0xffffffff||typeof value.active!=='boolean')return false;
 return ['declared','host','user','machine'].every(name=>{const values=value[name];return Array.isArray(values)&&values.length<=32&&new Set(values).size===values.length&&values.every(cap=>typeof cap==='string'&&CAPABILITIES.includes(cap));});
}
