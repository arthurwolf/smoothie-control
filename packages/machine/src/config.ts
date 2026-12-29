import type { MachineConfig, MachineProfile, Result, TransportConfig } from '@smoothie-control/contracts';
import { machine_models, output_dialect } from './capabilities';
import { failure } from './diagnostics';
/** Bounds are engineering ceilings, never platform capacity or safety qualification. */
export function validate_config(config: MachineConfig): Result<void> {
  const profile = config.profile;
  if (!profile || profile.family !== 'smoothieware' || !/^[A-Za-z0-9_.-]{1,80}$/.test(profile.id) || !['v1','v2','unknown'].includes(profile.firmware_generation)) return failure('invalid_profile', 'Invalid explicit firmware profile');
  if (!profile.axis_map || !profile.units || !profile.capabilities || Array.isArray(profile.axis_map) || Array.isArray(profile.units) || Array.isArray(profile.capabilities) || profile.output_map !== undefined && !Array.isArray(profile.output_map)) return failure('invalid_profile','Profile collections are required bounded records');
  const limits = config.limits;
  const required_limits = ['max_receive_bytes','max_write_bytes','max_queue_depth','max_receive_work_per_turn','connect_timeout_ms','read_timeout_ms','write_timeout_ms'] as const;
  if (!limits || typeof limits !== 'object' || Array.isArray(limits) || required_limits.some(name=>!Number.isSafeInteger(limits[name]) || limits[name] <= 0 || limits[name] > 16777216) || Object.values(limits).some(value => value !== undefined && (!Number.isSafeInteger(value) || value <= 0 || value > 16777216))) return failure('invalid_profile', 'Transport limits require positive bounded safe integers');
  if (limits.max_queue_depth > 128 || limits.max_receive_bytes > 1048576 || limits.max_write_bytes > 65536 || limits.max_receive_work_per_turn > limits.max_receive_bytes) return failure('invalid_profile', 'Transport limits exceed portable service ceilings');
  if (!config.telemetry_policy || !Number.isSafeInteger(config.telemetry_policy.stale_after_ms) || config.telemetry_policy.stale_after_ms <= 0 || !Number.isSafeInteger(config.telemetry_policy.poll_interval_ms) || config.telemetry_policy.poll_interval_ms < 0) return failure('invalid_profile', 'Invalid telemetry policy');
  if (!config.authorization_port || typeof config.authorization_port.authorize !== 'function') return failure('invalid_profile', 'Host authorization port is required');
  const resource = service_limits(config);
  const axes = Object.entries(profile.axis_map);
  if (axes.length > resource.max_axes || new Set(axes.map(([,letter]) => letter)).size !== axes.length) return failure('invalid_profile', 'Axis mappings exceed bound or duplicate a wire axis');
  for (const [id,letter] of axes) if (!/^[A-Za-z][A-Za-z0-9_.-]{0,63}$/.test(id) || !/^[XYZABC]$/.test(letter) || !['mm','degree'].includes(profile.units[id] ?? '')) return failure('invalid_profile', 'Axis requires stable identity, supported wire letter and dimension');
  if (Object.keys(profile.capabilities).length > 128 || Object.entries(profile.capabilities).some(([key,value]) => key.length > 128 || typeof value !== 'boolean')) return failure('invalid_profile', 'Capabilities exceed bounded boolean map');
  if ((profile.output_map?.length ?? 0) > resource.max_outputs) return failure('invalid_profile','Output map exceeds resource bound');
  const models = machine_models(profile);
  if (models.outputs.length > resource.max_outputs || new Set(models.outputs.map(output => output.id)).size !== models.outputs.length) return failure('invalid_profile','Output mappings exceed bound or conflict');
  for (const output of profile.output_map ?? []) {
    const dialect = output_dialect(profile,output);
    if (!/^[A-Za-z][A-Za-z0-9_.-]{0,63}$/.test(output.id) || profile.units[output.id] !== output.unit || !dialect || !Number.isFinite(output.min) || !Number.isFinite(output.max) || output.min < 0 || output.min > output.max || output.max > dialect.ceiling) return failure('invalid_profile','Output needs an evidenced module mapping, compatible unit and bounded explicit range');
  }
  if (profile.output_map && new Set(profile.output_map.map(output=>`${output.write.on_code} ${output.tool ?? ''}`)).size !== profile.output_map.length) return failure('invalid_profile','Output commands overlap without an evidenced selector');
  for (const [target,range] of Object.entries(profile.override_limits ?? {})) {
    if (!['feed','speed','flow'].includes(target) || !range || typeof range !== 'object' || Array.isArray(range)) return failure('invalid_profile','Override limits name feed, speed or flow only');
    const {min,max} = range as {min?:number;max?:number};
    if (min !== undefined && (!Number.isFinite(min) || min < 1 || min > 1000) || max !== undefined && (!Number.isFinite(max) || max < 1 || max > 1000) || (min ?? 10) > (max ?? 200)) return failure('invalid_profile','Override limits must satisfy 1 <= min <= max <= 1000');
  }
  if (profile.axis_limits && Object.keys(profile.axis_limits).length > resource.max_axes) return failure('invalid_profile','Axis limit map exceeds bound');
  for (const [id,range] of Object.entries(profile.axis_limits ?? {})) {
    if (!(id in profile.axis_map) || Object.values(range).some(value=>!Number.isFinite(value) || Math.abs(value) > 1e9) || range.min !== undefined && range.max !== undefined && range.min > range.max || range.max_feed_rate !== undefined && range.max_feed_rate <= 0) return failure('invalid_profile','Axis range requires a configured axis and ordered finite bounds');
  }
  if (resource.max_line > limits.max_receive_bytes || resource.max_effects < limits.max_queue_depth+8 || resource.max_fields < axes.length) return failure('invalid_profile','Resource limits cannot hold reserved command, telemetry or terminal effects');
  const ceilings = {max_commands_per_request:8,max_response_bytes:1048576,max_listing_entries:4096,max_telemetry_fields:128,max_effects:256,max_line_bytes:16384,max_axes:6,max_outputs:32,max_errors:64};
  for (const [key,ceiling] of Object.entries(ceilings)) { const requested = limits[key as keyof typeof ceilings]; if (requested !== undefined && (!Number.isSafeInteger(requested) || requested <= 0 || requested > ceiling)) return failure('invalid_profile','Machine resource ceiling is invalid'); }
  for (const interval of [config.telemetry_policy.idle_poll_interval_ms,config.telemetry_policy.running_poll_interval_ms]) if (interval !== undefined && (!Number.isSafeInteger(interval) || interval < 0)) return failure('invalid_profile','Polling cadence requires bounded monotonic milliseconds');
  if (Object.keys(profile.units).length > 128 || Object.entries(profile.units).some(([id,unit]) => id.length > 64 || unit.length > 32)) return failure('invalid_profile','Units map exceeds bounds');
  if (profile.capabilities['query.firmware_identity.require_match'] === true &&
      (!profile.firmware_version || profile.capabilities['query.firmware_identity'] !== true))
    return failure('invalid_profile','Firmware pin requires a version and identity query');
  if (profile.firmware_version !== undefined && profile.firmware_version.length > 128) return failure('invalid_profile','Firmware version exceeds bound');
  return validate_transport(profile.transport);
}

