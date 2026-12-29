import type { DeliveryState, JsonValue, MachineConfig, MachineEffect, MachineEvent, MachineRequest, MachineService, RequestKey, Result, ScError } from '@smoothie-control/contracts';
import { failure, machine_error } from './diagnostics';
import { command_transport, service_limits, validate_config } from './config';
import { machine_models, effective_capabilities, filament_ready } from './capabilities';
import { ConnectionState } from './connection_state';
import { CommandArbiter, type PendingOperation } from './command_arbiter';
import { authorize, valid_key, validate_request } from './request_policy';
import { write_receipt } from './delivery_state';
import { PollingScheduler } from './polling_scheduler';
import { TelemetryStore } from './telemetry_store';
import { LineDecoder } from './protocol/line_decoder';
import { ResponseAssembler } from './protocol/response_assembler';
import { serialize } from './protocol/gcode_serializer';
import { resolve_profile } from './protocol/profile_registry';
import { board_path } from './board_paths';
import { parse_interface_profile, unknown_interface_profile } from './interface_profile';
import { flatten_observation } from './host_observation';

/** Correlation compares values, never object identities across platform callbacks. */
function same_key(a: RequestKey | undefined, b: RequestKey): boolean { return a !== undefined && a.session_id === b.session_id && a.request_id === b.request_id; }
/** Stable bounded terminal bookkeeping; active keys are checked separately. */
function key_id(key: RequestKey): string { return `${key.session_id}:${key.request_id}`; }

/** Portable synchronous state machine. Platform owns transports and executes returned effects FIFO. */
class PortableMachineService implements MachineService {
  private disposed = false;
  private dispatching = false;
  private now_ms = 0;
  private connection: ConnectionState;
  private arbiter: CommandArbiter;
  private telemetry: TelemetryStore;
  private decoder: LineDecoder;
  private polling: PollingScheduler;
  private terminal: Set<string>;
  private opening: MachineRequest | undefined;
  private closing: MachineRequest | undefined;
  private transition_started = 0;
  private last_receive_at = 0;
  private effects: MachineEffect[] = [];
  private dirty = false;
  private snapshot_emitted = false;
  private initial_greeting = false;
  private greeting_ack_pending = false;
  private reported_firmware_version: string | null = null;

  /** A turn starts from detached state. Only a fresh service needs the profile defaults. */
  constructor(private readonly config: MachineConfig, previous?: PortableMachineService) {
    this.connection = previous ? previous.connection.copy() : new ConnectionState();
    this.arbiter = previous ? previous.arbiter.copy() : new CommandArbiter(config.limits.max_queue_depth);
    this.telemetry = previous ? previous.telemetry.copy() : new TelemetryStore(config);
    this.decoder = previous ? previous.decoder.copy() : new LineDecoder(config.limits.max_receive_bytes,service_limits(config).max_line);
    this.polling = previous ? previous.polling.copy() : new PollingScheduler();
    this.terminal = new Set(previous?.terminal);
    if (!previous) return;
    this.snapshot_emitted = previous.snapshot_emitted;
    this.now_ms = previous.now_ms;
    this.opening = previous.opening ? structuredClone(previous.opening) : undefined;
    this.closing = previous.closing ? structuredClone(previous.closing) : undefined;
    this.transition_started = previous.transition_started;
    this.last_receive_at = previous.last_receive_at;
    this.initial_greeting = previous.initial_greeting;
    this.greeting_ack_pending = previous.greeting_ack_pending;
    this.reported_firmware_version = previous.reported_firmware_version;
  }

  /** Commit only a successful detached turn; allocation and authority exceptions leave live state untouched. */
  dispatch(event: MachineEvent): Result<readonly MachineEffect[]> {
    if (this.dispatching) return failure('reentrant_dispatch','Machine dispatch cannot be reentered');
    if (this.disposed) return failure('disposed','Machine service is disposed');
    this.dispatching = true;
    try {
      const candidate = new PortableMachineService(this.config, this);
      const result = candidate.dispatch_impl(event);
      if (result.ok) { this.snapshot_emitted = candidate.snapshot_emitted; this.now_ms = candidate.now_ms; this.connection = candidate.connection; this.arbiter = candidate.arbiter; this.telemetry = candidate.telemetry; this.decoder = candidate.decoder; this.polling = candidate.polling; this.terminal = candidate.terminal; this.opening = candidate.opening; this.closing = candidate.closing; this.transition_started = candidate.transition_started; this.last_receive_at = candidate.last_receive_at; }
      if (result.ok) { this.initial_greeting = candidate.initial_greeting; this.greeting_ack_pending = candidate.greeting_ack_pending; }
      if (result.ok) this.reported_firmware_version = candidate.reported_firmware_version;
      return result;
    } catch { return failure('resource_exhausted','Unable to commit bounded machine turn'); }
    finally { this.dispatching = false; }
  }

