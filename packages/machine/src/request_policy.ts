import type { MachineConfig, MachineRequest, Result, RequestKey } from '@smoothie-control/contracts';
import { failure } from './diagnostics';
/** Keys are positive u32 pairs; zero belongs to no live operation. */
export function valid_key(key: RequestKey): boolean {
  return !!key && Number.isInteger(key.session_id) && key.session_id > 0 && key.session_id <= 0xffffffff && Number.isInteger(key.request_id) && key.request_id > 0 && key.request_id <= 0xffffffff;
}
/** Never include user command text, paths or connection details in a denial. */
const operation_names:Readonly<Record<MachineRequest['intent']['kind'],string>> = {
  connect: 'Connection',
  disconnect: 'Disconnect',
  refresh_status: 'Status refresh',
  query: 'Controller query',
  home: 'Reference axes',
  jog: 'Jog',
  probe_search: 'Probe search',
  probe_cycle: 'Probe cycle',
  move_absolute_xy: 'XY move',
  set_output: 'Output change',
  job_list: 'File listing',
  job_move: 'Move file',
  job_delete: 'Delete file',
  job_select: 'File selection',
  job_start: 'Start',
  job_pause: 'Pause',
  job_resume: 'Resume',
  job_cancel: 'Cancel job',
  stop: 'Stop',
  console_command: 'Console command',
  unlock: 'Unlock controller',
  set_override: 'Override',
  set_babystep: 'Live Z adjustment',
  set_z_offset: 'Home Z offset',
  set_tool: 'Tool selection',
  set_work_offset: 'Work offset',
};
/** Host authority is consulted for every admission and again for a queued mutation. */
export function authorize(config: MachineConfig, request: MachineRequest, now_ms: number): Result<void> {
  if (!valid_key(request.key) || !request.origin || !request.grant_ref || request.origin.session_id !== request.grant_ref.session_id || !request.grant_ref.token) return failure('permission_denied', 'Missing or mismatched host authorization context');
  try {
    const decision = config.authorization_port.authorize(request.grant_ref, request.origin, request.intent, now_ms);
    if (!decision.ok) return failure(decision.error.code, 'Host authorization rejected request');
    if (!decision.value.allowed) return failure('permission_denied', (operation_names[request.intent.kind] ?? 'Operation') + ' denied. Check host permissions for this connection.');
    if (decision.value.expires_at !== undefined && (!Number.isSafeInteger(decision.value.expires_at) || decision.value.expires_at <= now_ms)) return failure('authorization_expired', 'Host authority expired');
    return { ok:true,value:undefined };
  } catch { return failure('permission_denied', 'Host authorization boundary failed'); }
}