/** Apply the same endpoint restrictions before a host opens a connection and at service creation. */
export function validate_transport(transport:TransportConfig):Result<void> {
  if (!transport || !['serial','http','websocket'].includes(transport.kind)) return failure('invalid_profile','Unknown transport kind');
  if (transport.kind === 'serial') {
    if (transport.port_id !== undefined && (transport.port_id.length > 256 || /[\x00-\x1f]/.test(transport.port_id))) return failure('invalid_profile','Serial port identity exceeds bound');
    if (!Number.isSafeInteger(transport.baud_rate) || transport.baud_rate <= 0 || transport.baud_rate > 4000000) return failure('invalid_profile', 'Serial profile needs explicit valid baud rate');
  } else {
    const websocket = transport.kind === 'websocket';
    const guidance = websocket
      ? 'Use a credential-free WebSocket URL ending in /command.'
      : 'Use a credential-free HTTP or HTTPS URL at the controller root.';
    try {
      const endpoint = websocket ? transport.url : transport.base_url;
      if (!portable_endpoint(endpoint, websocket)) return failure('invalid_profile', guidance);
      const url = new URL(endpoint);
      if (url.username || url.password || url.search || url.hash || (websocket ? !['ws:','wss:'].includes(url.protocol) || url.pathname !== '/command' : !['http:','https:'].includes(url.protocol) || url.pathname !== '/')) return failure('invalid_profile', guidance);
    } catch { return failure('invalid_profile', guidance); }
  }
  return {ok:true,value:undefined};
}