  /** Validate time/key before state changes. All operation failures use terminal effects. */
  private dispatch_impl(event: MachineEvent): Result<readonly MachineEffect[]> {
    if (this.disposed) return failure('disposed','Machine service is disposed');
    if (!Number.isSafeInteger(event.now_ms) || event.now_ms < this.now_ms) return failure('invalid_time','Events require nondecreasing safe monotonic milliseconds');
    if ('key' in event && !valid_key(event.key)) return failure('invalid_request_key','Malformed async correlation key');
    if (event.kind === 'request' && !valid_key(event.request.key)) return failure('invalid_request_key','Malformed host request key');
    // Retired callbacks must not advance another owner's queue, decoder or clock.
    if ((event.kind === 'transport_data' || event.kind === 'transport_response' || event.kind === 'transport_error') && !this.current_data_key(event.key)) return this.retired_callback(event.key);
    if (event.kind === 'transport_opened' && (!same_key(this.connection.key,event.key) || !this.opening)) return this.retired_callback(event.key);
    if (event.kind === 'transport_closed' && !same_key(this.connection.key,event.key)) return this.retired_callback(event.key);
    if (event.kind === 'transport_write_completed' && !same_key(this.arbiter.active?.wire_key,event.key)) return this.retired_callback(event.key);
    if (event.kind === 'transport_data' && event.bytes.length > this.config.limits.max_receive_bytes || event.kind === 'transport_response' && event.response.body.length > this.config.limits.max_receive_bytes) {
      // Oversized data is a session failure, with explicit operation results, not a failed atomic dispatch.
      this.effects = []; this.now_ms = event.now_ms;
      this.fault(machine_error('receive_overflow','Adapter delivered an oversized receive body'));
      return this.finish_dispatch();
    }
    this.effects = []; this.dirty = !this.snapshot_emitted; this.now_ms = event.now_ms;
    switch (event.kind) {
      case 'request': { const bounded = validate_request(event.request); if (!bounded.ok) this.complete(event.request,bounded,'not_sent'); else this.request(structuredClone(event.request)); break; }
      case 'cancel_request': this.cancel(event.key); break;
      case 'transport_opened':
        if (!same_key(this.connection.key,event.key) || !this.opening) break;
        this.initial_greeting = this.config.profile.firmware_generation === 'v2' && command_transport(this.config.profile).kind === 'serial'; this.greeting_ack_pending = false;
        this.telemetry.update({connection_state:'connected',machine_state:'unknown',session_id:this.connection.session_id}); this.dirty = true;
        this.complete(this.opening,{ok:true,value:{connected:true,firmware_generation:this.config.profile.firmware_generation}},'not_sent');
        this.opening = undefined; this.polling.reset(this.now_ms);
        if (this.config.profile.capabilities['query.machine_config'] === true &&
            !this.config.profile.capabilities['query.machine_config.manual_idle']) {
          const encoded = serialize(this.config,{kind:'query',query_kind:'machine_config'},this.telemetry.export_snapshot());
          if (encoded.ok) this.arbiter.enqueue(this.operation(undefined,encoded.value));
        }
        break;
      case 'transport_data':
        if (this.current_data_key(event.key)) this.receive(event.bytes); break;
      case 'transport_response':
        if (!this.current_data_key(event.key)) break;
        if (command_transport(this.config.profile).kind !== 'websocket') {
          this.fault(machine_error('unsupported_transport','HTTP responses cannot acknowledge command-stream operations')); break;
        }
        if (event.response.status !== 0 && event.response.status !== 101 && event.response.status !== 200) {
          this.fault(machine_error('command_rejected','WebSocket response metadata reports a failed channel')); break;
        }
        this.receive(event.response.body); break;
      case 'transport_write_completed': this.receipt(event.key,event.accepted_bytes,event.delivery_state); break;
      case 'transport_closed':
        if (!same_key(this.connection.key,event.key)) break;
        this.terminate_all(machine_error('not_connected','Transport closed; delivered command outcome may be unknown'));
        this.telemetry.update({job_listing:{entries:[],complete:false},interface_profile:unknown_interface_profile(),connection_state:'disconnected',machine_state:'unknown',job:this.telemetry.snapshot.job.progress ? {state:'unknown',progress:this.telemetry.snapshot.job.progress} : {state:'unknown'}});
        this.telemetry.paused_by_service = false; this.telemetry.stale(this.now_ms,true); this.decoder.clear(); this.dirty = true;
        if (this.closing) this.complete(this.closing,{ok:true,value:{disconnected:true}},'not_sent');
        this.closing = undefined; this.connection.key = undefined; break;
      case 'transport_error':
        if (this.current_data_key(event.key)) this.transport_failure(event.key,event.delivery_state); break;
      case 'host_observation': {
        const flat = flatten_observation(event.observation);
        if (!flat.ok) { this.effects.push({kind:'diagnostic',error:flat.error}); break; }
        this.telemetry.apply_host(flat.value,this.now_ms); this.dirty = true; break;
      }
      case 'tick': this.tick(); break;
      case 'shutdown':
        this.terminate_all(machine_error('canceled','Service shutdown retires pending work'));
        if (this.closing) this.complete(this.closing,failure('canceled','Shutdown retired disconnect request'),'not_sent');
        this.closing = undefined;
        if (this.connection.key) this.effects.push({kind:'close_transport',key:this.connection.key});
        this.telemetry.update({job_listing:{entries:[],complete:false},interface_profile:unknown_interface_profile(),connection_state:'closing',machine_state:'unknown'}); this.telemetry.stale(this.now_ms,true); this.dirty = true;
        break;
    }
    this.drain(); this.pump();
    return this.finish_dispatch();
  }

  /** One bounded redacted diagnostic; no queue, parser, snapshot or clock advancement. */
  private retired_callback(key: RequestKey): Result<readonly MachineEffect[]> {
    const error: ScError = {...machine_error('stale_callback','Retired transport callback ignored'),details:{profile_id:this.config.profile.id,session_id:key.session_id,request_id:key.request_id,parser_stage:'retired_callback'}};
    return {ok:true,value:[{kind:'diagnostic',error}]};
  }

  /** Disposal is local only. Dispatch shutdown and drain adapter effects before calling. */
  dispose(): void {
    if (this.disposed) return;
    this.disposed = true; this.arbiter.queue.length = 0; this.arbiter.active = undefined;
    this.connection.key = undefined; this.telemetry.stale(this.now_ms,true);
    this.decoder.clear(); this.terminal.clear(); this.opening = undefined; this.closing = undefined; this.effects = []; this.telemetry.release_observations();
  }

  /** One coherent snapshot per dispatch, after all terminal results. */
  private finish_dispatch(): Result<readonly MachineEffect[]> {
    if (this.dirty) {
      this.snapshot_emitted = true;
      const snapshot = this.telemetry.export_snapshot();
      const verified_build = snapshot.connection_state === 'connected' &&
        this.reported_firmware_version !== null && this.reported_firmware_version === this.config.profile.firmware_version;
      const capabilities = {...snapshot.capabilities,move_absolute_xy:snapshot.capabilities.move_absolute_xy === true && verified_build};
      if (this.config.profile.capabilities['query.machine_config.manual_idle']) {
        Object.assign(capabilities, {'query.machine_config.manual_idle':snapshot.capabilities['query.machine_config'] === true,
          'query.machine_config': snapshot.capabilities['query.machine_config'] === true &&
          !!this.reported_firmware_version && this.telemetry.configuration_read_idle()});
      }
      if (this.config.profile.capabilities['jog.extruder'] === true) {
        Object.assign(capabilities, {
          'jog.extruder.verified': verified_build,
          'jog.extruder.ready': verified_build && filament_ready(this.config.profile, snapshot),
        });
      }
      if (this.config.profile.capabilities['jog.rotary'] === true) {
        Object.assign(capabilities, {'jog.rotary': snapshot.capabilities['jog.rotary'] === true && verified_build});
      }
      this.effects.push({kind:'snapshot_changed',snapshot:{...snapshot,capabilities}});
    }
    if (this.effects.length > service_limits(this.config).max_effects) return failure('resource_exhausted','Machine effect turn exceeds reserved capacity');
    return {ok:true,value:this.effects};
  }

