import type { JsonValue, MachineConfig, MachineSnapshot, Measurement } from '@smoothie-control/contracts';
import { unknown_interface_profile } from './interface_profile';
import { service_limits } from './config';
import { immutable } from './diagnostics';
import { effective_capabilities, machine_models } from './capabilities';
import { numeric_fields, parse_decimal } from './protocol/numeric_fields';
import type { FlatObservation } from './host_observation';
export interface LabelField { value: string | boolean; observed_at: number; validity: 'known' | 'stale' }
/** A second marker invalidates the entire pending M119 contact reading. */
export interface ProbeInputReply { seen: boolean; reading?: LabelField }
/** Field timestamps belong only to parsed observations, not transport receipts. */
export class TelemetryStore {
  snapshot: MachineSnapshot;
  own_jog_active = false;
  status_observed_at: number | undefined;
  private playback_idle_observed_at: number | undefined;
  paused_by_service = false;
  playback_revision = 0;
  private playback_freshness_origin: number | undefined;
  private playback_disputed = false;

  /** Bound an unconfirmed transition without extending the life of earlier observations. */
  await_playback(now_ms:number):void {
    this.playback_freshness_origin ??= now_ms;
  }

  /** Configuration transfer occupies the command channel for several seconds. */
  configuration_read_idle(): boolean {
    return this.snapshot.connection_state === 'connected' && this.snapshot.machine_state === 'Idle' &&
      this.status_observed_at !== undefined && this.playback_idle_observed_at !== undefined &&
      !this.playback_disputed && !this.alarm_active() && !this.paused_by_service &&
      ['unknown','complete'].includes(this.snapshot.job.state);
  }
  /** A status alarm and an asynchronous alarm both invalidate file controls. */
  alarm_active(): boolean {
    const { alarms, machine_state } = this.snapshot;
    return alarms.length > 0 || machine_state === 'Alarm' || machine_state.startsWith('Alarm:');
  }