/** An HTTP origin in V2 selects its documented WebSocket command channel, not POST. */
export function command_transport(profile: MachineProfile): TransportConfig {
  if (profile.firmware_generation === 'v2' && profile.transport.kind === 'http') {
    const url = new URL(profile.transport.base_url); url.protocol = url.protocol === 'https:' ? 'wss:' : 'ws:'; url.pathname = '/command';
    return {kind:'websocket',url:url.href};
  }
  return profile.transport;
}

/** Coupled resource bounds derived from the frozen transport limits; all are checked before growth. */
export function service_limits(config: MachineConfig): {max_line:number;max_response:number;max_entries:number;max_fields:number;max_effects:number;max_commands:number;max_axes:number;max_outputs:number;max_errors:number} {
  const l = config.limits;
  return {max_line:l.max_line_bytes ?? Math.min(4096,l.max_receive_bytes),max_response:l.max_response_bytes ?? Math.min(65536,l.max_receive_bytes),max_entries:l.max_listing_entries ?? Math.min(256,l.max_queue_depth*4),max_fields:l.max_telemetry_fields ?? 128,max_effects:l.max_effects ?? l.max_queue_depth+8,max_commands:l.max_commands_per_request ?? 8,max_axes:l.max_axes ?? 6,max_outputs:l.max_outputs ?? 32,max_errors:l.max_errors ?? 16};
}

/** Shared conservative endpoint grammar: ASCII DNS/IPv4, optional canonical decimal port. IPv6 requires a future common parser. */
function portable_endpoint(endpoint: string, websocket: boolean): boolean {
  if (endpoint.length > 2048) return false;
  const match = /^(http|https|ws|wss):\/\/([A-Za-z0-9.-]+)(?::([1-9][0-9]{0,4}))?(\/command|\/)?$/.exec(endpoint);
  if (!match || (websocket ? !['ws','wss'].includes(match[1] ?? '') || match[4] !== '/command' : !['http','https'].includes(match[1] ?? '') || match[4] !== undefined && match[4] !== '/')) return false;
  const host = match[2] ?? ''; if (!host || host.length > 253) return false;
  if (match[3] !== undefined && Number(match[3]) > 65535) return false;
  const labels = host.split('.');
  if (labels.some(label=>!label || label.length > 63 || label.startsWith('-') || label.endsWith('-'))) return false;
  if (labels.every(label=>/^[0-9]+$/.test(label))) return labels.length === 4 && labels.every(label=>(label === '0' || !label.startsWith('0')) && Number(label) <= 255);
  // Numeric final labels trigger WHATWG legacy-IP parsing; disallow that alternate grammar.
  const final_label = labels[labels.length-1] ?? '';
  return /[A-Za-z]/.test(final_label) && !/^0x[0-9a-f]+$/i.test(final_label);
}