  /** Emit one terminal callback per admitted parent; polling has no invented host owner. */
  private complete(request: MachineRequest, result: Result<JsonValue>, delivery: DeliveryState, meaning?: string): void {
    const id = key_id(request.key); if (this.terminal.has(id)) return;
    this.terminal.add(id);
    if (this.terminal.size > this.config.limits.max_queue_depth * 16) { const oldest = this.terminal.values().next().value; if (oldest !== undefined) this.terminal.delete(oldest); }
    this.effects.push(meaning === undefined ? {kind:'request_completed',key:request.key,result,delivery_state:delivery} : {kind:'request_completed',key:request.key,result,delivery_state:delivery,acknowledged_meaning:meaning});
  }

  /** Admission checks authority before either control or machine command effects. */
  private request(request: MachineRequest): void {
    if (this.terminal.has(key_id(request.key)) || same_key(this.connection.key,request.key) || same_key(this.opening?.key,request.key) || same_key(this.closing?.key,request.key) || [this.arbiter.active,...this.arbiter.queue].some(operation => same_key(operation?.parent?.key,request.key) || same_key(operation?.wire_key,request.key))) {
      this.effects.push({kind:'diagnostic',error:machine_error('duplicate_request','Duplicate outstanding or terminal request key dropped')}); return;
    }
    const authority = authorize(this.config,request,this.now_ms);
    if (!authority.ok) { this.complete(request,authority,'not_sent'); return; }
    const intent = request.intent;
    if (intent.kind === 'query' && (intent.query_kind === 'profile' || intent.query_kind === 'capabilities')) {
      const models = machine_models(this.config.profile);
      this.complete(request,{ok:true,value:{profile_id:this.config.profile.id,firmware_generation:this.config.profile.firmware_generation,firmware_version:this.config.profile.firmware_version ?? null,reported_firmware_version:this.telemetry.snapshot.connection_state === 'connected' ? this.reported_firmware_version : null,configured_capabilities:{...this.config.profile.capabilities},protocol_capabilities:{...effective_capabilities(this.config.profile)},axes:models.axes.map(axis=>({...axis})),outputs:models.outputs.map(output=>({...output})),authorization:'per_request_host_port',observed_restrictions:this.telemetry.snapshot.machine_state}},'not_sent'); return;
    }
    if (intent.kind === 'connect') {
      if (this.telemetry.snapshot.connection_state !== 'disconnected' && this.telemetry.snapshot.connection_state !== 'error') { this.complete(request,failure('busy','Connection already active or transitioning'),'not_sent'); return; }
      const profile = resolve_profile(this.config.profile); if (!profile.ok) { this.complete(request,profile,'not_sent'); return; }
      if (this.connection.key) { this.complete(request,failure('busy','Wait for old transport closure before reconnect'),'not_sent'); return; }
      // Reserve the parent before collision recovery allocates a channel identifier.
      this.opening = request;
      let key = this.connection.begin(); if (key && (same_key(key,request.key) || this.terminal.has(key_id(key)))) { key = this.allocate_wire_key(); this.connection.key = key; } if (!key) { this.opening = undefined; this.connection.key = undefined; this.complete(request,failure('resource_exhausted','Connection session identifiers exhausted'),'not_sent'); return; }
      this.reported_firmware_version = null;
      this.decoder.clear(); this.telemetry.retire_playback(); this.telemetry.update({job_listing:{entries:[],complete:false}}); this.transition_started = this.now_ms;
      this.telemetry.update({session_id:key.session_id,connection_state:'connecting',machine_state:'unknown'}); this.dirty = true;
      this.effects.push({kind:'open_transport',key,config:command_transport(this.config.profile)}); return;
    }
    if (intent.kind === 'disconnect') {
      if (this.closing) { this.complete(request,failure('busy','Disconnect already pending'),'not_sent'); return; }
      this.terminate_all(machine_error('not_connected','Explicit disconnect retired pending operations'));
      if (!this.connection.key) { this.complete(request,{ok:true,value:{disconnected:true}},'not_sent'); return; }
      this.closing = request; this.transition_started = this.now_ms;
      this.telemetry.update({job_listing:{entries:[],complete:false},interface_profile:unknown_interface_profile(),connection_state:'closing',machine_state:'unknown'}); this.telemetry.stale(this.now_ms,true); this.dirty = true;
      this.effects.push({kind:'close_transport',key:this.connection.key}); return;
    }
    if (this.telemetry.snapshot.connection_state !== 'connected') { this.complete(request,failure('not_connected','No live command channel'),'not_sent'); return; }
    if (intent.kind === 'query' && intent.query_kind === 'machine_config' && this.arbiter.has_query('machine_config')) { this.complete(request,failure('busy','Configuration discovery already owns a response'),'not_sent'); return; }
    if (intent.kind === 'query' && intent.query_kind === 'status' && this.arbiter.has_query('status')) {
      this.complete(request,{ok:true,value:{already_pending:true}},'not_sent'); return;
    }
    this.dirty = this.telemetry.stale(this.now_ms) || this.dirty; // stale Idle must not authorize a jog
    if (this.telemetry.blocks_playback_action(intent.kind)) {
      this.complete(request,failure('busy','Refresh file playback before changing the job or machine position'),'not_sent');
      return;
    }
    if (intent.kind === 'refresh_status') {
      const queries = this.query_kinds();
      if (!queries.length) { this.complete(request,failure('unsupported_operation','No configured read-only telemetry queries'),'not_sent'); return; }
      const commands = [];
      for (const query_kind of queries.slice(0,service_limits(this.config).max_commands)) {
        const encoded = serialize(this.config,{kind:'query',query_kind},this.telemetry.export_snapshot());
        if (encoded.ok && commands.length+encoded.value.length <= service_limits(this.config).max_commands) commands.push(...encoded.value);
      }
      if (!commands.length) { this.complete(request,failure('out_of_range','No complete query fits the command budget'),'not_sent'); return; }
      const operation = this.operation(request,commands);
      if (!this.arbiter.enqueue(operation)) this.complete(request,failure('queue_full','Machine operation queue is full'),'not_sent');
      return;
    }
    const encoded = serialize(this.config,intent,this.telemetry.export_snapshot(),this.reported_firmware_version);
    if (!encoded.ok) { this.complete(request,encoded,'not_sent'); return; }
    if (intent.kind === 'job_list') { this.telemetry.update({job_listing:{entries:[],complete:false}}); this.dirty = true; }
    if (intent.kind === 'stop') {
      if (this.config.profile.firmware_generation === 'v2' && this.arbiter.active) {
        const active = this.arbiter.active; this.finish_operation(failure(active.wire_key?'outcome_unknown':'canceled','Operation preempted by evidenced V2 control-X halt'),active.delivery); this.decoder.clear();
      }
      if (this.arbiter.active) this.arbiter.active.preempted = true;
      for (const operation of this.arbiter.queue.splice(0)) if (operation.parent) this.complete(operation.parent,failure('canceled','Unsent operation preempted by software stop'),'not_sent');
    }
    const selected_path = this.telemetry.snapshot.job.path;
    const queued_request = (intent.kind === 'job_start' || intent.kind === 'job_cancel') && intent.path === undefined && selected_path !== undefined
      ? {...request,intent:{...intent,path:selected_path}}
      : request;
    const pending = this.operation(queued_request,encoded.value);
    if (intent.kind === 'set_work_offset' && intent.zero_axes?.length) {
      const context = this.telemetry.origin_context();
      if (!context) {
        this.complete(request,failure('invalid_state','Check units and active work system before zeroing'),'not_sent');
        return;
      }
      pending.origin_context = context;
    }
    if (intent.kind === 'job_pause' || intent.kind === 'job_resume' || intent.kind === 'job_start' || intent.kind === 'job_cancel')
      pending.playback_revision = this.telemetry.playback_revision;
    const playback_path = selected_path ?? this.telemetry.snapshot.job.reported_name;
    if ((intent.kind === 'job_pause' || intent.kind === 'job_resume') && playback_path !== undefined) pending.playback_path = playback_path;
    if (!this.arbiter.enqueue(pending,intent.kind === 'stop')) this.complete(request,failure('queue_full','Machine operation queue is full'),'not_sent');
  }