  /** Uncertain playback is neither an idle machine nor a known target for file commands. */
  blocks_playback_action(kind: string): boolean {
    if (['job_select','job_start','job_resume'].includes(kind) && this.alarm_active()) return true;
    return this.playback_disputed && [
      'home','jog','probe_search','probe_cycle','move_absolute_xy','set_babystep','set_z_offset',
      'set_tool','set_work_offset','job_move','job_delete','job_select','job_start','job_pause','job_resume','job_cancel',
    ].includes(kind);
  }
  machine_axes: Record<string,Measurement> = {};
  homed: Record<string,Measurement> = {};
  endstops: Record<string,Measurement> = {};
  temperature_targets: Record<string,Measurement> = {};
  job_total: Measurement | undefined;
  /** Wave 6 numeric observations keyed by dotted name (override.feed, job.elapsed_s, fan.<id>.percent ...). */
  extras: Record<string,Measurement> = {};
  labels: Record<string,LabelField> = {};
  /** Keys last written by the host: transport loss must not expire them, only age. */
  host_keys = new Set<string>();
  length_mode: 'mm'|'in'|undefined;
  length_mode_at: number | undefined;
  constructor(private readonly config: MachineConfig, snapshot?: MachineSnapshot) {
    if (snapshot) {
      this.snapshot = structuredClone(snapshot);
      return;
    }
    const axes: Record<string,Measurement> = {};
    for (const [id] of Object.entries(config.profile.axis_map)) axes[id] = {value:null,unit:config.profile.units[id] ?? '',observed_at:0,validity:'unknown'};
    this.snapshot = {job_listing:{entries:[],complete:false},interface_profile:unknown_interface_profile(),session_id:0,connection_state:'disconnected',machine_state:'unknown',timestamp:0,capabilities:effective_capabilities(config.profile),axes,outputs:Object.fromEntries(machine_models(config.profile).outputs.map(output => [output.id,{value:null,unit:output.unit,observed_at:0,validity:'unknown' as const}])),temperatures:{},job:{state:'unknown'},alarms:[]};
    this.update({configured_axes:Object.fromEntries(Object.entries(config.profile.axis_map).map(([id,letter])=>[letter,id]))});
    if (config.profile.axis_limits) this.update({configured_axis_limits:structuredClone(config.profile.axis_limits)});
  }
  /** Detached snapshot state for atomic turn execution. */
  copy(): TelemetryStore { const next = new TelemetryStore(this.config, this.snapshot); next.status_observed_at = this.status_observed_at; next.own_jog_active = this.own_jog_active; next.playback_idle_observed_at = this.playback_idle_observed_at; next.paused_by_service = this.paused_by_service; next.playback_revision = this.playback_revision; next.playback_freshness_origin = this.playback_freshness_origin; next.playback_disputed = this.playback_disputed; next.machine_axes = structuredClone(this.machine_axes); next.homed = structuredClone(this.homed); next.endstops = structuredClone(this.endstops); next.temperature_targets = structuredClone(this.temperature_targets); next.length_mode = this.length_mode; next.length_mode_at = this.length_mode_at; next.job_total = this.job_total ? {...this.job_total} : undefined; next.extras = structuredClone(this.extras); next.labels = structuredClone(this.labels); next.host_keys = new Set(this.host_keys); return next; }
  /** Replace only explicitly changed fields in a new coherent snapshot. */
  update(patch: Partial<MachineSnapshot>): void { this.snapshot = {...this.snapshot,...patch}; }
  /** Disposal drops retained observations; immutable configuration lives with the service object. */
  release_observations(): void {
    this.machine_axes = {}; this.homed = {}; this.endstops = {}; this.temperature_targets = {}; this.job_total = undefined; this.extras = {}; this.labels = {}; this.host_keys = new Set();
    this.length_mode = undefined; this.length_mode_at = undefined; this.status_observed_at = undefined; this.playback_idle_observed_at = undefined; this.paused_by_service = false;
    this.playback_freshness_origin = undefined; this.playback_disputed = false;
    this.snapshot = {...this.snapshot,job_listing:{entries:[],complete:false},axes:{},status_work_axes:{},status_machine_axes:{},outputs:{},temperatures:{},job:{state:'unknown'},alarms:[]};
  }
  /** Export a detached immutable ownership tree rather than internal mutable maps. */
  export_snapshot(): MachineSnapshot {
    const homed: Record<string,'known_homed'|'known_unhomed'|'unknown'> = {};
    for (const id of Object.keys(this.config.profile.axis_map)) { const field = this.homed[id]; homed[id] = field?.validity !== 'known' ? 'unknown' : field.value === 1 ? 'known_homed' : 'known_unhomed'; }
    const endstops: Record<string,'triggered'|'open'|'unknown'> = {};
    for (const [id,field] of Object.entries(this.endstops)) endstops[id] = field.validity !== 'known' ? 'unknown' : field.value === 1 ? 'triggered' : 'open';
    const capabilities = {...this.snapshot.capabilities};
    if (this.playback_disputed) capabilities['job.playback_disputed'] = true;
    if (this.config.profile.capabilities['jog.extruder'] === true)
      capabilities['jog.extruder.idle'] = this.playback_idle_observed_at !== undefined;
    const {status_observed_at: _previous_status, ...snapshot} = this.snapshot;
    return immutable(structuredClone({...snapshot,capabilities,job:this.job_fields(),work_axes:this.snapshot.axes,machine_axes:this.machine_axes,homed,endstops,...(this.status_observed_at === undefined ? {} : {status_observed_at:this.status_observed_at}),...this.extra_fields()}));
  }
  /** Job extras appear only once observed; percent derives from the byte counters while both are fresh. */
  private job_fields(): MachineSnapshot['job'] {
    const job: {-readonly [K in keyof MachineSnapshot['job']]: MachineSnapshot['job'][K]} = {...this.snapshot.job};
    if (this.job_total) job.total = this.job_total;
    const progress = this.snapshot.job.progress;
    if (progress?.value != null && this.job_total?.value != null && this.job_total.value > 0 && progress.validity !== 'unknown' && this.job_total.validity !== 'unknown') {
      job.percent = {value:Math.min(100,Math.max(0,progress.value*100/this.job_total.value)),unit:'percent',observed_at:Math.min(progress.observed_at,this.job_total.observed_at),validity:progress.validity === 'known' && this.job_total.validity === 'known' ? 'known' : 'stale'};
    } else if (this.extras['job.percent']) job.percent = this.extras['job.percent'];
    for (const [field,key] of [['elapsed_s','job.elapsed_s'],['remaining_s','job.remaining_s'],['layer','job.layer'],['layer_count','job.layer_count']] as const) { const entry = this.extras[key]; if (entry) job[field] = entry; }
    return job;
  }
  /** Optional top-level fields exist only after an observation; stale enum labels fall back to unknown. */
  private extra_fields(): Record<string,unknown> {
    const out: Record<string,unknown> = {};
    const label = (key: string, fallback: string | null): string | boolean | null | undefined => { const entry = this.labels[key]; return entry === undefined ? undefined : entry.validity === 'known' ? entry.value : fallback; };
    const text = (key: string): string | undefined => { const entry = this.labels[key]; return entry?.validity === 'known' && typeof entry.value === 'string' ? entry.value : undefined; };
    if (Object.keys(this.temperature_targets).length) out.targets = this.temperature_targets;
    const overrides: Record<string,Measurement> = {};
    for (const target of ['feed','speed','flow']) { const entry = this.extras[`override.${target}`]; if (entry) overrides[target] = entry; }
    if (Object.keys(overrides).length) out.overrides = overrides;
    const spindle = this.extras['spindle.speed']; if (spindle) out.spindle = {speed:spindle};
    const laser = this.extras['laser.power']; if (laser) out.laser = {power:laser};
    if (this.extras.tool) out.tool = this.extras.tool;
    if (this.extras.work_offset) out.work_offset = this.extras.work_offset;
    for (const key of ['probe','door','coolant','light']) { const value = label(key,'unknown'); if (value !== undefined) out[key] = value; }
    const sd = label('sd_present',null); if (sd !== undefined) out.sd_present = sd;
    if (this.labels['power.state']) { const power: Record<string,unknown> = {state:label('power.state','unknown')}; for (const part of ['voltage','current']) if (this.extras[`power.${part}`]) power[part] = this.extras[`power.${part}`]; out.power = power; }
    if (this.labels['network.connected']) {
      const network: Record<string,unknown> = {connected:label('network.connected',null)};
      const ssid = text('network.ssid'); if (ssid !== undefined) network.ssid = ssid;
      const ip = text('network.ip'); if (ip !== undefined) network.ip = ip;
      if (this.extras['network.rssi']) network.rssi = this.extras['network.rssi'];
      out.network = network;
    }
    const fans: Record<string,unknown>[] = [];
    for (const key of Object.keys(this.extras)) { const match = /^fan\.(.+)\.percent$/.exec(key); if (!match?.[1]) continue; const fan: Record<string,unknown> = {id:match[1],percent:this.extras[key]}; const rpm = this.extras[`fan.${match[1]}.rpm`]; if (rpm) fan.rpm = rpm; fans.push(fan); }
    if (fans.length) out.fans = fans;
    return out;
  }
  /** Store one validated host observation; grouped keys replace their whole group. */
  apply_host(flat: FlatObservation, now_ms: number): void {
    for (const prefix of flat.replaced_prefixes) {
      for (const key of Object.keys(this.extras)) if (key.startsWith(prefix)) { delete this.extras[key]; this.host_keys.delete(key); }
      for (const key of Object.keys(this.labels)) if (key.startsWith(prefix)) { delete this.labels[key]; this.host_keys.delete(key); }
    }
    for (const entry of flat.numbers) { this.extras[entry.key] = {value:entry.value,unit:entry.unit,observed_at:now_ms,validity:'known'}; this.host_keys.add(entry.key); }
    for (const entry of flat.labels) { this.labels[entry.key] = {value:entry.value,observed_at:now_ms,validity:'known'}; this.host_keys.add(entry.key); }
    this.update({timestamp:Math.max(this.snapshot.timestamp,now_ms)});
  }
  private set_extra(key: string, value: number, unit: string, now_ms: number): void { this.extras[key] = {value,unit,observed_at:now_ms,validity:'known'}; this.host_keys.delete(key); }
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
    for (const [key,field] of Object.entries(this.extras)) {
      const expired = field.validity === 'known' && ((force && !this.host_keys.has(key)) || now_ms - field.observed_at >= this.config.telemetry_policy.stale_after_ms);
      if (expired) { this.extras[key] = {...field,validity:'stale'}; changed = true; }
    }
    for (const [key,field] of Object.entries(this.labels)) {
      const expired = field.validity === 'known' && ((force && !this.host_keys.has(key)) || now_ms - field.observed_at >= this.config.telemetry_policy.stale_after_ms);
      if (expired) { this.labels[key] = {...field,validity:'stale'}; changed = true; }
    }
    this.machine_axes = expire(this.machine_axes); this.homed = expire(this.homed); this.endstops = expire(this.endstops); this.temperature_targets = expire(this.temperature_targets);
    if (this.job_total?.validity === 'known' && (force || now_ms-this.job_total.observed_at >= this.config.telemetry_policy.stale_after_ms)) { this.job_total = {...this.job_total,validity:'stale'}; changed = true; }
    const axes = expire(this.snapshot.axes), outputs = expire(this.snapshot.outputs), temperatures = expire(this.snapshot.temperatures);
    let progress = this.snapshot.job.progress;
    if (progress?.validity === 'known' && (force || now_ms - progress.observed_at >= this.config.telemetry_policy.stale_after_ms)) { progress = {...progress,validity:'stale'}; changed = true; }
    if (force || this.playback_idle_observed_at !== undefined && now_ms - this.playback_idle_observed_at >= this.config.telemetry_policy.stale_after_ms) {
      if (this.playback_idle_observed_at !== undefined && (this.config.profile.capabilities['jog.extruder'] ||
          this.config.profile.capabilities['query.machine_config.manual_idle'])) changed = true;
      this.playback_idle_observed_at = undefined;
    }
    if (force || this.status_observed_at !== undefined && now_ms - this.status_observed_at >= this.config.telemetry_policy.stale_after_ms) {
      changed ||= this.snapshot.machine_state !== 'unknown' || Object.keys(this.snapshot.status_work_axes ?? {}).length > 0 || Object.keys(this.snapshot.status_machine_axes ?? {}).length > 0;
      this.update({machine_state:'unknown',status_work_axes:{},status_machine_axes:{}}); this.status_observed_at = undefined;
    }
    if (this.playback_freshness_origin !== undefined && (force || now_ms - this.playback_freshness_origin >= this.config.telemetry_policy.stale_after_ms)) {
      this.playback_freshness_origin = undefined;
      const {path: _path,...previous} = this.snapshot.job;
      this.playback_revision++;
      this.playback_disputed = true;
      this.paused_by_service = false;
      this.update({job:{...previous,state:'unknown'}});
      changed = true;
    }
    if (changed) this.update({axes,outputs,temperatures,job:progress ? {...this.snapshot.job,progress} : this.snapshot.job});
    return changed;
  }
  /** Attempted motion invalidates remembered positions even when its delivery later becomes uncertain. */
  invalidate_motion(own_jog = false): void {
    // Our own jog keeps the controller in a state that still accepts another jog: the next status poll corrects it (Idle when the motion ended, Alarm when it faulted).
    const keep_jog = own_jog && (this.snapshot.machine_state === 'Idle' || this.snapshot.machine_state === 'Jog') && !['running','starting','pause_requested','resume_requested','cancelling','suspended','paused'].includes(this.snapshot.job.state);
    const invalidate = (fields: Readonly<Record<string,Measurement>>): Record<string,Measurement> => Object.fromEntries(Object.entries(fields).map(([id,field])=>[id,field.validity === 'known' ? {...field,validity:'stale' as const} : field]));
    if (keep_jog) { this.own_jog_active = true; this.update({machine_state:'Jog'}); return; }
    this.own_jog_active = false;
    this.update({axes:invalidate(this.snapshot.axes),status_work_axes:{},status_machine_axes:{},machine_state:'unknown'}); this.machine_axes = invalidate(this.machine_axes); this.homed = invalidate(this.homed);
    this.status_observed_at = undefined; this.length_mode = undefined; this.length_mode_at = undefined;
  }
  /** Retire the previous observation before a new playback query or controller write. */
  clear_playback_idle_observation(): void { this.playback_idle_observed_at = undefined; }

  /** Discard provisional readings when the complete modal reply fails. */
  invalidate_modal_state(): void {
    this.length_mode = undefined;
    this.length_mode_at = undefined;
    delete this.extras.work_offset;
    this.host_keys.delete('work_offset');
  }

  /** Capture the active frame independently of the explicitly requested fixture. */
  origin_context(): string | undefined {
    const reading = this.extras.work_offset;
    if (!this.length_mode || reading?.validity !== 'known' || (reading.unit !== 'index' && reading.unit !== 'wcs')) return;
    const index = reading.value;
    if (index == null || !Number.isInteger(index) || index < 1 || index > 9) return;
    return this.length_mode + ':' + index;
  }

  /** Discard axis references and playback evidence on alarm. */
  private retire_alarm_evidence(): void {
    this.homed = {};
    this.playback_idle_observed_at = undefined;
    if (!this.snapshot.job.path && !this.paused_by_service) return;
    this.retire_playback();
    this.playback_disputed = true;
  }

  /** Retire the last run even when a replacement uses the same filename. */
  retire_playback(): void {
    this.playback_revision++;
    this.playback_freshness_origin = undefined;
    this.playback_disputed = false;
    this.paused_by_service = false;
    this.playback_idle_observed_at = undefined;
    this.job_total = undefined;
    for (const key of ['job.elapsed_s','job.remaining_s','job.percent','job.layer','job.layer_count']) {
      delete this.extras[key];
      this.host_keys.delete(key);
    }
    this.update({job:{state:'unknown'}});
  }

  /** Both Player replies carry byte counters. Only explicit pause evidence confirms M25. */
  private observe_bytes({position,size,paused,now_ms}: {position:string;size:string;paused:boolean;now_ms:number}): boolean {
    const current_field = parse_decimal(position), total_field = parse_decimal(size);
    if (!current_field.ok || !total_field.ok) return false;
    const current = current_field.value, total = total_field.value;
    if (!Number.isSafeInteger(current) || !Number.isSafeInteger(total) || current < 0 || total < current || total <= 0) return false;
    this.playback_idle_observed_at = undefined;
    const prior = this.snapshot.job;
    if (paused) {
      for (const key of ['job.elapsed_s','job.remaining_s','job.percent']) {
        delete this.extras[key];
        this.host_keys.delete(key);
      }
    }
    // A selected file with an open handle is reported as paused at zero bytes.
    if (prior.state === 'selected' && current === 0 && (this.job_total?.value == null || this.job_total.value === total)) {
      this.job_total = {value:total,unit:'byte',observed_at:now_ms,validity:'known'};
      this.update({timestamp:now_ms});
      return true;
    }
    const conflict = (prior.progress?.value != null && current < prior.progress.value) ||
      (this.job_total?.value != null && total !== this.job_total.value);
    if (conflict || prior.state === 'selected' || prior.state === 'complete') this.retire_playback();
    this.job_total = {value:total,unit:'byte',observed_at:now_ms,validity:'known'};
    const job = this.snapshot.job;
    let state = job.state;
    if (prior.state === 'cancelling') state = 'cancelling';
    else if (paused) state = 'paused';
    else if (!conflict && this.config.profile.firmware_generation !== 'v2' &&
        !this.config.profile.capabilities['query.job_time'] && state !== 'pause_requested') {
      state = this.paused_by_service ? 'paused' : 'running';
    }
    if (state === 'unknown') this.playback_disputed = true;
    if ((paused && state !== 'cancelling') || (!conflict && state === 'running' && this.config.profile.firmware_generation === 'v1' &&
        !this.config.profile.capabilities['query.job_time'])) {
      this.playback_freshness_origin = now_ms;
      this.playback_disputed = false;
    }
    const {path,...observations} = job;
    const retain_path = !paused || this.paused_by_service || prior.state === 'cancelling';
    this.update({job:{...observations,...(retain_path && path ? {path} : {}),state,
      progress:{value:current,unit:'byte',observed_at:now_ms,validity:'known'}},timestamp:now_ms});
    return true;
  }

  /** Parse only fields whose dialect and coordinate meaning are evidenced. */
  observe(line: string, kind: string, now_ms: number, probe_reply?: ProbeInputReply): boolean {
    if (line === '!!' || line === 'Entering Alarm/Halt state' || line.startsWith('ok Emergency Stop Requested') || /^ALARM:|^error:Alarm lock/.test(line)) {
      this.retire_alarm_evidence();
      const alarms = [...this.snapshot.alarms,{code:'controller_alarm',message:line}].slice(-service_limits(this.config).max_errors);
      this.update({machine_state:'Alarm',status_work_axes:{},status_machine_axes:{},alarms,timestamp:now_ms}); this.status_observed_at = now_ms; return true;
    }
    if (line === 'File selected' && kind !== 'job_select') { this.retire_playback(); this.playback_disputed = true; this.update({timestamp:now_ms}); return true; }
    if (kind === 'modal_state' && /^\[GC:[^\[\]]+\]$/.test(line)) {
      const tokens = line.slice(4,-1).split(/[ \t]+/);
      const modes = tokens.filter(token=>token === 'G20' || token === 'G21');
      if (modes.length !== 1) return false;
      this.length_mode = modes[0] === 'G20' ? 'in' : 'mm';
      this.length_mode_at = now_ms;
      const offsets = tokens.filter(token=>/^G(?:5[4-9]|59\.[1-3])$/.test(token));
      if (offsets.length === 1) this.set_extra('work_offset',(offsets[0]!.includes('.') ? 6+Number(offsets[0]!.slice(4)) : Number(offsets[0]!.slice(1))-53),'index',now_ms);
      else if (offsets.length > 1 || !this.host_keys.has('work_offset')) {
        delete this.extras.work_offset;
        this.host_keys.delete('work_offset');
      }
      return true;
    }
    if (line === 'Suspended') {
      this.playback_freshness_origin = now_ms;
      this.playback_idle_observed_at = undefined;
      this.update({job:{...this.snapshot.job,state:'suspended'},timestamp:now_ms});
      this.paused_by_service = false;
      for (const key of ['job.elapsed_s','job.remaining_s','job.percent']) {
        delete this.extras[key];
        this.host_keys.delete(key);
      }
      return true;
    }
    if (line === 'Done printing file' || line === 'Done printing file.') {
      // A nameless completion cannot identify a new selection or settle a competing abort.
      const job = this.snapshot.job;
      if (this.playback_disputed || job.state === 'selected' || job.state === 'cancelling') {
        this.retire_playback();
        this.playback_disputed = true;
        this.update({timestamp:now_ms});
      } else {
        this.playback_freshness_origin = undefined;
        this.paused_by_service = false;
        this.playback_idle_observed_at = undefined;
        this.update({job:{...job,state:'complete'},timestamp:now_ms});
      }
      return true;
    }
    if (kind === 'status' && (this.config.profile.firmware_generation === 'v2' || /^<[^<>]+>$/.test(line))) {
      const payload = line.startsWith('<') && line.endsWith('>') ? line.slice(1,-1) : line;
      const fields = payload.split('|'); if (fields.length > service_limits(this.config).max_fields) return false; const state = fields[0];
      if (!state || !/^(Idle|Run|Hold|Home|Alarm|Sleep|Jog|Door|Check)(?::\d+)?$/.test(state)) return false;
      if (state.split(':',1)[0] === 'Alarm') this.retire_alarm_evidence();
      this.status_observed_at = now_ms;
      const status_work_axes: Record<string,Measurement> = {};
      const status_machine_axes: Record<string,Measurement> = {};
      // Smoothieware reports Run for every move, jogs included: while our own jog is in flight and no file job runs, that Run is a Jog (screens keep accepting jogs); any other state ends it.
      const file_job_busy = ['running','starting','pause_requested','resume_requested','cancelling','suspended','paused'].includes(this.snapshot.job.state);
      const observed_state = state === 'Run' && this.own_jog_active && !file_job_busy ? 'Jog' : state;
      if (state !== 'Run') this.own_jog_active = false;
      this.update({machine_state:observed_state,timestamp:now_ms,status_work_axes,status_machine_axes,...(state.split(':',1)[0] !== 'Alarm' ? {alarms:[]} : {})});
      // Separate machine/work positions are never silently collapsed. Legacy axes = work positions.
      for (const coordinate of ['WPos','MPos']) {
        const encoded = fields.filter(field => field.startsWith(`${coordinate}:`));
        if (encoded.length !== 1) continue;
        const values = encoded[0]?.slice(5).split(',') ?? [];
        const order = ['X','Y','Z','A','B','C'];
        const axes = coordinate === 'WPos' ? {...this.snapshot.axes} : {...this.machine_axes};
        for (const [id,letter] of Object.entries(this.config.profile.axis_map)) {
          const text = values[order.indexOf(letter)]; if (text === undefined) continue;
          const number = parse_decimal(text);
          if (number.ok) {
            const observed = this.coordinate(number.value,id,letter,coordinate === 'MPos',now_ms);
            axes[id] = observed;
            const sample = coordinate === 'WPos' ? status_work_axes : status_machine_axes;
            sample[id] = observed;
          }
        }
        if (coordinate === 'WPos') this.update({axes}); else this.machine_axes = axes;
      }
      this.observe_status_extras(fields,now_ms);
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
    const paused_report = kind === 'job_time' && line.startsWith('SD print is paused at ');
    if (kind === 'job_progress' || paused_report) {
      const match = paused_report ? /^SD print is paused at (\d{1,20})\/(\d{1,20})$/.exec(line)
        : /^SD printing byte (\d+)\/(\d+)$/.exec(line);
      if (match) return this.observe_bytes({position:match[1]!,size:match[2]!,paused:paused_report,now_ms});
    }
    if ((kind === 'job_progress' && (line === 'Not SD printing' || line === 'Not currently playing')) ||
        (kind === 'job_time' && line === 'Not currently playing')) {
      // Player reports a paused file separately. A negative reply cannot establish Pause.
      // Only a progress query can provide the existing idle interlock observation.
      const {state,path,reported_name,progress} = this.snapshot.job;
      if (state === 'selected' && this.config.profile.firmware_generation === 'v2') {
        this.retire_playback();
        this.playback_disputed = true;
        this.update({timestamp:now_ms});
        return true;
      }
      const disputed_pause = this.paused_by_service || state === 'paused' || state === 'pause_requested';
      if (state !== 'selected' && state !== 'complete' &&
          (state !== 'unknown' || path || reported_name || progress || this.job_total || this.extras['job.elapsed_s'] || disputed_pause)) this.retire_playback();
      if (disputed_pause) this.playback_disputed = true;
      else if (kind === 'job_progress') this.playback_disputed = false;
      if (kind === 'job_progress' && state !== 'selected' && !disputed_pause) this.playback_idle_observed_at = now_ms;
      if (state === 'selected') this.playback_idle_observed_at = undefined;
      this.update({timestamp:now_ms});
      return true;
    }
    if (kind === 'job_time') {
      // Player::progress_command: "file: <name>, <n> % complete, elapsed time: hh:mm:ss[, est time: hh:mm:ss]"
      const match = /^file: ([\x20-\x7e]{0,255}),  *(\d{1,3})(?:[.]0)? % complete, elapsed time: (\d{2,6}):(\d{2}):(\d{2})(?:, est time: (\d{2,6}):(\d{2}):(\d{2}))?$/.exec(line);
      if (match) {
        const seconds = (h: string|undefined, m: string|undefined, s: string|undefined): number | undefined => { const hh = Number(h), mm = Number(m), ss = Number(s); return mm < 60 && ss < 60 ? hh*3600+mm*60+ss : undefined; };
        const elapsed = seconds(match[3],match[4],match[5]), remaining = match[6] === undefined ? undefined : seconds(match[6],match[7],match[8]), percent = Number(match[2]);
        if (elapsed === undefined || percent > 100 || match[6] !== undefined && remaining === undefined) return false;
        // Byte reports also describe paused files. Use named timing when available.
        const job = this.snapshot.job;
        if ((this.config.profile.firmware_generation === 'v2' || this.config.profile.capabilities['query.job_time'] === true) && match[1] && job.state !== 'cancelling') {
          // A reversed timer can mean a restart or an out-of-order report.
          // Neither proves that the previous selection still belongs to this run.
          const prior = job.path ?? job.reported_name;
          const previous_elapsed = this.extras['job.elapsed_s']?.value;
          const reversed = prior === match[1] && previous_elapsed != null && elapsed < previous_elapsed;
          const changed = job.state === 'complete' || (prior !== undefined && prior !== match[1]) || reversed;
          if (changed) this.retire_playback();
          this.playback_disputed = reversed;
          if (!reversed && (changed || job.state !== 'pause_requested')) this.playback_freshness_origin = now_ms;
          // A timing name is display evidence only, never a selected controller path.
          const pending = !changed && job.state === 'pause_requested';
          this.update({job:{...(changed ? {} : job),state:reversed ? 'unknown' : pending ? 'pause_requested' : 'running',reported_name:match[1]}});
          if (!pending) this.paused_by_service = false;
          this.playback_idle_observed_at = undefined;
        }
        this.set_extra('job.elapsed_s',elapsed,'second',now_ms); this.set_extra('job.percent',percent,'percent',now_ms);
        if (remaining === undefined) {
          delete this.extras['job.remaining_s'];
          this.host_keys.delete('job.remaining_s');
        } else this.set_extra('job.remaining_s',remaining,'second',now_ms);
        this.update({timestamp:now_ms}); return true;
      }
      if (line === 'File size is unknown') {
        for (const key of ['job.elapsed_s','job.remaining_s','job.percent']) {
          delete this.extras[key];
          this.host_keys.delete(key);
        }
        return true;
      }
    }
    if (kind === 'homing' && this.alarm_active()) return false;
    if (kind === 'endstops' || kind === 'homing') {
      const parsed = numeric_fields(line);
      let found = false;
      if (kind === 'endstops') {
        const v2 = this.config.profile.firmware_generation === 'v2';
        const marker = v2 ? '(Probe)' : 'Probe:';
        if (line.includes(marker)) {
          const pattern = v2 ? /(?:^|[ \t])\(Probe\)P[A-K](?:[0-9]|1[0-5])[o!^v]*:([01])(?:\s|$)/
                             : /(?:^|[ \t])Probe:\s*([01])(?:\s|$)/;
          const state = pattern.exec(line)?.[1];
          this.host_keys.delete('probe');
          const repeated = probe_reply?.seen;
          if (probe_reply) {
            probe_reply.seen = true;
            delete probe_reply.reading;
          }
          if (parsed.ok && !repeated && state !== undefined && line.indexOf(marker) === line.lastIndexOf(marker)) {
            const contact: LabelField = {value:state === '1' ? 'triggered' : 'open',observed_at:now_ms,validity:'known'};
            if (probe_reply) {
              if (this.labels.probe?.value !== contact.value) delete this.labels.probe;
              probe_reply.reading = contact;
            } else this.labels.probe = contact;
            found = true;
          } else delete this.labels.probe;
        }
      }
      if (!parsed.ok) return false;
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
  /** Status-line extras: F: feed override percent, L: laser power percent, S: spindle rpm when no laser (Kernel.cpp:240-300). */
  private observe_status_extras(fields: readonly string[], now_ms: number): void {
    const single = (prefix: string): string | undefined => { const found = fields.filter(field => field.startsWith(prefix)); return found.length === 1 ? found[0]?.slice(prefix.length) : undefined; };
    for (const key of ['override.feed', 'laser.power', 'spindle.speed']) {
      if (!this.host_keys.has(key)) delete this.extras[key];
    }
    const feed = single('F:')?.split(',');
    if (feed && (feed.length === 2 || feed.length === 3) && feed.slice(0,-1).every(part => parse_decimal(part).ok)) {
      const override = parse_decimal(feed[feed.length-1] ?? '');
      if (override.ok && override.value >= 0 && override.value <= 10000) this.set_extra('override.feed',override.value,'percent',now_ms);
    }
    const laser_mode = this.snapshot.interface_profile?.laser || fields.some(field => field.startsWith('L:'));
    const sample = single(laser_mode ? 'L:' : 'S:');
    if (sample === undefined) return;
    const value = parse_decimal(sample);
    if (!value.ok || value.value < 0) return;
    if (laser_mode && value.value <= 100) this.set_extra('laser.power',value.value,'percent',now_ms);
    if (!laser_mode && value.value <= 1000000) this.set_extra('spindle.speed',value.value,'rpm',now_ms);
  }
  /** XYZ reports follow modal length units; MPos ABC are raw actuator dimensions. */
  private coordinate(value: number, id: string, letter: string, machine: boolean, now_ms: number): Measurement {
    const unit = this.config.profile.units[id] ?? '';
    if (machine && /^[ABC]$/.test(letter)) return {value,unit,observed_at:now_ms,validity:'known'};
    // A running file can change G20/G21 between the independent modal and position reads.
    const is_moving = /^(Run|Hold|Home)(?::|$)/.test(this.snapshot.machine_state) || ['starting','running','resume_requested','cancelling'].includes(this.snapshot.job.state);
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
    if (kind === 'job_time') return {elapsed_s:this.extras['job.elapsed_s'] ? {...this.extras['job.elapsed_s']} : null,remaining_s:this.extras['job.remaining_s'] ? {...this.extras['job.remaining_s']} : null,percent:this.extras['job.percent'] ? {...this.extras['job.percent']} : null};
    if (kind === 'job_progress') return {state:this.snapshot.job.state,idle_observed_at:(this.snapshot.job.state === 'complete' || (this.snapshot.job.state === 'unknown' && this.snapshot.job.path === undefined)) ? this.playback_idle_observed_at ?? null : null,path:this.snapshot.job.path ?? null,current:this.snapshot.job.progress ? {...this.snapshot.job.progress} : null,total:this.job_total ? {...this.job_total} : null};
    return null;
  }
}
