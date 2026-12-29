import type { MachineConfig, MachineIntent, MachineSnapshot, Result } from '@smoothie-control/contracts';
import { filament_hotend, filament_ready, output_dialect } from '../capabilities';
import { board_path } from '../board_paths';
import { failure } from '../diagnostics';
import { format_decimal } from './numeric_fields';
import { resolve_profile } from './profile_registry';
import type { WireCommand } from './profile_types';

const ACTIVE_JOB_STATES = ['running','starting','pause_requested','resume_requested','cancelling','suspended','paused'];
/** Observed Idle with no file workflow in progress; stale or unknown states fail closed. */
function idle_without_file(snapshot: MachineSnapshot): boolean { return snapshot.machine_state === 'Idle' && snapshot.timestamp !== 0 && !ACTIVE_JOB_STATES.includes(snapshot.job.state); }
/** Physical travel requires a closed range and a positive feed ceiling on every requested axis. */
function complete_travel(profile: MachineConfig['profile'], id: string): boolean {
  const limits = profile.axis_limits?.[id];
  return limits?.min !== undefined && limits.max !== undefined && limits.max_feed_rate !== undefined &&
    Number.isFinite(limits.min) && Number.isFinite(limits.max) && limits.min < limits.max &&
    Number.isFinite(limits.max_feed_rate) && limits.max_feed_rate > 0;
}
/** Defaults 10..200 percent; hosts may widen up to the controller clamp of 1000 via `override_limits`. */
export function override_bounds(config: MachineConfig, target: 'feed'|'speed'|'flow'): {min:number;max:number} {
  const limit = config.profile.override_limits?.[target];
  return {min:limit?.min ?? 10,max:limit?.max ?? 200};
}
/** Resolve a typed operation before admission; no user value becomes command grammar. */
export function serialize(config: MachineConfig, intent: MachineIntent, snapshot: MachineSnapshot, reported_build: string | null = null): Result<readonly WireCommand[]> {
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
      const queries: Readonly<Record<string,string>> = {work_systems:'$#',machine_config:config.profile.firmware_generation === 'v1' ? 'cat /sd/config -d 0' : 'cat /sd/config.ini -d',firmware_identity:'M115',installation_identity:'cat /sd/www/sc-installation-id.txt 1',modal_state:'$G',status:'get status',position:'M114',temperature:'M105',endstops:'M119',homing:'G28.6',job_progress:'M27',job_time:'progress'};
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
      if (intent.axis === 'E' && config.profile.capabilities['jog.extruder'] === true) {
        if (!filament_hotend(config.profile)) return failure('unsupported_operation', 'Filament requires a single mapped V2 hotend');
        if (!reported_build || reported_build !== config.profile.firmware_version)
          return failure('firmware_identity_mismatch', 'Verify the configured firmware before feeding filament');
        if (!filament_ready(config.profile, snapshot)) return failure('busy', 'Check hotend readings, tool and idle state before feeding filament');
        if (![-5, -1, 1, 5].includes(intent.delta) || intent.feed_rate !== 60)
          return failure('out_of_range', 'Filament moves require 1 or 5 mm at 60 mm/min');
        text = `$J -r E${intent.delta} F60`;
        break;
      }
      const letter = config.profile.axis_map[intent.axis];
      if (!letter || !/^[XYZABC]$/.test(letter)) return failure('invalid_axis', 'Unknown or unsupported jog axis');
      const rotary_letter = /^[ABC]$/.test(letter);
      const unit = config.profile.units[intent.axis];
      const rotary = rotary_letter && unit === 'degree';
      if (unit !== 'mm' && !rotary) return failure('invalid_unit', 'Jog requires millimetres or a rotary A/B/C axis in degrees');
      if (rotary && config.profile.capabilities['jog.rotary'] !== true) return failure('unsupported_operation', 'Rotary jogging requires explicit profile support');
      if (rotary && (!reported_build || reported_build !== config.profile.firmware_version))
        return failure('firmware_identity_mismatch','Rotary jogging requires the configured build on the live transport');
      if (snapshot.machine_state !== 'Idle' && snapshot.machine_state !== 'Jog' || ['running','starting','pause_requested','resume_requested','cancelling','suspended','paused'].includes(snapshot.job.state) || snapshot.timestamp === 0) return failure('busy', 'Jog requires a current observed Idle or Jog state');
      if (!Number.isFinite(intent.delta) || intent.delta === 0 || !Number.isFinite(intent.feed_rate) || intent.feed_rate <= 0) return failure('out_of_range', 'Jog requires finite nonzero delta and positive feed per minute');
      const physical = config.profile.capabilities['jog.machine_limits'] === true;
      if (physical && !complete_travel(config.profile, intent.axis)) return failure('invalid_profile','Machine travel requires position and feed bounds');
      if (physical && snapshot.homed?.[intent.axis] !== 'known_homed') return failure('busy','Machine travel requires a referenced axis');
      const range = config.profile.axis_limits?.[intent.axis];
      if (snapshot.machine_state === 'Jog' && (range?.min !== undefined || range?.max !== undefined)) return failure('busy','A bounded axis accepts the next jog only after the previous motion ended');
      if (rotary && (range?.min === undefined || range.max === undefined || range.max_feed_rate === undefined))
        return failure('invalid_profile', 'Rotary jogging requires position and feed bounds');
      const delta = format_decimal(intent.delta); const feed = format_decimal(intent.feed_rate);
      if (!delta.ok) return delta; if (!feed.ok) return feed;
      if (delta.value === '0' || feed.value === '0') return failure('out_of_range', 'Jog is below command precision');
      if (range?.max_feed_rate !== undefined && Math.max(intent.feed_rate, Number(feed.value)) > range.max_feed_rate)
        return failure('out_of_range','Jog exceeds configured feed bound');
      if (range?.min !== undefined || range?.max !== undefined) {
        const machine_limits = rotary || physical;
        const position = machine_limits ? snapshot.status_machine_axes?.[intent.axis] :
          rotary_letter ? snapshot.machine_axes?.[intent.axis] : snapshot.axes[intent.axis];
        if (position?.validity !== 'known' || position.value === null || position.unit !== unit ||
            snapshot.status_observed_at === undefined || position.observed_at !== snapshot.status_observed_at) return failure('busy','Bounded jog requires a fresh position in the configured units');
        if (physical && (position.value < range.min! || position.value > range.max!))
          return failure('out_of_range','Jog starts outside machine travel');
        const target = position.value + intent.delta;
        const encoded_target = position.value + Number(delta.value);
        if (!Number.isFinite(target) || range.min !== undefined && Math.min(target, encoded_target) < range.min ||
            range.max !== undefined && Math.max(target, encoded_target) > range.max) return failure('out_of_range','Jog exceeds configured axis range');
      }
      text = `$J -r ${letter}${delta.value} F${feed.value}`; break;
    }
    case 'probe_search': {
      const p = config.profile;
      const profile = snapshot.interface_profile;
      if (!reported_build || reported_build !== p.firmware_version)
        return failure('firmware_identity_mismatch','Probe search needs a verified build');
      if (profile?.status !== 'ready' || !profile.probe || snapshot.probe !== 'open' ||
          !idle_without_file(snapshot) || snapshot.alarms.length || snapshot.door === 'open' || snapshot.connection_state !== 'connected')
        return failure('busy','Probe search requires an idle machine and an open probe');
      const speed = snapshot.spindle?.speed, power = snapshot.laser?.power;
      if ((profile.spindle && (speed?.validity !== 'known' || speed.value !== 0)) ||
          (profile.laser && (power?.validity !== 'known' || power.value !== 0)))
        return failure('busy','Confirm spindle and laser are off');
      const letter = p.axis_map[intent.axis];
      const limits = p.axis_limits?.[intent.axis];
      const position = snapshot.status_machine_axes?.[intent.axis];
      if (!letter || !/^[XYZ]$/.test(letter) || !p.capabilities['probe_search.'+letter] ||
          limits?.min === undefined || limits.max === undefined || limits.max_feed_rate === undefined)
        return failure('invalid_axis','Probe axis needs explicit support and travel limits');
      if (snapshot.homed?.[intent.axis] !== 'known_homed' || position?.validity !== 'known' ||
          position.unit !== 'mm' || position.value === null || snapshot.status_observed_at === undefined || position.observed_at !== snapshot.status_observed_at)
        return failure('busy','Probe axis needs a fresh referenced machine position');
      const delta = format_decimal(intent.delta), feed = format_decimal(intent.feed_rate);
      const start = position.value;
      if (!delta.ok || !feed.ok || Math.abs(intent.delta)<0.001 || intent.feed_rate<0.001 ||
          (letter === 'Z' && intent.delta>0) || Math.max(intent.feed_rate,Number(feed.value))>limits.max_feed_rate ||
          !Number.isFinite(start) || Math.min(start,start+intent.delta,start+Number(delta.value))<limits.min ||
          Math.max(start,start+intent.delta,start+Number(delta.value))>limits.max)
        return failure('out_of_range','Search exceeds travel or feed limits');
      if (intent.probe_sample !== undefined && typeof intent.probe_sample !== 'boolean')
        return failure('invalid_request','Invalid probe sample flag');
      if (intent.probe_sample) {
        if (letter !== 'Z' || !p.capabilities['probe_sample.Z'])
          return failure('missing_capability','Only qualified downward samples may miss');
        response_kind = 'probe_sample';
      }
      text = (intent.probe_sample ? 'G38.3 ' : 'G38.2 ')+letter+delta.value+' F'+feed.value;
      break;
    }
    case 'move_absolute_xy': {
      const {profile} = config;
      const target = intent.absolute_target;
      if (!reported_build || reported_build !== profile.firmware_version)
        return failure('firmware_identity_mismatch','Coordinated movement requires the configured build on the live transport');
      if (snapshot.connection_state !== 'connected' || !idle_without_file(snapshot) || target.session_id !== snapshot.session_id ||
          snapshot.work_offset?.validity !== 'known' || snapshot.work_offset.value !== target.work_offset)
        return failure('busy','Absolute move requires an idle controller in the selected session and work frame');
      const feed = format_decimal(intent.feed_rate);
      if (!feed.ok) return feed;
      const encoded_feed = Number(feed.value);
      const words: string[] = [];
      for (const [wire_axis, value, origin] of [['X', target.x, target.origin_x], ['Y', target.y, target.origin_y]] as const) {
        const id = Object.keys(profile.axis_map).find(axis => profile.axis_map[axis] === wire_axis);
        if (!id || profile.units[id] !== 'mm') return failure('invalid_axis','Absolute move requires mapped millimetre XY axes');
        const work = snapshot.status_work_axes?.[id], machine = snapshot.status_machine_axes?.[id];
        if (!work || !machine || work.validity !== 'known' || machine.validity !== 'known' || work.unit !== 'mm' ||
            machine.unit !== 'mm' || snapshot.status_observed_at === undefined || work.observed_at !== snapshot.status_observed_at || machine.observed_at !== snapshot.status_observed_at ||
            work.value === null || machine.value === null || Math.abs(machine.value - work.value - origin) > 0.01)
          return failure('busy','Absolute move requires a current paired XY position in the selected origin');
        const range = profile.axis_limits?.[id];
        // A tolerated origin difference must not allow the relative $J endpoint past a machine limit.
        const physical = profile.capabilities['jog.machine_limits'] === true;
        if (physical && !complete_travel(profile, id)) return failure('invalid_profile','Machine travel requires position and feed bounds');
        if (physical && snapshot.homed?.[id] !== 'known_homed') return failure('busy','Machine travel requires a referenced axis');
        const start = physical ? machine.value : work.value;
        const points = physical ? [start, value + origin, start + (value - work.value)] : [start, value];
        const low = range?.min, high = range?.max;
        if (low === undefined || high === undefined ||
            points.some(point => !Number.isFinite(point) || point < low || point > high) ||
            (range?.max_feed_rate !== undefined && Math.max(intent.feed_rate, encoded_feed) > range.max_feed_rate))
          return failure('out_of_range','Absolute move is outside configured travel or feed bounds');
        const delta = format_decimal(value - work.value);
        if (!delta.ok) return delta;
        const encoded_target = start + Number(delta.value);
        if (!Number.isFinite(encoded_target) || encoded_target < low || encoded_target > high)
          return failure('out_of_range','Encoded absolute move exceeds configured travel bounds');
        if (delta.value !== '0') words.push(wire_axis + delta.value);
      }
      if (!words.length || intent.feed_rate <= 0 || feed.value === '0') return failure('out_of_range','Absolute move is below command precision');
      text = `$J -r ${words.join(' ')} F${feed.value}`; break;
    }
    case 'set_output': return serialize_output(config, snapshot, intent, spec.meaning);
    case 'job_list':
      if (intent.prefix !== undefined && (typeof intent.prefix !== 'string' || new TextEncoder().encode(intent.prefix).length > 120 || /[\x00-\x1f\x7f/\\]/.test(intent.prefix))) return failure('malformed_request','Invalid filename prefix');
      if (config.profile.firmware_generation === 'v2' && config.profile.capabilities['protocol.grbl_mode'] !== false) return failure('unsupported_operation', 'M20 listing requires an explicitly non-GRBL profile');
      text = 'M20';
      if (intent.path && config.profile.firmware_generation === 'v2') {
        const directory = intent.path.replace(/\/$/, '');
        if (directory !== '/sd') {
          const checked = board_path(directory,120,'v2');
          if (!checked.ok) return checked;
          if (checked.value.absolute !== directory) return failure('unrepresentable_path','Expected an absolute SD directory');
        }
        text = 'ls ' + directory;
      }
      break;
    case 'job_delete':
    case 'job_move': {
      const profile = config.profile;
      if (profile.firmware_generation !== 'v2' || profile.capabilities['protocol.grbl_mode'] !== false || !profile.capabilities['job.list'])
        return failure('unsupported_operation','File changes require non-GRBL V2 directory listings');
      if (!snapshot.timestamp || snapshot.machine_state !== 'Idle' || !(snapshot.job.state === 'complete' || (snapshot.job.state === 'unknown' && !snapshot.job.path)))
        return failure('busy','Finish the current job before editing files');
      const valid = (value:string):boolean => {
        if (typeof value !== 'string') return false;
        const path = board_path(value,120,'v2');
        return path.ok && path.value.absolute === value && /^\/sd\/([a-zA-Z0-9_-]([a-zA-Z0-9_. -]*[a-zA-Z0-9_-])?\/)*[a-zA-Z0-9_-][a-zA-Z0-9_. -]*\.(gcode|gco|nc|ngc|tap|g)$/i.test(value);
      };
      if (!valid(intent.path) || !snapshot.job_listing) return failure('unrepresentable_path','Expected a listed SD program');
      const entries = snapshot.job_listing.entries;
      if (entries.filter(entry => entry.path === intent.path && entry.selectable && entry.kind !== 'directory').length !== 1)
        return failure('selection_changed','Refresh the folder and review the file again');
      if (intent.kind === 'job_move') {
        if (!valid(intent.target) || entries.some(entry => entry.path.toLowerCase() === intent.target.toLowerCase()))
          return failure('unrepresentable_path','Choose a new absolute SD program path');
        text = 'mv "' + intent.path + '" "' + intent.target + '"';
      } else text = 'rm "' + intent.path + '"';
      break;
    }
    case 'job_select': {
      const path = board_path(intent.path,120,config.profile.firmware_generation);
      if (!path.ok) return path;
      if (['running','paused','starting','pause_requested','resume_requested','cancelling','suspended'].includes(snapshot.job.state)) return failure('busy', 'A job is already active. You can browse files now and select one after the job ends.');
      text = `M23 ${path.value.relative}`; break;
    }
    case 'job_start':
      if (snapshot.job.state !== 'selected' || !snapshot.job.path) return failure('busy', 'Start requires an acknowledged selected file');
      if (intent.path !== undefined && intent.path !== snapshot.job.path) return failure('selection_changed', 'Reviewed program no longer matches controller selection');
      text = 'M24'; break;
    case 'job_pause':
      if (snapshot.job.state !== 'running') return failure('busy', 'Pause requires observed running file');
      text = 'M25'; break;
    case 'job_resume':
      if (snapshot.job.state !== 'paused' || !snapshot.job.path) return failure('busy', 'Resume requires observed M25 pause on the selected file');
      text = 'M24'; break;
    case 'job_cancel':
      if (!snapshot.job.path || (intent.path !== undefined && intent.path !== snapshot.job.path)) return failure('selection_changed', 'Reviewed job no longer matches controller playback');
      if (!['running','paused','suspended','pause_requested','resume_requested'].includes(snapshot.job.state)) return failure('busy', 'Reviewed job is no longer active');
      text = 'abort'; response_kind = 'abort'; break;
    case 'stop':
      if (config.profile.firmware_generation === 'v2') return {ok:true,value:[{text:'\x18',response_kind:'halt_v2',mutating:true,meaning:spec.meaning}]};
      text = 'M112'; break;
    case 'set_override': {
      const target = intent.target;
      if (target !== 'feed' && target !== 'speed' && target !== 'flow') return failure('malformed_request','Override target must be feed, speed or flow');
      if (config.profile.capabilities[`override.${target}`] !== true) return failure('missing_capability',`Required configured capability: override.${target}`);
      // Extruder and Laser both consume M221; one profile may claim it for only one meaning.
      if (target !== 'feed' && config.profile.capabilities[`override.${target === 'flow' ? 'speed' : 'flow'}`] === true) return failure('invalid_profile','M221 cannot serve both flow and speed overrides');
      const bounds = override_bounds(config, target);
      if (!Number.isFinite(intent.percent) || intent.percent < bounds.min || intent.percent > bounds.max) return failure('out_of_range',`Override percent outside ${bounds.min}..${bounds.max}`);
      text = `${target === 'feed' ? 'M220' : 'M221'} S${Math.floor(intent.percent+0.5)}`; break;
    }
    case 'set_babystep': {
      const letter = config.profile.axis_map[intent.axis];
      if (!letter || !/^[XYZ]$/.test(letter)) return failure('invalid_axis','Babystep supports configured X, Y or Z axes');
      if (config.profile.units[intent.axis] !== 'mm') return failure('invalid_unit','Babystep requires configured millimetre axes');
      // Remembered file state cannot authorize motion after controller status expires.
      const status = snapshot.machine_state;
      const during_job = config.profile.capabilities['babystep.during_job'] === true && ['running','paused'].includes(snapshot.job.state) && (/^(?:Run|Hold)(?::[0-9]+)?(?![\s\S])/.test(status) || (snapshot.job.state === 'paused' && /^Idle(?::[0-9]+)?(?![\s\S])/.test(status)));
      if (!during_job && !idle_without_file(snapshot)) return failure('busy','Babystep requires a current observed Idle state without an active file');
      if (!Number.isFinite(intent.delta) || intent.delta === 0 || Math.abs(intent.delta) > 1) return failure('out_of_range','Babystep requires a finite nonzero delta of at most 1 mm');
      const delta = format_decimal(intent.delta); if (!delta.ok) return delta;
      if (delta.value === '0' || delta.value === '-0') return failure('out_of_range','Babystep is below command precision');
      text = `G43.2 ${letter}${delta.value}`; break;
    }
    case 'set_z_offset': {
      if (!Object.values(config.profile.axis_map).includes('Z')) return failure('invalid_axis','Z offset requires a configured Z axis');
      if (!idle_without_file(snapshot)) return failure('busy','Z offset requires a current observed Idle state without an active file');
      if (!Number.isFinite(intent.value) || Math.abs(intent.value) > 50) return failure('out_of_range','Z offset must be finite and within 50 mm');
      const value = format_decimal(intent.value); if (!value.ok) return value;
      text = `M206 Z${value.value}`; break;
    }
    case 'set_tool':
      if (!Number.isInteger(intent.tool) || intent.tool < 0 || intent.tool > 255) return failure('out_of_range','Tool must be an integer 0..255');
      if (!idle_without_file(snapshot)) return failure('busy','Tool select requires a current observed Idle state without an active file');
      text = `T${intent.tool}`; break;
    case 'set_work_offset': {
      if (!Number.isInteger(intent.index) || intent.index < 1 || intent.index > 9) return failure('out_of_range','Work offset index must be an integer 1..9 (G54..G59.3)');
      if (!idle_without_file(snapshot)) return failure('busy','Work offset requires a current observed Idle state without an active file');
      if (intent.zero_axes === undefined) { text = intent.index <= 6 ? `G${53+intent.index}` : `G59.${intent.index-6}`; break; }
      if (!intent.zero_axes.length || intent.zero_axes.length > 3 || new Set(intent.zero_axes).size !== intent.zero_axes.length) return failure('invalid_axis','Zeroing requires one to three unique configured axes');
      const letters: string[] = [];
      for (const axis of intent.zero_axes) { const letter = config.profile.axis_map[axis]; if (!letter || !/^[XYZ]$/.test(letter)) return failure('invalid_axis','Zeroing supports configured X, Y or Z axes'); letters.push(`${letter}0`); }
      text = `G10 L20 P${intent.index} ${letters.join(' ')}`; break;
    }
    case 'unlock':
      if (snapshot.machine_state !== 'Alarm' && !snapshot.machine_state.startsWith('Alarm:')) return failure('invalid_state', 'Unlock requires an observed alarm');
      text = 'M999'; break;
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
function serialize_output(config: MachineConfig, snapshot: MachineSnapshot, intent: Extract<MachineIntent,{kind:'set_output'}>, meaning: string): Result<readonly WireCommand[]> {
  const mapping = config.profile.output_map?.find(output=>output.id === intent.output_id);
  if (!mapping) return failure('unsupported_operation','No host output mapping for this identity');
  const dialect = output_dialect(config.profile,mapping);
  if (!dialect) return failure('unsupported_operation','Output encoding is not evidenced for this generation/module');
  if (intent.unit !== mapping.unit) return failure('invalid_unit','Output unit differs from host mapping');
  if (mapping.kind === 'heater' && mapping.tool !== undefined && !(snapshot.tool?.validity === 'known' && snapshot.tool.value === mapping.tool))
    return failure('busy','This hotend can be set only while its tool is selected');
  if (mapping.kind === 'switch') {
    if (intent.value !== 0 && intent.value !== 1) return failure('out_of_range','A switch takes 0 or 1');
    return {ok:true,value:[{text:`${intent.value ? mapping.write.on_code : mapping.write.off_code}\n`,response_kind:'set_output',mutating:true,meaning}]};
  }
  if (!Number.isFinite(intent.value) || intent.value < mapping.min || intent.value > mapping.max) return failure('out_of_range','Output outside configured range');
  const value = format_decimal(intent.value*dialect.scale); if (!value.ok) return value;
  const text = intent.value === 0 && mapping.write.off_code ? `${mapping.write.off_code}\n` : `${mapping.write.on_code} S${value.value}\n`;
  if (text.length > Math.min(128,config.limits.max_write_bytes)) return failure('out_of_range','Output command too long');
  return {ok:true,value:[{text,response_kind:'set_output',mutating:true,meaning}]};
}