  /** Compound requests cover six telemetry classes plus two modal observation dependencies. */
  private operation(parent: MachineRequest | undefined, commands: PendingOperation['commands']): PendingOperation {
    return {parent,commands,index:0,enqueued_at:this.now_ms,wire_key:undefined,delivery:'not_sent',submitted_at:0,receipt_received:false,accepted_commands:0,cancelled:false,preempted:false,outcomes:{},response:new ResponseAssembler(commands[0]?.response_kind ?? '',service_limits(this.config).max_response,service_limits(this.config).max_entries)};
  }

  /** Revalidate authority and state immediately before every mutating handoff. */
  private pump(): void {
    if (this.telemetry.snapshot.connection_state !== 'connected' || this.decoder.buffered() || this.greeting_ack_pending) return;
    const operation = this.arbiter.take(); if (!operation || operation.wire_key) return;
    const command = operation.commands[operation.index];
    if (!command) { this.finish_operation(failure('unsupported_operation','Empty operation rejected'),'not_sent'); return; }
    let wire_text = command.text;
    if (command.response_kind === 'machine_config' && this.config.profile.capabilities['query.machine_config.manual_idle']) {
      this.dirty = this.telemetry.stale(this.now_ms) || this.dirty;
      if (!operation.parent || !this.reported_firmware_version || !this.telemetry.configuration_read_idle()) {
        this.finish_operation(failure('busy','Verify firmware and idle playback before reading configuration'),'not_sent');
        return;
      }
    }
    if (command.mutating && operation.parent) {
      const authority = authorize(this.config,operation.parent,this.now_ms);
      if (!authority.ok) { this.finish_operation(authority,'not_sent'); return; }
      this.dirty = this.telemetry.stale(this.now_ms) || this.dirty;
      const job = this.telemetry.snapshot.job;
      const kind = operation.parent.intent.kind;
      if (operation.origin_context !== undefined && operation.origin_context !== this.telemetry.origin_context()) {
        this.finish_operation(failure('selection_changed','Units or work system changed before zeroing'),'not_sent');
        return;
      }
      if ((operation.playback_revision !== undefined && operation.playback_revision !== this.telemetry.playback_revision) ||
          ((kind === 'job_pause' || kind === 'job_resume') && operation.playback_path !== (job.path ?? job.reported_name))) {
        this.finish_operation(failure('selection_changed','Playback changed before handoff'),'not_sent');
        return;
      }
      if (this.telemetry.blocks_playback_action(kind)) {
        this.finish_operation(failure('busy','Refresh file playback before changing the job or machine position'),'not_sent');
        return;
      }
      const validated = serialize(this.config,operation.parent.intent,this.telemetry.export_snapshot(),this.reported_firmware_version);
      if (!validated.ok) { this.finish_operation(validated,'not_sent'); return; }
      const current = validated.value[operation.index];
      if (!current?.mutating || current.response_kind !== command.response_kind) {
        this.finish_operation(failure('unsupported_operation','Command shape changed before handoff'),'not_sent'); return;
      }
      wire_text = current.text;
    }
    const wire_key = this.allocate_wire_key();
    if (!wire_key) { this.finish_operation(failure('resource_exhausted','Wire request identifiers exhausted'),'not_sent'); return; }
    if (command.response_kind === 'endstops') operation.pending_probe = {seen: false};
    if (command.response_kind === 'homing') {
      delete operation.pending_homing;
      this.telemetry.homed = {};
      this.dirty = true;
    }
    operation.receipt_received = false; operation.wire_key = wire_key; operation.submitted_at = this.now_ms;
    // As soon as bytes leave this service the absence of a receipt is uncertain delivery.
    operation.delivery = 'outcome_unknown'; operation.response = new ResponseAssembler(command.response_kind,service_limits(this.config).max_response,service_limits(this.config).max_entries,command.text.trimEnd(),
      operation.parent?.intent.kind === 'job_list' ? operation.parent.intent.prefix : undefined);
    if (operation.parent) {
      if (['home','jog','probe_search','move_absolute_xy','job_start','job_resume','job_cancel','stop','console_command','set_babystep','set_work_offset'].includes(operation.parent.intent.kind)) { this.telemetry.invalidate_motion(operation.parent.intent.kind === 'jog'); this.dirty = true; }
      const state = {job_start:'starting',job_pause:'pause_requested',job_resume:'resume_requested',job_cancel:'cancelling'}[operation.parent.intent.kind as 'job_start'|'job_pause'|'job_resume'|'job_cancel'];
      if (state) { this.telemetry.await_playback(this.now_ms); this.telemetry.update({job:{...this.telemetry.snapshot.job,state}}); this.dirty = true; }
    }
    if (['job_list','job_move','job_delete'].includes(command.response_kind)) { this.telemetry.update({job_listing:{entries:[],complete:false}}); this.dirty = true; }
    if (command.response_kind === 'job_select') {
      // The Player can close the previous file before reporting a failed open.
      this.telemetry.retire_playback();
      this.dirty = true;
    }
    if (command.response_kind === 'job_progress' || command.mutating) this.telemetry.clear_playback_idle_observation();
    // A heater command retires the previous target even before acknowledgement.
    if (operation.parent?.intent.kind === 'set_output' && this.config.profile.capabilities['jog.extruder']) {
      delete this.telemetry.temperature_targets[operation.parent.intent.output_id];
      this.dirty = true;
    }
    if (command.response_kind === 'machine_config') { this.telemetry.update({interface_profile:unknown_interface_profile('loading',command.text.includes('config.ini') ? '/sd/config.ini' : command.text.includes('config.txt') ? '/sd/config.txt' : '/sd/config')}); this.dirty = true; }
    const bytes = new TextEncoder().encode(wire_text);
    this.effects.push({kind:command_transport(this.config.profile).kind === 'websocket'?'websocket_send':'write_bytes',key:wire_key,bytes});
  }

