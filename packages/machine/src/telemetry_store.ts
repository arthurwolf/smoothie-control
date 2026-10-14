import type { JsonValue, MachineConfig, MachineSnapshot, Measurement } from '@smoothie-control/contracts';
import { service_limits } from './config';
import { immutable } from './diagnostics';
import { effective_capabilities, machine_models } from './capabilities';
import { numeric_fields, parse_decimal } from './protocol/numeric_fields';
/** Field timestamps belong only to parsed observations, not transport receipts. */
export class TelemetryStore {
  snapshot: MachineSnapshot;
  status_observed_at: number | undefined;
  paused_by_service = false;
  machine_axes: Record<string,Measurement> = {};
  homed: Record<string,Measurement> = {};
  endstops: Record<string,Measurement> = {};
  temperature_targets: Record<string,Measurement> = {};
  job_total: Measurement | undefined;
  length_mode: 'mm'|'in'|undefined;
  length_mode_at: number | undefined;
  constructor(private readonly config: MachineConfig) {
    const axes: Record<string,Measurement> = {};
    for (const [id] of Object.entries(config.profile.axis_map)) axes[id] = {value:null,unit:config.profile.units[id] ?? '',observed_at:0,validity:'unknown'};
    this.snapshot = {session_id:0,connection_state:'disconnected',machine_state:'unknown',timestamp:0,capabilities:effective_capabilities(config.profile),axes,outputs:Object.fromEntries(machine_models(config.profile).outputs.map(output => [output.id,{value:null,unit:output.unit,observed_at:0,validity:'unknown' as const}])),temperatures:{},job:{state:'unknown'},alarms:[]};
  }
  /** Detached snapshot state for atomic turn execution. */
  copy(): TelemetryStore { const next = new TelemetryStore(this.config); next.snapshot = structuredClone(this.snapshot); next.status_observed_at = this.status_observed_at; next.paused_by_service = this.paused_by_service; next.machine_axes = structuredClone(this.machine_axes); next.homed = structuredClone(this.homed); next.endstops = structuredClone(this.endstops); next.temperature_targets = structuredClone(this.temperature_targets); next.length_mode = this.length_mode; next.length_mode_at = this.length_mode_at; next.job_total = this.job_total ? {...this.job_total} : undefined; return next; }
  /** Replace only explicitly changed fields in a new coherent snapshot. */
  update(patch: Partial<MachineSnapshot>): void { this.snapshot = {...this.snapshot,...patch}; }
  /** Disposal drops retained observations; immutable configuration lives with the service object. */
  release_observations(): void {
    this.machine_axes = {}; this.homed = {}; this.endstops = {}; this.temperature_targets = {}; this.job_total = undefined;
    this.length_mode = undefined; this.length_mode_at = undefined; this.status_observed_at = undefined; this.paused_by_service = false;
    this.snapshot = {...this.snapshot,axes:{},outputs:{},temperatures:{},job:{state:'unknown'},alarms:[]};
  }
  /** Export a detached immutable ownership tree rather than internal mutable maps. */
  export_snapshot(): MachineSnapshot {
    const homed: Record<string,'known_homed'|'known_unhomed'|'unknown'> = {};
    for (const id of Object.keys(this.config.profile.axis_map)) { const field = this.homed[id]; homed[id] = field?.validity !== 'known' ? 'unknown' : field.value === 1 ? 'known_homed' : 'known_unhomed'; }
    const endstops: Record<string,'triggered'|'open'|'unknown'> = {};
    for (const [id,field] of Object.entries(this.endstops)) endstops[id] = field.validity !== 'known' ? 'unknown' : field.value === 1 ? 'triggered' : 'open';
    return immutable(structuredClone({...this.snapshot,work_axes:this.snapshot.axes,machine_axes:this.machine_axes,homed,endstops}));
  }
  /** Invalidate connectivity-dependent values while preserving their last observation. */
  stale(now_ms: number, force = false): boolean {
    let changed = false;
    const expire = (fields: Readonly<Record<string,Measurement>>): Record<string,Measurement> => {
      const next: Record<string,Measurement> = {};
      for (const [id,field] of Object.entries(fields)) {
        const stale = field.validity === 'known' && (force || now_ms - field.observed_at >= this.config.telemetry_policy.stale_after_ms);
        next[id] = stale ? {...field,validity:'stale'} : field;
        changed ||= stale;
      }
      return next;
    };
    if (force || this.length_mode_at !== undefined && now_ms-this.length_mode_at >= this.config.telemetry_policy.stale_after_ms) { this.length_mode = undefined; this.length_mode_at = undefined; }
    this.machine_axes = expire(this.machine_axes); this.homed = expire(this.homed); this.endstops = expire(this.endstops); this.temperature_targets = expire(this.temperature_targets);
    if (this.job_total?.validity === 'known' && (force || now_ms-this.job_total.observed_at >= this.config.telemetry_policy.stale_after_ms)) { this.job_total = {...this.job_total,validity:'stale'}; changed = true; }
    const axes = expire(this.snapshot.axes), outputs = expire(this.snapshot.outputs), temperatures = expire(this.snapshot.temperatures);
    let progress = this.snapshot.job.progress;
    if (progress?.validity === 'known' && (force || now_ms - progress.observed_at >= this.config.telemetry_policy.stale_after_ms)) { progress = {...progress,validity:'stale'}; changed = true; }
    if (force || this.status_observed_at !== undefined && now_ms - this.status_observed_at >= this.config.telemetry_policy.stale_after_ms) {
      changed ||= this.snapshot.machine_state !== 'unknown'; this.update({machine_state:'unknown'}); this.status_observed_at = undefined;
    }
    if (changed) this.update({axes,outputs,temperatures,job:progress ? {...this.snapshot.job,progress} : this.snapshot.job});
    return changed;
  }
  /** Attempted motion invalidates remembered positions even when its delivery later becomes uncertain. */
  invalidate_motion(): void {
    const invalidate = (fields: Readonly<Record<string,Measurement>>): Record<string,Measurement> => Object.fromEntries(Object.entries(fields).map(([id,field])=>[id,field.validity === 'known' ? {...field,validity:'stale' as const} : field]));
    this.update({axes:invalidate(this.snapshot.axes),machine_state:'unknown'}); this.machine_axes = invalidate(this.machine_axes); this.homed = invalidate(this.homed);
    this.status_observed_at = undefined; this.length_mode = undefined; this.length_mode_at = undefined;
  }
  /** Parse only fields whose dialect and coordinate meaning are evidenced. */
  observe(line: string, kind: string, now_ms: number): boolean {
    if (line === '!!' || line === 'Entering Alarm/Halt state' || line.startsWith('ok Emergency Stop Requested') || /^ALARM:|^error:Alarm lock/.test(line)) {
      const alarms = [...this.snapshot.alarms,{code:'controller_alarm',message:'Controller reports alarm/halt'}].slice(-service_limits(this.config).max_errors);
      this.update({machine_state:'Alarm',alarms,timestamp:now_ms}); this.status_observed_at = now_ms; return true;
    }
    if (line === 'File selected' && kind !== 'job_select') { this.update({job:{state:'unknown'},timestamp:now_ms}); this.paused_by_service = false; return true; }
    if (kind === 'modal_state' && /^\[GC:[^\[\]]+\]$/.test(line)) {
      const modes = line.slice(4,-1).split(/[ \t]+/).filter(token=>token === 'G20' || token === 'G21');
      if (modes.length !== 1) return false; this.length_mode = modes[0] === 'G20' ? 'in' : 'mm'; this.length_mode_at = now_ms; return true;
    }
    if (line === 'Suspended') { this.update({job:{...this.snapshot.job,state:'suspended'},timestamp:now_ms}); this.paused_by_service = false; return true; }
    if (line === 'Done printing file' || line === 'Done printing file.') { this.update({job:{...this.snapshot.job,state:'complete'},timestamp:now_ms}); return true; }
    if (kind === 'status' && (this.config.profile.firmware_generation === 'v2' || /^<[^<>]+>$/.test(line))) {
      const payload = line.startsWith('<') && line.endsWith('>') ? line.slice(1,-1) : line;
      const fields = payload.split('|'); if (fields.length > service_limits(this.config).max_fields) return false; const state = fields[0];
      if (!state || !/^(Idle|Run|Hold|Home|Alarm|Sleep|Jog|Door|Check)(?::\d+)?$/.test(state)) return false;
      this.status_observed_at = now_ms;
      this.update({machine_state:state,timestamp:now_ms});
      // Separate machine/work positions are never silently collapsed. Legacy axes = work positions.
      for (const coordinate of ['WPos','MPos']) {
        const encoded = fields.filter(field => field.startsWith(`${coordinate}:`));
        if (encoded.length !== 1) continue;
        const values = encoded[0]?.slice(5).split(',') ?? [];
        const order = ['X','Y','Z','A','B','C'];
        const axes = coordinate === 'WPos' ? {...this.snapshot.axes} : {...this.machine_axes};
        for (const [id,letter] of Object.entries(this.config.profile.axis_map)) {
          const text = values[order.indexOf(letter)]; if (text === undefined) continue;
          const number = parse_decimal(text); if (number.ok) axes[id] = this.coordinate(number.value,id,letter,coordinate === 'MPos',now_ms);
        }
        if (coordinate === 'WPos') this.update({axes}); else this.machine_axes = axes;
      }
      return true;
    }
    if (kind === 'position') {
      const parsed = numeric_fields(line.replace(/^ok(?:[ \t]+|$)/,'')); if (!parsed.ok) return false;
      let found = false; const axes = {...this.snapshot.axes};
      for (const [id,letter] of Object.entries(this.config.profile.axis_map)) {
        const value = parsed.value.get(letter); if (value === undefined) continue;
        axes[id] = this.coordinate(value,id,letter,false,now_ms); found = true;
      }
      if (found) this.update({axes,timestamp:now_ms}); return found;
    }
    if (kind === 'temperature') {
      const fields = numeric_fields(line.replace(/^ok(?:[ \t]+|$)/,'')); if (!fields.ok) return false;
      const temperatures = {...this.snapshot.temperatures}; let found = false;
      for (const [id,value] of fields.value) {
        if (!/^[A-Za-z][A-Za-z0-9_]{0,31}$/.test(id) || Object.keys(temperatures).length >= service_limits(this.config).max_fields && !(id in temperatures)) continue;
        temperatures[id] = {value,unit:'celsius',observed_at:now_ms,validity:'known'}; found = true;
        const target = new RegExp(`(?:^|[ \\t])${id}:[ \\t]*[^/ \\t]+[ \\t]*/[ \\t]*([+\\-0-9.eE]+)(?=[ \\t]|$)`).exec(line);
        const parsed_target = target?.[1] === undefined ? undefined : parse_decimal(target[1]);
        if (parsed_target?.ok) this.temperature_targets[id] = {value:parsed_target.value,unit:'celsius',observed_at:now_ms,validity:'known'};
      }
      if (found) this.update({temperatures,timestamp:now_ms}); return found;
    }
    if (kind === 'job_progress') {
      const match = /^SD printing byte (\d+)\/(\d+)$/.exec(line);
      if (match) {
        const current_field = parse_decimal(match[1] ?? ''), total_field = parse_decimal(match[2] ?? '');
        if (!current_field.ok || !total_field.ok) return false;
        const current = current_field.value, total = total_field.value;
        if (!Number.isSafeInteger(current) || !Number.isSafeInteger(total) || current < 0 || total < current || total <= 0) return false;
        if (this.snapshot.job.state === 'selected' || this.snapshot.job.state === 'complete') { this.update({job:{state:'unknown'}}); this.paused_by_service = false; }
        this.job_total = {value:total,unit:'byte',observed_at:now_ms,validity:'known'};
        this.update({job:{...this.snapshot.job,state:this.snapshot.job.state === 'cancelling' ? 'cancelling' : this.paused_by_service?'paused':'running',progress:{value:current,unit:'byte',observed_at:now_ms,validity:'known'}},timestamp:now_ms}); return true;
      }
      if (line === 'Not SD printing' || line === 'Not currently playing') {
        // This cannot distinguish complete/paused/aborted without a matched local workflow.
        this.update({job:{...this.snapshot.job,state:this.snapshot.job.state === 'cancelling' ? 'unknown' : this.paused_by_service?'paused':'unknown'},timestamp:now_ms}); return true;
      }
    }
    if (kind === 'endstops' || kind === 'homing') {
      const parsed = numeric_fields(line); if (!parsed.ok) return false;
      let found = false;
      for (const [label,value] of parsed.value) {
        if (value !== 0 && value !== 1) continue;
        if (kind === 'homing') {
          for (const [id,letter] of Object.entries(this.config.profile.axis_map)) if (label === letter) { this.homed[id] = {value,unit:'boolean',observed_at:now_ms,validity:'known'}; found = true; }
        } else if (/^[XYZABC](?:_min|_max)?$/.test(label)) {
          if (Object.values(this.config.profile.axis_map).includes(label[0] ?? '')) { this.endstops[label] = {value,unit:'boolean',observed_at:now_ms,validity:'known'}; found = true; }
        }
      }
      return found;
    }
    return false;
  }
  /** XYZ reports follow modal length units; MPos ABC are raw actuator dimensions. */
  private coordinate(value: number, id: string, letter: string, machine: boolean, now_ms: number): Measurement {
    const unit = this.config.profile.units[id] ?? '';
    if (machine && /^[ABC]$/.test(letter)) return {value,unit,observed_at:now_ms,validity:'known'};
    // A running file can change G20/G21 between the independent modal and position reads.
    const is_moving = /^(Run|Hold|Home|Jog)(?::|$)/.test(this.snapshot.machine_state) || ['starting','running','resume_requested','cancelling'].includes(this.snapshot.job.state);
    if (is_moving || unit !== 'mm' || !this.length_mode || this.length_mode_at === undefined || now_ms-this.length_mode_at >= this.config.telemetry_policy.stale_after_ms) return {value,unit:'controller_length',observed_at:now_ms,validity:'unknown'};
    return {value:this.length_mode === 'in' ? value*25.4 : value,unit:'mm',observed_at:now_ms,validity:'known'};
  }
  /** Rich, dimensioned observations travel through canonical query completion JSON with observation times alongside the canonical categorical snapshot fields. */
  query_result(kind: string): JsonValue {
    const fields = (source: Readonly<Record<string,Measurement>>): JsonValue => Object.fromEntries(Object.entries(source).map(([id,value])=>[id,{...value}]));
    if (kind === 'modal_state') return {length_mode:this.length_mode ?? null,observed_at:this.length_mode_at ?? null};
    if (kind === 'status') return {machine_state:this.snapshot.machine_state,observed_at:this.status_observed_at ?? null,work:fields(this.snapshot.axes),machine:fields(this.machine_axes)};
    if (kind === 'position') return {coordinates:'work',axes:fields(this.snapshot.axes)};
    if (kind === 'temperature') return {current:fields(this.snapshot.temperatures),target:fields(this.temperature_targets)};
    if (kind === 'homing') return {axes:fields(this.homed)};
    if (kind === 'endstops') return {endstops:fields(this.endstops)};
    if (kind === 'job_progress') return {state:this.snapshot.job.state,path:this.snapshot.job.path ?? null,current:this.snapshot.job.progress ? {...this.snapshot.job.progress} : null,total:this.job_total ? {...this.job_total} : null};
    return null;
  }
}
