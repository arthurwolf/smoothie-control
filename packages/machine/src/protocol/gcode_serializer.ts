import type { MachineConfig, MachineIntent, MachineSnapshot, Result } from '@smoothie-control/contracts';
import { output_dialect } from '../capabilities';
import { board_path } from '../board_paths';
import { failure } from '../diagnostics';
import { format_decimal } from './numeric_fields';
import { resolve_profile } from './profile_registry';
import type { WireCommand } from './profile_types';

/** Resolve a typed operation before admission; no user value becomes command grammar. */
export function serialize(config: MachineConfig, intent: MachineIntent, snapshot: MachineSnapshot): Result<readonly WireCommand[]> {
  const resolved = resolve_profile(config.profile);
  if (!resolved.ok) return resolved;
  const query = intent.kind === 'query' ? intent.query_kind : intent.kind;
  const spec = resolved.value.operations.find(item => item.kind === query);
  if (!spec) return failure('unsupported_operation', 'No evidenced mapping for operation');
  if (config.profile.capabilities[spec.capability] !== true) return failure('missing_capability', `Required configured capability: ${spec.capability}`);
  let text: string;
  let response_kind: string = query;
  switch (intent.kind) {
    case 'query': {
      const queries: Readonly<Record<string,string>> = {modal_state:'$G',status:'get status',position:'M114',temperature:'M105',endstops:'M119',homing:'G28.6',job_progress:'M27'};
      const command = queries[intent.query_kind];
      if (!command) return failure('unsupported_operation', 'Unknown typed query');
      text = command; break;
    }
    case 'home': {
      if (snapshot.machine_state !== 'Idle' || ['running','starting','pause_requested','resume_requested','cancelling','suspended','paused'].includes(snapshot.job.state)) return failure('busy', 'Home requires current observed Idle state without an active file');
      if (!intent.axes.length || intent.axes.length > 6 || new Set(intent.axes).size !== intent.axes.length) return failure('invalid_axis', 'Home requires unique configured axes');
      const letters: string[] = [];
      for (const axis of intent.axes) {
        const letter = config.profile.axis_map[axis];
        if (!letter || !/^[XYZABC]$/.test(letter)) return failure('invalid_axis', 'Unknown or unsupported home axis');
        letters.push(`${letter}0`);
      }
      if (config.profile.capabilities['protocol.grbl_mode'] === undefined) return failure('invalid_profile', 'Homing requires an explicit protocol.grbl_mode setting');
      text = `${config.profile.capabilities['protocol.grbl_mode'] ? 'G28.2' : 'G28'} ${letters.join(' ')}`;
      break;
    }
    case 'jog': {
      const letter = config.profile.axis_map[intent.axis];
      if (!letter || !/^[XYZABC]$/.test(letter)) return failure('invalid_axis', 'Unknown or unsupported jog axis');
      if (config.profile.units[intent.axis] !== 'mm') return failure('invalid_unit', 'This evidenced jog dialect requires configured millimetre axes');
      if (snapshot.machine_state !== 'Idle' || ['running','starting','pause_requested','resume_requested','cancelling','suspended','paused'].includes(snapshot.job.state) || snapshot.timestamp === 0) return failure('busy', 'Jog requires a current observed Idle state');
      if (!Number.isFinite(intent.delta) || intent.delta === 0 || !Number.isFinite(intent.feed_rate) || intent.feed_rate <= 0) return failure('out_of_range', 'Jog requires finite nonzero delta and positive mm/min feed');
      const range = config.profile.axis_limits?.[intent.axis];
      if (range?.max_feed_rate !== undefined && intent.feed_rate > range.max_feed_rate) return failure('out_of_range','Jog exceeds configured feed bound');
      if (range?.min !== undefined || range?.max !== undefined) {
        const position = /^[ABC]$/.test(letter) ? snapshot.machine_axes?.[intent.axis] : snapshot.axes[intent.axis];
        if (position?.validity !== 'known' || position.value === null || position.unit !== 'mm') return failure('busy','Bounded jog requires known fresh work position');
        const target = position.value + intent.delta;
        if (!Number.isFinite(target) || range.min !== undefined && target < range.min || range.max !== undefined && target > range.max) return failure('out_of_range','Jog exceeds configured work-coordinate range');
      }
      const delta = format_decimal(intent.delta); const feed = format_decimal(intent.feed_rate);
      if (!delta.ok) return delta; if (!feed.ok) return feed;
      if (delta.value === '0' || feed.value === '0') return failure('out_of_range', 'Jog is below command precision');
      text = `$J -r ${letter}${delta.value} F${feed.value}`; break;
    }
    case 'set_output': return serialize_output(config, intent, spec.meaning);
    case 'job_list':
      if (config.profile.firmware_generation === 'v2' && config.profile.capabilities['protocol.grbl_mode'] !== false) return failure('unsupported_operation', 'M20 listing requires an explicitly non-GRBL profile');
      text = 'M20'; break;
    case 'job_select': {
      const path = board_path(intent.path,120,config.profile.firmware_generation);
      if (!path.ok) return path;
      if (['running','paused','starting','pause_requested','resume_requested','cancelling','suspended'].includes(snapshot.job.state)) return failure('busy', 'Abort the existing file workflow before selecting another');
      text = `M23 ${path.value.relative}`; break;
    }
    case 'job_start':
      if (snapshot.job.state !== 'selected' || !snapshot.job.path) return failure('busy', 'Start requires an acknowledged selected file');
      text = 'M24'; break;
    case 'job_pause':
      if (snapshot.job.state !== 'running') return failure('busy', 'Pause requires observed running file');
      text = 'M25'; break;
    case 'job_resume':
      if (snapshot.job.state !== 'paused' || !snapshot.job.path) return failure('busy', 'Resume requires observed M25 pause on the selected file');
      text = 'M24'; break;
    case 'job_cancel': text = 'abort'; response_kind = 'abort'; break;
    case 'stop':
      if (config.profile.firmware_generation === 'v2') return {ok:true,value:[{text:'\x18',response_kind:'halt_v2',mutating:true,meaning:spec.meaning}]};
      text = 'M112'; break;
    case 'console_command':
      if (!intent.text || !/^[\x20-\x7e]+$/.test(intent.text) || /[;*()]/.test(intent.text) || /^[GM]/.test(intent.text) && /[GM]/.test(intent.text.slice(2)) || /^N[0-9]/.test(intent.text) || /^(?:M28|M29)(?:[ \t]|$)|^(?:ed|load|reset|dfu|flash)(?:[ \t]|$)/i.test(intent.text)) return failure('malformed_request', 'Console accepts one bounded printable command without delimiters/comments');
      text = intent.text; break;
    default: return failure('unsupported_operation', 'Operation has no wire command');
  }
  if (text.length + 1 > Math.min(config.limits.max_write_bytes, resolved.value.command_bytes)) return failure('out_of_range', 'Encoded command including LF exceeds selected dialect limit');
  const commands: WireCommand[] = [{text:`${text}\n`,response_kind,mutating:spec.mutating,meaning:spec.meaning}];
  if (intent.kind === 'query' && (intent.query_kind === 'status' || intent.query_kind === 'position')) {
    if (config.limits.max_write_bytes < 3) return failure('out_of_range','Modal observation requires a three-byte command');
    commands.unshift({text:'$G\n',response_kind:'modal_state',mutating:false,meaning:'Observed length mode before coordinate sample'});
  }
  if (commands.length > (config.limits.max_commands_per_request ?? 8)) return failure('out_of_range','Query dependencies exceed command budget');
  return {ok:true,value:commands};
}

/** Only canonical host-provided mappings select a fixed evidenced encoding, never authored command templates. */
function serialize_output(config: MachineConfig, intent: Extract<MachineIntent,{kind:'set_output'}>, meaning: string): Result<readonly WireCommand[]> {
  const mapping = config.profile.output_map?.find(output=>output.id === intent.output_id);
  if (!mapping) return failure('unsupported_operation','No host output mapping for this identity');
  const dialect = output_dialect(config.profile,mapping);
  if (!dialect) return failure('unsupported_operation','Output encoding is not evidenced for this generation/module');
  if (intent.unit !== mapping.unit) return failure('invalid_unit','Output unit differs from host mapping');
  if (!Number.isFinite(intent.value) || intent.value < mapping.min || intent.value > mapping.max) return failure('out_of_range','Output outside configured range');
  const value = format_decimal(intent.value*dialect.scale); if (!value.ok) return value;
  const text = intent.value === 0 && mapping.write.off_code ? `${mapping.write.off_code}\n` : `${mapping.write.on_code} S${value.value}\n`;
  if (text.length > Math.min(128,config.limits.max_write_bytes)) return failure('out_of_range','Output command too long');
  return {ok:true,value:[{text,response_kind:'set_output',mutating:true,meaning}]};
}