  /** No reserved host-key range is assumed; skip retained external keys within a fixed bound. */
  private allocate_wire_key(): RequestKey | undefined {
    for (let attempt=0;attempt<this.config.limits.max_queue_depth*18+8;attempt++) {
      const key = this.connection.allocate(); if (!key) return undefined;
      if (this.terminal.has(key_id(key)) || same_key(this.opening?.key,key) || same_key(this.closing?.key,key) || [this.arbiter.active,...this.arbiter.queue].some(op=>same_key(op?.parent?.key,key))) continue;
      return key;
    }
    return undefined;
  }

  /** Only current session bytes belong to the current stream; stale callbacks are dropped. */
  private current_data_key(key: RequestKey): boolean { return same_key(this.connection.key,key) || same_key(this.arbiter.active?.wire_key,key); }
  /** The decoder copies callback bytes before returning control to the platform. */
  private receive(bytes: Uint8Array): void {
    if (this.telemetry.snapshot.connection_state !== 'connected') return;
    const appended = this.decoder.append(bytes); if (!appended.ok) this.fault(appended.error); else if (bytes.length) this.last_receive_at = this.now_ms;
  }
  /** Fixed work budget; no next command is sent until every line from this turn is consumed. */
  private drain(): void {
    if (this.telemetry.snapshot.connection_state !== 'connected') return;
    const decoded = this.decoder.drain(32,this.config.limits.max_receive_work_per_turn,this.arbiter.active?.commands[this.arbiter.active.index]?.response_kind === 'machine_config');
    if (!decoded.ok) { this.fault(decoded.error); return; }
    for (const line of decoded.value) {
      const operation = this.arbiter.active; const command = operation?.wire_key ? operation.commands[operation.index] : undefined;
      // The V2 USB welcome precedes command dispatch; its acknowledgement belongs to no request.
      if (this.greeting_ack_pending) { if (line !== 'ok') { this.fault(machine_error('malformed_response','Incomplete USB welcome acknowledgement')); return; } this.greeting_ack_pending = false; continue; }
      if (this.initial_greeting && line.length) {
        this.initial_greeting = false;
        if (line === 'Welcome to Smoothie' && !command?.mutating) { this.greeting_ack_pending = true; continue; }
      }
      const manual_config = command?.response_kind === 'machine_config' && this.config.profile.capabilities['query.machine_config.manual_idle'];
      if (command?.response_kind !== 'job_list' && (manual_config || command?.response_kind !== 'machine_config') && /^(?:start$|Welcome to Smoothie|Smoothie v)/.test(line)) { this.fault(machine_error('controller_restarted','Controller startup report retired command ownership')); return; }
      // V2 ls entries have a metadata prefix, so a bare alarm line cannot be a filename. M20 and config content are unframed.
      const alarm_line = (line === '!!' || line === 'Entering Alarm/Halt state' || line.startsWith('ok Emergency Stop Requested') || /^ALARM:|^error:Alarm lock/.test(line));
      if (manual_config && alarm_line) {
        this.telemetry.observe('!!','',this.now_ms);
        this.fault(machine_error('controller_alarm','Alarm during configuration read'));
        return;
      }
      const ls_alarm = command?.response_kind === 'job_list' && command.text.startsWith('ls /sd') && alarm_line;
      // Copy before mutation so a rejected service turn cannot change a
      // previously admitted command's partial contact report.
      const contact = command?.response_kind === 'endstops' && operation?.pending_probe
        ? {...operation.pending_probe} : undefined;
      const observed = (command?.response_kind === 'job_list' || command?.response_kind === 'machine_config') && !ls_alarm ? false : this.telemetry.observe(line,command?.response_kind ?? '',this.now_ms,contact);
      this.dirty ||= observed || !!contact?.seen;
      if (!operation?.wire_key || !command) continue; // unsolicited ok is not banked for another command
      if (contact) operation.pending_probe = contact;
      const generation = this.config.profile.firmware_generation; if (generation === 'unknown') continue;
      // Publish only acknowledged evidence, retaining the report's original timestamp.
      if (command.response_kind === 'homing' && Object.keys(this.telemetry.homed).length) {
        operation.pending_homing = this.telemetry.homed;
        this.telemetry.homed = {};
      }
      const reply = operation.response.accept(line,generation,observed);
      if (!reply.terminal) continue;
      if (contact?.seen && !this.telemetry.host_keys.has('probe')) {
        if (contact.reading && reply.result?.ok && reply.acknowledged && !operation.cancelled && !operation.preempted) {
          this.telemetry.labels.probe = contact.reading;
          this.telemetry.stale(this.now_ms);
        } else delete this.telemetry.labels.probe;
      }
      if (command.response_kind === 'homing') {
        if (reply.result?.ok && reply.acknowledged && !operation.cancelled && !operation.preempted && !this.telemetry.alarm_active()) {
          this.telemetry.homed = operation.pending_homing ?? {};
          this.telemetry.stale(this.now_ms);
        }
        this.dirty = true;
      }
      if (command.response_kind === 'modal_state' && !reply.result?.ok) {
        this.telemetry.invalidate_modal_state();
        this.dirty = true;
      }
      if (command.response_kind === 'machine_config' && !reply.result?.ok && reply.result?.error.code === 'config_not_found' && command.text === 'cat /sd/config -d 0\n') {
        if (this.config.limits.max_write_bytes < 'cat /sd/config.txt -d 0\n'.length) { this.finish_operation(failure('out_of_range','Configuration fallback exceeds write bound'),operation.delivery); continue; }
        this.arbiter.active = {...operation,commands:[{...command,text:'cat /sd/config.txt -d 0\n'}],index:0,wire_key:undefined,delivery:'not_sent'}; continue;
      }
      if (command.response_kind === 'machine_config' && reply.result?.ok) {
        const value = reply.result.value;
        const text = typeof value === 'object' && value !== null && !Array.isArray(value) && 'config_text' in value && typeof value.config_text === 'string' ? value.config_text : '';
        const profile = parse_interface_profile(text,this.config.profile,this.telemetry.snapshot.interface_profile?.source ?? '');
        this.telemetry.update({interface_profile:profile}); this.dirty = true;
        this.finish_operation(profile.status === 'error' ? failure('malformed_response','Configuration text could not be parsed completely') : {ok:true,value:{...profile}},'acknowledged',command.meaning); continue;
      }
      if (reply.result && !reply.result.ok && reply.result.error.code === 'receive_overflow') { this.fault(reply.result.error); return; }
      if (reply.acknowledged) operation.delivery = 'acknowledged';
      else if (reply.result?.ok) operation.delivery = 'acknowledged'; // documented matching shell observation, not a fabricated ok
      if (command.response_kind === 'firmware_identity' && this.config.profile.capabilities['query.firmware_identity.require_match'] === true) {
        const value = reply.result?.ok ? reply.result.value : null;
        const version = value && typeof value === 'object' && 'firmware_version' in value ? value.firmware_version : null;
        if (version !== this.config.profile.firmware_version) {
          const reason = reply.result && !reply.result.ok ? reply.result.error :
            machine_error('firmware_version_mismatch','Controller firmware version differs from the saved profile');
          this.finish_operation({ok:false,error:reason},operation.delivery);
          this.fault(reason);
          return;
        }
      }
      if (operation.parent?.intent.kind === 'refresh_status') {
        const result = reply.result;
        operation.outcomes[command.response_kind] = result?.ok ? {ok:true,value:this.telemetry.query_result(command.response_kind)} : {ok:false,error:{code:result?.error.code ?? 'malformed_response',message:result?.error.message ?? 'Missing matched query result'}};
        if (result?.ok) operation.accepted_commands++;
        if (operation.preempted) { this.finish_operation(failure('canceled','Refresh tail preempted by software stop'),operation.delivery); continue; }
        if (operation.index+1 < operation.commands.length && !operation.cancelled) { operation.index++; operation.wire_key = undefined; operation.delivery = 'not_sent'; continue; }
        this.finish_operation({ok:true,value:this.refresh_result(operation)},operation.delivery,'Read-only field outcomes; no physical readiness claim'); continue;
      }
      if (!reply.result?.ok) {
        const retire_console = operation.parent?.intent.kind === 'console_command';
        this.finish_operation(reply.result ?? failure('malformed_response','Missing matched result'),operation.delivery);
        if (retire_console) { this.fault(machine_error('console_channel_retired','Console command rejected. Verify controller input mode before reconnecting.')); return; }
        continue;
      }
      if (command.response_kind === 'job_list') { this.telemetry.update({job_listing:operation.response.export_listing()}); this.dirty = true; }
      // No firmware query reports an output back: the accepted command is the only evidence of its state.
      const sent = command.response_kind === 'set_output' && operation.parent?.intent.kind === 'set_output' ? operation.parent.intent : undefined;
      if (sent) { this.telemetry.update({outputs:{...this.telemetry.snapshot.outputs,[sent.output_id]:{value:sent.value,unit:sent.unit,observed_at:this.now_ms,validity:'known'}}}); this.dirty = true; }
      operation.accepted_commands++;
      if (operation.preempted && operation.index + 1 < operation.commands.length) { this.finish_operation(failure('canceled','Unsent compound tail preempted by software stop'),operation.delivery); continue; }
      if (operation.index + 1 < operation.commands.length && !operation.cancelled) {
        operation.index++; operation.wire_key = undefined; operation.delivery = 'not_sent'; continue;
      }
      if (operation.parent) {
        const intent = operation.parent.intent;
        if (intent.kind === 'job_select') {
          if (this.telemetry.alarm_active()) {
            this.finish_operation(failure('selection_unconfirmed','Alarm during file selection'),operation.delivery);
            continue;
          }
          const path = board_path(intent.path);
          const evidence = reply.result.value;
          if (evidence && typeof evidence === 'object' && !Array.isArray(evidence) && 'opened_path' in evidence &&
              (!path.ok || evidence.opened_path !== path.value.relative)) {
            this.finish_operation(failure('malformed_response','Controller opened a different file than requested'),operation.delivery);
            continue;
          }
          if (path.ok) {
            this.telemetry.update({job:{state:'selected',path:path.value.absolute}});
            if (evidence && typeof evidence === 'object' && 'opened_bytes' in evidence && typeof evidence.opened_bytes === 'number') {
              this.telemetry.job_total = {value:evidence.opened_bytes,unit:'byte',observed_at:this.now_ms,validity:'known'};
            }
          }
          this.telemetry.paused_by_service = false;
          this.dirty = true;
        }
        if (intent.kind === 'job_pause' && operation.playback_revision === this.telemetry.playback_revision &&
            this.telemetry.snapshot.job.state === 'pause_requested') this.telemetry.paused_by_service = true;
        if (intent.kind === 'job_start' || intent.kind === 'job_resume') this.telemetry.paused_by_service = false;
        if ((intent.kind === 'job_cancel' && operation.playback_revision === this.telemetry.playback_revision) || intent.kind === 'console_command') {
          this.telemetry.retire_playback();
          const cancelling=intent.kind==='job_cancel' && this.config.profile.firmware_generation==='v2';
          if(cancelling)this.telemetry.await_playback(this.now_ms);
          this.telemetry.update({job:{state:cancelling?'cancelling':'unknown'},machine_state:'unknown'});
          this.dirty=true;
        }
      }
      const retire_console = operation.parent?.intent.kind === 'console_command';
      const retire_stop = operation.parent?.intent.kind === 'stop';
      const result = ['modal_state','status','position','temperature','endstops','homing','job_progress','job_time'].includes(command.response_kind) ? {ok:true as const,value:this.telemetry.query_result(command.response_kind)} : reply.result;
      this.finish_operation(result,operation.delivery,command.meaning);
      if (retire_stop) { this.fault(machine_error('stop_channel_retired','Software halt reported; old reply tail retired before explicit reconnect')); return; }
      if (retire_console) { this.fault(machine_error('console_channel_retired','Console request finished. Verify controller input mode before reconnecting.')); return; }
    }
  }