/** Check peer-controlled lengths before retaining a host request or invoking authority. */
export function validate_request(request: MachineRequest): Result<void> {
  const intent = request.intent, origin = request.origin, grant = request.grant_ref;
  if (!origin || !grant || !intent || !['core','plugin','platform'].includes(origin.service) || !Number.isInteger(origin.session_id) || origin.session_id <= 0 || origin.session_id > 0xffffffff || grant.session_id !== origin.session_id || typeof grant.token !== 'string' || grant.token.length < 1 || grant.token.length > 1024) return failure('permission_denied','Invalid bounded host identity');
  if (origin.node_id !== undefined && (typeof origin.node_id !== 'string' || origin.node_id.length > 128) || origin.plugin_id !== undefined && (typeof origin.plugin_id !== 'string' || origin.plugin_id.length > 128) || origin.screen_instance_id !== undefined && (!Number.isInteger(origin.screen_instance_id) || origin.screen_instance_id <= 0 || origin.screen_instance_id > 0xffffffff)) return failure('malformed_request','Host origin exceeds bounds');
  if (intent.kind === 'probe_cycle') {
    const input = intent.selection;
    if (origin.service !== 'core' || origin.plugin_id !== undefined || !origin.screen_instance_id ||
        origin.node_id !== 'probe_'+intent.target) return failure('permission_denied','Probe commands require panel activation');
    if (!input || !input.session || !Number.isInteger(input.session) || !Number.isInteger(input.run) ||
        !/^[a-z_]{1,48}$/.test(input.routine) || !['review','start','discard','apply','reconcile'].includes(intent.target) ||
        (intent.target === 'review') !== (input.run === 0) || !input.values || !input.options ||
        (input.routine === 'fit_probe' && (
          !['review','start','discard'].includes(intent.target) || Object.keys(input.values).length || Object.keys(input.options).length)) ||
        Object.keys(input.values).length > 40 || Object.keys(input.options).length > 12 ||
        Object.entries(input.values).some(([key,value])=>key.length>32 || !Number.isFinite(value) || Math.abs(value)>10000) ||
        Object.entries(input.options).some(([key,value])=>key.length>32 || typeof value!=='boolean')) return failure('malformed_request','Invalid probe selection');
  }
  if ((intent.kind === 'job_move' || intent.kind === 'job_delete') && origin.service === 'plugin')
    return failure('permission_denied','Plugins cannot edit SD programs');
  if (intent.kind === 'home' && (!Array.isArray(intent.axes) || intent.axes.length > 6 || intent.axes.some(axis=>typeof axis !== 'string' || axis.length > 64))) return failure('invalid_axis','Home axes exceed bounds');
  if ((intent.kind === 'jog' || intent.kind === 'probe_search') && (typeof intent.axis !== 'string' || intent.axis.length > 64)) return failure('invalid_axis','Jog axis exceeds bound');
  if (intent.kind === 'move_absolute_xy') {
    const target = intent.absolute_target;
    if (!target || !Number.isInteger(target.session_id) || target.session_id < 1 || target.session_id > 0xffffffff ||
        !Number.isInteger(target.work_offset) || target.work_offset < 1 || target.work_offset > 9 ||
        ![target.x, target.y, target.origin_x, target.origin_y, intent.feed_rate].every(Number.isFinite) || intent.feed_rate <= 0)
      return failure('malformed_request','Invalid absolute XY target, coordinate context or feed rate');
  }
  if (intent.kind === 'set_output' && (typeof intent.output_id !== 'string' || intent.output_id.length > 64 || typeof intent.unit !== 'string' || intent.unit.length > 32)) return failure('malformed_request','Output identity exceeds bounds');
  if (intent.kind === 'set_override' && (typeof intent.target !== 'string' || !['feed','speed','flow'].includes(intent.target) || typeof intent.percent !== 'number')) return failure('malformed_request','Override target or percent malformed');
  if (intent.kind === 'set_babystep' && (typeof intent.axis !== 'string' || intent.axis.length > 64 || typeof intent.delta !== 'number')) return failure('invalid_axis','Babystep axis or delta malformed');
  if (intent.kind === 'set_z_offset' && typeof intent.value !== 'number') return failure('malformed_request','Z offset must be a number');
  if (intent.kind === 'set_tool' && typeof intent.tool !== 'number') return failure('malformed_request','Tool must be a number');
  if (intent.kind === 'set_work_offset' && (typeof intent.index !== 'number' || intent.zero_axes !== undefined && (!Array.isArray(intent.zero_axes) || intent.zero_axes.length > 3 || intent.zero_axes.some(axis=>typeof axis !== 'string' || axis.length > 64)))) return failure('malformed_request','Work offset index or axes malformed');
  if (intent.kind === 'query' && (typeof intent.query_kind !== 'string' || intent.query_kind.length > 64) || intent.kind === 'console_command' && (typeof intent.text !== 'string' || intent.text.length > 127) || intent.kind === 'job_move' && (typeof intent.target !== 'string' || intent.target.length > 124) || (intent.kind === 'job_select' || intent.kind === 'job_move' || intent.kind === 'job_delete') && (typeof intent.path !== 'string' || intent.path.length > 124) || (intent.kind === 'job_start' || intent.kind === 'job_cancel') && intent.path !== undefined && (typeof intent.path !== 'string' || intent.path.length === 0 || intent.path.length > 124)) return failure('malformed_request','Intent text exceeds bounds');
  return {ok:true,value:undefined};
}