  private refresh_result(operation: PendingOperation): JsonValue {
    const kinds = ['status','position','temperature','endstops','homing','job_progress','job_time'];
    const unsupported = kinds.filter(kind=>this.config.profile.capabilities[`query.${kind}`] !== true);
    const skipped = kinds.filter(kind=>!unsupported.includes(kind) && !operation.commands.some(command=>command.response_kind === kind));
    const failed = Object.values(operation.outcomes).some(result=>typeof result === 'object' && result !== null && !Array.isArray(result) && 'ok' in result && result.ok === false);
    return {requested:operation.commands.map(command=>command.response_kind),fields:{...operation.outcomes},unsupported,skipped,observed_commands:operation.accepted_commands,partial:failed || unsupported.length > 0 || skipped.length > 0};
  }

  /** Partial writes fault the session; they are never resumed or automatically replayed. */
  private receipt(key: RequestKey, accepted: number, delivery: DeliveryState): void {
    const operation = this.arbiter.active; if (!operation || !same_key(operation.wire_key,key)) return;
    const command = operation.commands[operation.index]; if (!command) return;
    const receipt = write_receipt(command.text.length,accepted,delivery);
    if (!receipt.ok) { this.fault(receipt.error); return; }
    operation.receipt_received = true; operation.delivery = receipt.value;
    if (receipt.value !== 'sent_unacknowledged') this.fault(machine_error(receipt.value === 'not_sent'?'transport_error':'outcome_unknown','Incomplete command write; session retired without replay'));
  }

  /** Cancellation after submission retires the parent once but retains the response owner. */
  private cancel(key: RequestKey): void {
    const index = this.arbiter.queue.findIndex(item => same_key(item.parent?.key,key));
    if (index >= 0) { const operation = this.arbiter.queue.splice(index,1)[0]; if (operation?.parent) this.complete(operation.parent,failure('canceled','Queued operation cancelled before delivery'),'not_sent'); return; }
    const active = this.arbiter.active;
    if (active?.parent && same_key(active.parent.key,key) && !active.cancelled) {
      active.cancelled = true;
      this.complete(active.parent,failure(active.wire_key?'outcome_unknown':'canceled',active.wire_key?'Cancellation cannot reverse a submitted machine command':'Unsent command cancelled'),active.delivery);
      if (!active.wire_key) this.arbiter.active = undefined;
    }
    // Cancel the caller's wait, not an already requested physical channel closure.
    if (this.closing && same_key(this.closing.key,key)) {
      this.complete(this.closing,failure('canceled','Disconnect wait cancelled; transport closure continues'),'not_sent');
      this.closing = undefined;
    }
    if (this.opening && same_key(this.opening.key,key)) {
      this.complete(this.opening,failure('canceled','Connection attempt cancelled'),'not_sent'); this.opening = undefined;
      if (this.connection.key) this.effects.push({kind:'close_transport',key:this.connection.key});
      this.telemetry.update({connection_state:'closing'}); this.transition_started = this.now_ms; this.dirty = true;
    }
  }

  /** A partial compound result preserves count and truthful last delivery stage. */
  private finish_operation(result: Result<JsonValue>, delivery: DeliveryState, meaning?: string): void {
    const operation = this.arbiter.active; if (!operation) return;
    const intent = operation.parent?.intent;
    if (intent?.kind === 'query' && intent.query_kind === 'firmware_identity') {
      const value = result.ok && !operation.cancelled ? result.value : null;
      this.reported_firmware_version = value && typeof value === 'object' && 'firmware_version' in value && typeof value.firmware_version === 'string'
        ? value.firmware_version : null;
      this.dirty = true;
    }
    if (!result.ok && operation.commands[operation.index]?.response_kind === 'machine_config') { this.telemetry.update({interface_profile:unknown_interface_profile('error',this.telemetry.snapshot.interface_profile?.source ?? '')}); this.dirty = true; }
    if (!result.ok && operation.accepted_commands > 0) result = {ok:false,error:{...result.error,details:{accepted_commands:operation.accepted_commands,partial:true,fields:{...operation.outcomes}}}};
    if (operation.parent && !operation.cancelled) this.complete(operation.parent,result,delivery,meaning);
    this.arbiter.active = undefined;
  }
  /** No queued mutations survive any connection failure. */
  private terminate_all(error: ScError): void {
    const active = this.arbiter.active;
    if (active) this.finish_operation({ok:false,error:active.wire_key && active.delivery !== 'not_sent'?machine_error('outcome_unknown','Connection retired after command submission'):error},active.wire_key?active.delivery:'not_sent');
    for (const operation of this.arbiter.queue.splice(0)) if (operation.parent) this.complete(operation.parent,{ok:false,error},'not_sent');
    if (this.opening) this.complete(this.opening,{ok:false,error},'not_sent'); this.opening = undefined;
  }
  /** Preserve an adapter's explicit no-delivery receipt without treating retryable as replay permission. */
  private transport_failure(key: RequestKey, delivery: DeliveryState): void {
    const active = this.arbiter.active;
    if (same_key(active?.wire_key,key) && active) active.delivery = delivery === 'not_sent' ? 'not_sent' : 'outcome_unknown';
    const opening_failed = this.opening !== undefined && delivery === 'not_sent' && same_key(this.connection.key,key);
    this.fault(machine_error('transport_error',opening_failed
      ? 'Could not open the controller connection. No commands were sent.'
      : 'Transport failed; controller outcome must be reconciled'));
  }
  /** Protocol ambiguity closes its exact channel, preserving remembered stale telemetry. */
  private fault(error: ScError): void {
    const active = this.arbiter.active;
    const diagnostic: ScError = {...error,details:{...error.details,profile_id:this.config.profile.id,session_id:this.connection.session_id,request_id:active?.parent?.key.request_id ?? null,wire_request_id:active?.wire_key?.request_id ?? null,operation:active?.commands[active.index]?.response_kind ?? 'channel',parser_stage:active?.commands[active.index]?.response_kind ?? 'channel',pending_operations:this.arbiter.queue.length + (active ? 1 : 0),max_response_bytes:service_limits(this.config).max_response}};
    this.terminate_all(error);
    if (this.closing) this.complete(this.closing,{ok:false,error},'not_sent'); this.closing = undefined;
    this.decoder.clear();
    if (this.connection.key) this.effects.push({kind:'close_transport',key:this.connection.key});
    this.telemetry.update({job_listing:{entries:[],complete:false},interface_profile:unknown_interface_profile(),connection_state:'error',machine_state:'unknown',job:this.telemetry.snapshot.job.progress ? {state:'unknown',progress:this.telemetry.snapshot.job.progress} : {state:'unknown'}});
    this.telemetry.paused_by_service = false; this.telemetry.stale(this.now_ms,true); this.dirty = true;
    this.effects.push({kind:'diagnostic',error:diagnostic});
  }
  /** Polling is deliberately opt-in per read-only field, with no backlog and no retries. */
  /** Avoid replacing a V2 alarm with lock replies to G28.6 and M27. */
  private query_kinds(): string[] {
    const halted = this.config.profile.firmware_generation === 'v2' && this.telemetry.alarm_active();
    return ['status','position','temperature','endstops','homing','job_progress','job_time'].filter(kind =>
      !(halted && (kind === 'homing' || kind === 'job_progress')) &&
      this.config.profile.capabilities[`query.${kind}`] === true);
  }
  /** Deadlines include queue time; uncertainty faults ownership rather than advancing to another write. */
  private tick(): void {
    if (this.greeting_ack_pending && this.now_ms-this.last_receive_at >= this.config.limits.read_timeout_ms) { this.fault(machine_error('deadline_expired','USB welcome acknowledgement deadline expired')); return; }
    this.dirty = this.telemetry.stale(this.now_ms) || this.dirty;
    if (this.decoder.buffered() && this.now_ms-this.last_receive_at >= this.config.limits.read_timeout_ms) { this.fault(machine_error('deadline_expired','Incomplete reply fragment deadline expired; ownership retired')); return; }
    if (['connecting','closing'].includes(this.telemetry.snapshot.connection_state) && this.now_ms-this.transition_started >= this.config.limits.connect_timeout_ms) { this.fault(machine_error('deadline_expired','Connection transition deadline expired')); return; }
    const active = this.arbiter.active;
    if (active?.wire_key && !active.receipt_received && this.now_ms-active.submitted_at >= this.config.limits.write_timeout_ms) { this.fault(machine_error('deadline_expired','Write receipt deadline expired; delivery unknown, no replay')); return; }
    if (active?.wire_key && this.now_ms-active.submitted_at >= (active.commands[active.index]?.response_kind === 'machine_config' ? Math.max(15000,this.config.limits.read_timeout_ms) : this.config.limits.read_timeout_ms)) { this.fault(machine_error('deadline_expired','Command response deadline expired; no replay')); return; }
    for (let index=0;index<this.arbiter.queue.length;) {
      const operation = this.arbiter.queue[index];
      if (operation && this.now_ms-operation.enqueued_at >= this.config.limits.read_timeout_ms) { this.arbiter.queue.splice(index,1); if (operation.parent) this.complete(operation.parent,failure('deadline_expired','Queued request expired before delivery'),'not_sent'); } else index++;
    }
    if (this.telemetry.snapshot.connection_state !== 'connected' || this.arbiter.queue.length || this.arbiter.active) return;
    const query_kinds = this.query_kinds();
    const configured_interval = (this.telemetry.snapshot.job.state === 'running' || /^(?:Run|Home|Jog|Hold)(?::|$)/.test(this.telemetry.snapshot.machine_state) ? this.config.telemetry_policy.running_poll_interval_ms : this.config.telemetry_policy.idle_poll_interval_ms) ?? this.config.telemetry_policy.poll_interval_ms;
    // One slot per poll: a full rotation through every query kind must fit inside the stale window, or the oldest readings (status included) expire between polls and screens that need an observed Idle flicker.
    const poll_interval = configured_interval ? Math.min(configured_interval, Math.max(100, Math.floor(this.config.telemetry_policy.stale_after_ms / (query_kinds.length + 1)))) : configured_interval;
    const query_kind = this.polling.due(this.now_ms,poll_interval,query_kinds);
    if (!query_kind || this.arbiter.has_query(query_kind)) return;
    const command = serialize(this.config,{kind:'query',query_kind},this.telemetry.export_snapshot());
    if (command.ok) this.arbiter.enqueue(this.operation(undefined,command.value));
  }
}

/** Factory validates configuration and pins a copy, keeping only the injected authority port by reference. */
export function create_machine_service(config: MachineConfig): Result<MachineService> {
  try {
    const valid = validate_config(config); if (!valid.ok) return valid;
    const pinned: MachineConfig = {...config,profile:structuredClone(config.profile),limits:{...config.limits},telemetry_policy:{...config.telemetry_policy}};
    return {ok:true,value:new PortableMachineService(pinned)};
  } catch { return failure('resource_exhausted','Unable to allocate bounded machine service'); }
}
