import type { PluginConfig, PluginEvent, PluginEffect, PluginRequest, PluginService, RequestKey, Result, JsonValue, ScError, Viewport } from '@smoothie-control/contracts';
import { failure } from './abi/errors';
import { decode_asset_text } from './abi/asset_text';
import { encode_json, is_record, type GuestRequest, type Json } from './abi/codec';
import { inspect_module } from './abi/module';
import { validate_budgets, intersect_declared_limits, type Budgets } from './limits';
import { authorize, CAPABILITIES, valid_grants, type GrantSnapshot } from './policy';
import { route_operation, type OperationScope } from './operations';
import { valid_asset_path } from './scene_bridge';
import type { EnginePort } from './engine';
export interface PluginDiagnostics {readonly rejected_admissions:number;readonly late_callbacks:number;readonly pending_high_water:number;readonly event_high_water:number;readonly bytes_high_water:number;}
export interface PluginHostContext {locale:string;theme_id:string;viewport:Viewport;}
type State = 'unloaded'|'loading'|'validated'|'initializing'|'running'|'stopping'|'stopped'|'failed'|'disposed';
interface Pending { request: GuestRequest; key: RequestKey; bytes:number; }
interface Instance extends OperationScope {
  limits:Budgets;used_dialogs:Set<string>;pending_bytes:number; context?:PluginHostContext; state: State; permissions: readonly string[]; parent?: RequestKey; load_settled:boolean;expected_bytes?:number; loading_key: RequestKey;
  asset: { interface_id: string; path: string }; bytes?: Uint8Array;
  staged: {id:number;request:GuestRequest}[]; staged_bytes:number; grants: GrantSnapshot; pending: Map<number, Pending>; events: Json[]; event_bytes: number;
  call?: { key: RequestKey; method: 'load'|'sc_init'|'sc_on_event'|'sc_shutdown'; delivered_id?: number };
  next_event: number; last_request: number; scene_candidate?: number; finish_after_delivery?: { id: number; result: JsonValue }; unload_requested?: boolean; fatal?:ScError; next_call: number;
  deadline?: number; delivery_mode: 'push'|'pull'; trusted: boolean; retired: boolean;
}
/** Logical owner; all async engine/platform returns reenter through the platform FIFO. */
export class SerialPluginService implements PluginService {
  private readonly instances = new Map<number, Instance>();
  private next_session = 1;
  private engine?: EnginePort;
  private disposed = false;
  private busy = false;
  private clock = 0;
  private counters={rejected_admissions:0,late_callbacks:0,pending_high_water:0,event_high_water:0,bytes_high_water:0};
  diagnostics():PluginDiagnostics{return {...this.counters};}
  private count(name:'rejected_admissions'|'late_callbacks'):void{this.counters[name]=Math.min(0xffffffff,this.counters[name]+1);}
  private observe(instance:Instance):void{this.counters.pending_high_water=Math.max(this.counters.pending_high_water,instance.pending.size+instance.staged.length);this.counters.event_high_water=Math.max(this.counters.event_high_water,instance.events.length);this.counters.bytes_high_water=Math.max(this.counters.bytes_high_water,instance.event_bytes+instance.pending_bytes+instance.staged_bytes);}

  constructor(private readonly config: PluginConfig, readonly budgets: Budgets) {}
  /** Binding is explicit and must precede load; no Worker is created at module import time. */
  bind_engine(engine: EnginePort): Result<void> {
    if (this.engine || this.instances.size || this.disposed) return failure('invalid_state', 'Engine already bound or service active');
    this.engine = engine; return { ok: true, value: undefined };
  }
  /** Optional canonical environment snapshot, set before start; absent metadata is explicitly null. */
  set_context(session_id:number,context:PluginHostContext):Result<void>{
    if(this.disposed||this.busy)return failure('invalid_state','Disposed or reentrant context update');
    const instance=this.instances.get(session_id);if(!instance||instance.state!=='validated')return failure('invalid_state','Set plugin context after load, before start');
    const viewport=context.viewport;
    if(!/^[a-zA-Z0-9-]{1,64}$/.test(context.locale)||!context.theme_id||new TextEncoder().encode(context.theme_id).length>128||![viewport.width,viewport.height,viewport.scale,viewport.density,...Object.values(viewport.safe_insets)].every(n=>Number.isFinite(n)&&n>=0)||viewport.width===0||viewport.height===0||viewport.scale===0||viewport.density===0||!['rect','round'].includes(viewport.shape)||!['portrait','landscape'].includes(viewport.orientation))return failure('invalid_payload','Invalid canonical plugin environment');
    instance.context={...context,viewport:{...viewport,safe_insets:{...viewport.safe_insets}}};return {ok:true,value:undefined};
  }
  /** Update authoritative capability intersection before processing further guest effects. */
  set_grants(session_id: number, snapshot: GrantSnapshot): Result<void> {
    if(this.disposed||this.busy||!valid_grants(snapshot))return failure('invalid_state','Invalid or reentrant capability update');
    const instance = this.instances.get(session_id); if (!instance || instance.retired) return failure('retired_session', 'Plugin session retired');
    if (snapshot.revision <= instance.grants.revision) return failure('invalid_state','Capability revision must increase');
    instance.grants = { ...snapshot, host:snapshot.host.filter(cap=>this.config.capability_policy[cap]===true),user:snapshot.user.slice(),machine:snapshot.machine.slice(),declared: instance.permissions.slice() };
    this.engine?.update_grants(session_id, instance.grants);
    const notification=this.queue(instance, { abi_version: 1, request_id: 0, event: 'capabilities_changed', sequence: instance.next_event++, payload: { capabilities: instance.grants.host.filter(cap => instance.grants.user.includes(cap) && instance.grants.machine.includes(cap) && instance.permissions.includes(cap)), active: snapshot.active } });
    if(!notification.ok){instance.fatal=notification.error;this.engine?.terminate(session_id);}
    return notification;
  }
  dispatch(event: PluginEvent): Result<readonly PluginEffect[]> {
    if (this.disposed) return failure('disposed', 'Plugin service disposed');
    if (this.busy) return failure('invalid_state', 'Reentrant plugin dispatch');
    if (!Number.isFinite(event.now_ms) || event.now_ms < this.clock) return failure('invalid_time', 'Monotonic time required');
    this.busy = true;
    const effects: PluginEffect[] = [];
    try {
      // Monotonic observation is retained even for rejected caller work; no application ownership changes.
      this.clock = event.now_ms;
      if (event.kind === 'request') { const result = this.request(event.key, event.request, effects); if (!result.ok){this.count('rejected_admissions');return result;} }
      else if (event.kind === 'guest_request') {
        const instance = this.instances.get(event.session_id);
        if (!instance || instance.retired){this.count('late_callbacks');return { ok: true, value: [] };}
        const raw = event.request as unknown as { operation: GuestRequest['operation']; request_id: number; payload: GuestRequest['payload'] };
        const request: GuestRequest = { abi_version: 1, request_id: 0, operation: raw.operation, payload: raw.payload };
        const id = raw.request_id;
        if (instance.state !== 'initializing' && instance.state !== 'running'){this.finish(instance,failure('invalid_state','Guest request outside execution'),effects);return {ok:true,value:effects};}
        if (!Number.isInteger(id) || id <= instance.last_request || id > 0x7fffffff || instance.pending.has(id)){this.finish(instance,failure('invalid_identity','Duplicate guest request'),effects);return {ok:true,value:effects};}
        instance.last_request = id;
        if(instance.state==='initializing'){
          const encoded=encode_json(request as unknown as Json,instance.limits);if(!encoded.ok){this.finish(instance,encoded,effects);return {ok:true,value:effects};}
          if(instance.staged.length>=instance.limits.pending_requests||encoded.value.length>instance.limits.queue_bytes-instance.staged_bytes-instance.pending_bytes-instance.event_bytes){this.finish(instance,failure('resource_exhausted','Initialization request staging limit'),effects);return {ok:true,value:effects};}
          instance.staged.push({id,request});instance.staged_bytes+=encoded.value.length;this.observe(instance);
        }else this.accept_guest(instance,id,request,effects);
      } else if (event.kind === 'execution_finished' || event.kind === 'execution_trapped') {
        const instance = this.instances.get(event.key.session_id);
        if (!instance || !instance.call || !same_key(instance.call.key,event.key)){this.count('late_callbacks');return {ok:true,value:[]};}
        const method = instance.call.method, delivered_id=instance.call.delivered_id; instance.call = undefined;
        const outcome = event.kind === 'execution_trapped' ? {ok:false as const,error:event.error} : event.result;
        if (instance.retired) { this.engine?.terminate(instance.session_id);instance.state='stopped';instance.bytes=undefined;if(instance.unload_requested)this.instances.delete(instance.session_id); }
        else if (!outcome.ok) { this.finish(instance,outcome,effects); }
        else if(method==='load'){instance.state='validated';this.settle_load(instance,{ok:true,value:{session_id:instance.session_id}},effects);}
        else if (method === 'sc_init'){instance.state='running';const staged=instance.staged;instance.staged=[];instance.staged_bytes=0;for(const item of staged){if(instance.retired)break;this.accept_guest(instance,item.id,item.request,effects);}}
        else if (method === 'sc_shutdown') { instance.state='stopped'; this.engine?.terminate(instance.session_id); instance.bytes=undefined; }
        else if(instance.finish_after_delivery&&instance.finish_after_delivery.id===delivered_id)this.finish(instance,{ok:true,value:instance.finish_after_delivery.result},effects);
      } else if (event.kind === 'shutdown') {
        for (const instance of this.instances.values()) this.finish(instance,failure('cancelled','Host shutdown'),effects);
      } else if (event.kind === 'deadline_expired') {
        const instance = this.instances.get(event.key.session_id); if (instance?.call && same_key(instance.call.key,event.key)) this.finish(instance,failure('execution_timeout','Guest execution deadline'),effects);
      } else if (event.kind === 'tick') {
        for (const instance of this.instances.values()) if (instance.call && instance.deadline !== undefined && event.now_ms >= instance.deadline) this.finish(instance,failure('execution_timeout','Guest execution deadline'),effects);
      }
      for (const instance of this.instances.values()){if(instance.fatal)this.finish(instance,{ok:false,error:instance.fatal},effects);this.pump(instance,effects);}
      return { ok: true, value: effects };
    } catch (error: unknown) {
      const fault=failure<JsonValue>('internal_error',error instanceof Error?error.message:'Plugin boundary failed');
      // Preserve effects already committed in this turn; retire ownership even when an injected adapter violates its no-throw contract.
      for(const instance of this.instances.values()){
        if(instance.retired)continue;
        const pending_keys=[...instance.pending.values()].map(p=>p.key).concat(instance.staged.map(p=>({session_id:instance.session_id,request_id:p.id})));
        instance.retired=true;instance.state='failed';instance.grants={...instance.grants,active:false};
        this.settle_load(instance,fault,effects);
        effects.push({kind:'retire_scope',session_id:instance.session_id,pending_keys,dialog_ids:[...instance.dialogs].map(id=>`${instance.session_id}:${id}`)});
        if(instance.parent){effects.push({kind:'request_completed',key:instance.parent,result:fault});instance.parent=undefined;}
        instance.pending.clear();instance.staged=[];instance.events=[];instance.dialogs.clear();instance.pending_bytes=instance.staged_bytes=instance.event_bytes=0;
        try{this.engine?.update_grants(instance.session_id,instance.grants);if(this.engine?.terminate(instance.session_id)){instance.call=undefined;instance.bytes=undefined;}}catch{/* Adapter ownership remains retained until explicit disposal or its completion. */}
      }
      if(!fault.ok)effects.push({kind:'diagnostic',error:fault.error});
      return {ok:true,value:effects};
    } finally { this.busy = false; }
  }
  /** Initialization effects commit only after sc_init succeeds; a trap cannot start machine work. */
  private accept_guest(instance:Instance,id:number,request:GuestRequest,effects:PluginEffect[]):void {
        const key = { session_id: instance.session_id, request_id: id };
        if (instance.pending.size >= instance.limits.pending_requests) {this.count('rejected_admissions'); this.reply(instance,id,failure('resource_exhausted','Pending request limit'),effects); return; }
        const policy = request.operation === 'scene.present' && instance.scene_candidate !== undefined ? failure<void>('invalid_state','Scene adoption already pending') : authorize(request, instance.grants);
        const routed = policy.ok ? route_operation(request, key, instance, instance.limits, this.config.registry) : policy;
        if (!routed.ok) {this.count('rejected_admissions'); this.reply(instance,id,routed,effects); return; }
        const encoded=encode_json(request as unknown as Json,instance.limits);if(!encoded.ok||encoded.value.length>instance.limits.queue_bytes-instance.pending_bytes-instance.staged_bytes-instance.event_bytes){this.reply(instance,id,failure('resource_exhausted','Pending payload byte limit'),effects);return;}
        if(request.operation==='dialog.close'&&[...instance.pending.values()].some(p=>p.request.operation==='dialog.close'&&p.request.payload.dialog_id===request.payload.dialog_id)){this.reply(instance,id,failure('invalid_state','Dialog closure already pending'),effects);return;}
        instance.pending.set(id,{ request,key,bytes:encoded.value.length });instance.pending_bytes+=encoded.value.length;this.observe(instance);
        if (routed.value.opened_dialog){instance.dialogs.add(routed.value.opened_dialog);instance.used_dialogs.add(routed.value.opened_dialog);}
        if (routed.value.scene_revision !== undefined) instance.scene_candidate = routed.value.scene_revision;
        effects.push(...routed.value.effects);
        if (routed.value.finish !== undefined) {
          instance.finish_after_delivery={id,result:routed.value.finish};
          instance.grants={...instance.grants,active:false,revision:Math.min(0xffffffff,instance.grants.revision+1)};this.engine?.update_grants(instance.session_id,instance.grants);
          this.reply(instance,id,{ok:true,value:null},effects);
        }
  }
  private request(key: RequestKey, request: PluginRequest, effects: PluginEffect[]): Result<void> {
    if (request.kind === 'load') {
      if(!/^[a-zA-Z0-9_.-]{1,128}$/.test(request.plugin_id)||!request.asset.interface_id||!valid_asset_path(request.asset.path)||request.permissions.length>32||request.permissions.some(cap=>!CAPABILITIES.includes(cap)))return failure('invalid_payload','Invalid plugin identity, path or declared capability');
      if(request.byte_length!==undefined&&(!Number.isSafeInteger(request.byte_length)||request.byte_length<8||request.byte_length>this.budgets.module_bytes))return failure('invalid_payload','Invalid manifest byte count');
      const admitted=intersect_declared_limits(this.budgets,request.declared_limits);if(!admitted.ok)return admitted;
      if(request.byte_length!==undefined&&request.byte_length>admitted.value.module_bytes)return failure('invalid_limits','Module exceeds declared byte limit');
      if (!this.engine) return failure('unavailable','Bind a plugin engine before loading');
      if ([...this.instances.values()].some(i => i.plugin_id === request.plugin_id && i.state !== 'disposed')) return failure('invalid_state','Plugin already loaded');
      if (this.instances.size >= this.budgets.instances || this.next_session > 0xffffffff) return failure('resource_exhausted','Plugin instance limit');
      const session_id = this.next_session++;
      const caps = Object.keys(this.config.capability_policy).filter(cap => this.config.capability_policy[cap]);
      const grants: GrantSnapshot = { declared: request.permissions.slice(), host: caps, user: [], machine: [], active: true, revision: 0 };
      const instance: Instance = { limits:admitted.value, session_id, plugin_id: request.plugin_id, interface_id: request.asset.interface_id, package_id: request.asset.interface_id, asset: request.asset, permissions: request.permissions.slice(), state:'loading',load_settled:false,expected_bytes:request.byte_length, loading_key:key, grants, pending:new Map(), staged:[],staged_bytes:0, events:[], event_bytes:0, next_call:0x80000000, next_event:1, last_request:0, deadline:0, delivery_mode:'push', trusted:false, retired:false, dialogs:new Set(),used_dialogs:new Set(),pending_bytes:0, scene_revision:0 };
      this.instances.set(session_id,instance);
      effects.push({kind:'read_plugin_asset',key,asset:request.asset,max_bytes:admitted.value.module_bytes});
      return {ok:true,value:undefined};
    }
    if (request.kind === 'host_response') {
      const loading = [...this.instances.values()].find(i => i.state === 'loading' && !i.call && same_key(i.loading_key,request.key));
      if (loading) return this.loaded(loading,request,effects);
      const instance = this.instances.get(request.key.session_id);
      if (!instance || instance.retired || !instance.pending.has(request.key.request_id)){this.count('late_callbacks');return {ok:true,value:undefined};}
      const pending=instance.pending.get(request.key.request_id)!;
      const response=this.response_payload(instance,pending.request,request);
      if(pending.request.operation==='scene.present'){if(response.ok&&instance.scene_candidate!==undefined)instance.scene_revision=instance.scene_candidate;instance.scene_candidate=undefined;}
      if(pending.request.operation==='dialog.open'&&is_record(pending.request.payload.dialog))instance.dialogs.delete(pending.request.payload.dialog.id as string);
      if(pending.request.operation==='dialog.close'&&response.ok)instance.dialogs.delete(pending.request.payload.dialog_id as string);
      this.reply(instance,request.key.request_id,response,effects); return {ok:true,value:undefined};
    }
    if (request.kind === 'event') {
      const instance = this.instances.get(request.session_id);
      if (!instance || instance.retired || instance.state !== 'running') return failure('retired_session','Plugin input target retired');
      const input=request as typeof request & {scene_revision?:number};
      if(input.scene_revision!==undefined&&input.scene_revision!==instance.scene_revision)return failure('retired_scene','Input scene revision is stale');
      return this.queue(instance,{abi_version:1,request_id:0,event:'input',sequence:instance.next_event++,payload:request.event as Json});
    }
    const instance = [...this.instances.values()].find(i => i.plugin_id === request.plugin_id);
    if (!instance) return failure('invalid_state','Plugin is not loaded');
    if (request.kind === 'start') {
      if (instance.state !== 'validated') return failure('invalid_state','Plugin cannot start');
      if(!request.entry||new TextEncoder().encode(request.entry).length>128)return failure('invalid_payload','Invalid plugin entry');
      if (!this.engine || (!this.engine.hard_interruption_supported && !instance.trusted)) return failure('containment_unavailable','Untrusted execution requires hard interruption');
      
      const envelope: Json = { abi_version:1, instance_id:instance.session_id, session_id:instance.session_id, interface_id:instance.interface_id, locale:instance.context?.locale??null,theme_id:instance.context?.theme_id??null,viewport:instance.context?.viewport as unknown as Json??null,entry:request.entry, payload:request.payload as Json ?? null, capabilities:instance.grants.host.filter(c=>instance.grants.user.includes(c)&&instance.grants.machine.includes(c)&&instance.permissions.includes(c)), limits:{...instance.limits}, delivery_mode:instance.delivery_mode };
      const scheduled=this.call(instance,'sc_init',envelope);if(!scheduled.ok)return scheduled;instance.parent=key;instance.state='initializing';return scheduled;
    }
    if (request.kind === 'stop' || request.kind === 'unload') {
      instance.unload_requested=request.kind==='unload';this.finish(instance,failure('cancelled',request.kind),effects);
      effects.push({kind:'request_completed',key,result:{ok:true,value:{state:instance.state}}});
      if (request.kind === 'unload' && !instance.call) { this.engine?.terminate(instance.session_id); instance.state='disposed'; this.instances.delete(instance.session_id); }
      return {ok:true,value:undefined};
    }
    return failure('unsupported_operation','Unknown PluginRequest');
  }
  private loaded(instance: Instance, record: Extract<PluginRequest,{kind:'host_response'}>, effects: PluginEffect[]): Result<void> {
    const result=record.result;
    if (!result.ok) { this.finish(instance,result,effects); return {ok:true,value:undefined}; }
    // Platform asset completion must supply byte buffers and manifest verification, never trust guest claims.
    if (!(record?.bytes instanceof Uint8Array) || record.integrity_verified !== true) { const error=failure<JsonValue>('integrity_unverified','Expected manifest-verified module Bytes'); this.finish(instance,error,effects); return {ok:true,value:undefined}; }
    if(instance.expected_bytes!==undefined&&instance.expected_bytes!==record.bytes.length){this.finish(instance,failure('integrity_mismatch','Manifest module byte count differs'),effects);return {ok:true,value:undefined};}
    const inspected=inspect_module(record.bytes,instance.limits); if (!inspected.ok) {this.finish(instance,inspected,effects);return {ok:true,value:undefined};}
    instance.trusted=record.trusted === true;
    if (!instance.trusted && (!this.engine!.hard_interruption_supported || !this.config.engine_options.allow_untrusted)) { const error=failure<JsonValue>('containment_unavailable','Embedded cooperative-only admission requires explicit trusted policy'); this.finish(instance,error,effects);return {ok:true,value:undefined}; }
    instance.package_id=record.package_id ?? instance.interface_id; instance.delivery_mode=record.delivery_mode ?? 'push'; instance.bytes=record.bytes.slice();
    const engine_key={session_id:instance.session_id,request_id:instance.next_call++};
    instance.call={key:engine_key,method:'load'};
    instance.deadline=this.engine!.owns_load_deadline ? undefined : this.clock+instance.limits.deadline_ms;
    const loaded=this.engine!.load({session_id:instance.session_id,key:engine_key,bytes:instance.bytes,limits:instance.limits,grants:instance.grants,delivery_mode:instance.delivery_mode});
    if (!loaded.ok) {instance.call=undefined;this.finish(instance,loaded,effects);return {ok:true,value:undefined};}
    return {ok:true,value:undefined};
  }
  private response_payload(instance:Instance,pending:GuestRequest,response:Extract<PluginRequest,{kind:'host_response'}>):Result<JsonValue>{
    if(!response.result.ok)return response.delivery_state===undefined?response.result:{ok:false,error:{...response.result.error,details:{...response.result.error.details,delivery_state:response.delivery_state}}};
    if(pending.operation!=='asset.read')return response.delivery_state===undefined?response.result:{ok:true,value:{result:response.result.value,delivery_state:response.delivery_state}};
    if(!(response.bytes instanceof Uint8Array)||response.bytes.length>(pending.payload.length as number)||response.integrity_verified!==true)return failure('invalid_asset_result','Expected bounded verified asset Bytes');
    const offset=pending.payload.offset as number,bytes=response.bytes;
    if(pending.payload.encoding==='bytes')return {ok:true,value:{offset,next_offset:offset+bytes.length,bytes:Array.from(bytes)}};
    const decoded=decode_asset_text(bytes);return decoded.ok?{ok:true,value:{offset,next_offset:offset+bytes.length,...decoded.value}}:decoded;
  }
  private queue(instance: Instance,envelope: Json): Result<void> {
    const bytes=encode_json(envelope,instance.limits);if(!bytes.ok)return bytes;
    if(is_record(envelope)&&envelope.request_id===0&&(!Number.isSafeInteger(envelope.sequence)||(envelope.sequence as number)<1||(envelope.sequence as number)>0xffffffff))return failure('invalid_identity','Plugin event sequences exhausted');
    if(instance.events.length>=instance.limits.queue_depth||bytes.value.length>instance.limits.queue_bytes-instance.event_bytes-instance.pending_bytes-instance.staged_bytes){this.count('rejected_admissions');return failure('resource_exhausted','Plugin event queue full');}
    instance.events.push(envelope);instance.event_bytes+=bytes.value.length;this.observe(instance);return {ok:true,value:undefined};
  }
  private reply(instance:Instance,id:number,result:Result<JsonValue>,effects:PluginEffect[]):void {
    const envelope:Json=result.ok?{abi_version:1,request_id:id,ok:true,result:result.value as Json}:{abi_version:1,request_id:id,ok:false,error:{code:result.error.code,message:result.error.message,retryable:result.error.retryable,...(result.error.details?{details:result.error.details}:{})}};
    const pending=instance.pending.get(id);if(pending)instance.pending_bytes-=pending.bytes;instance.pending.delete(id);
    const queued=this.queue(instance,envelope);
    if(!queued.ok)this.finish(instance,queued,effects); // Queue overflow retires scope; never silently lose a terminal result.
  }
  private call(instance:Instance,method:'sc_init'|'sc_on_event'|'sc_shutdown',envelope?:Json):Result<void> {
    if(envelope!==undefined){const encoded=encode_json(envelope,instance.limits);if(!encoded.ok)return encoded;}
    if(instance.call)return failure('invalid_state','Guest already executing');
    if(instance.next_call>0xffffffff)return failure('invalid_identity','Engine call IDs exhausted');
    const key={session_id:instance.session_id,request_id:instance.next_call++};instance.call={key,method};instance.deadline=this.clock+instance.limits.deadline_ms;
    const result=this.engine!.call({session_id:instance.session_id,key,method,envelope});if(!result.ok)instance.call=undefined;return result;
  }
  private pump(instance:Instance,effects:PluginEffect[]):void {
    if(instance.call||instance.retired||instance.state!=='running'||!instance.events.length)return;
    const envelope=instance.events[0];if(envelope===undefined)return;const result=this.call(instance,'sc_on_event',envelope);
    if(!result.ok){this.finish(instance,result,effects);return;}
    instance.call!.delivered_id=(envelope as {request_id?:number}).request_id;
    instance.events.shift();const bytes=encode_json(envelope,instance.limits);if(bytes.ok)instance.event_bytes-=bytes.value.length;
  }
  private settle_load(instance:Instance,result:Result<JsonValue>,effects:PluginEffect[]):void{if(instance.load_settled)return;instance.load_settled=true;effects.push({kind:'request_completed',key:instance.loading_key,result});}
  private finish(instance:Instance,result:Result<JsonValue>,effects:PluginEffect[]):void {
    if(instance.retired)return;
    this.settle_load(instance,result,effects);
    const was_loading=instance.state==='loading';instance.retired=true;instance.state='stopping';instance.grants={...instance.grants,active:false,revision:Math.min(0xffffffff,instance.grants.revision+1)};this.engine?.update_grants(instance.session_id,instance.grants);
    effects.push({kind:'retire_scope',session_id:instance.session_id,pending_keys:[...instance.pending.values()].map(p=>p.key).concat(instance.staged.map(item=>({session_id:instance.session_id,request_id:item.id}))),dialog_ids:[...instance.dialogs].map(id=>`${instance.session_id}:${id}`)});
    instance.pending.clear();instance.pending_bytes=0;instance.staged=[];instance.staged_bytes=0;instance.events=[];instance.event_bytes=0;instance.dialogs.clear();
    if(instance.parent){effects.push({kind:'request_completed',key:instance.parent,result});instance.parent=undefined;}
    if(instance.call){if(this.engine?.terminate(instance.session_id)){instance.call=undefined;instance.state='stopped';instance.bytes=undefined;}else effects.push({kind:'diagnostic',error:{code:'containment_unavailable',message:'Guest is stopping; embedded execution must return before release',retryable:false}});return;}
    if(was_loading||!instance.bytes){this.engine?.terminate(instance.session_id);instance.state='stopped';instance.bytes=undefined;return;}
    const shutdown=this.call(instance,'sc_shutdown');if(!shutdown.ok){this.engine?.terminate(instance.session_id);instance.state='stopped';instance.bytes=undefined;}
  }
  dispose():void {
    if(this.disposed)return;
    // Composition must first dispatch shutdown and drain retirement effects.
    for(const instance of this.instances.values()){instance.retired=true;if(!instance.call||this.engine?.hard_interruption_supported)this.engine?.terminate(instance.session_id);}
    this.engine?.dispose();this.disposed=true;
  }
}
function same_key(a:RequestKey,b:RequestKey):boolean{return a.session_id===b.session_id&&a.request_id===b.request_id;}
/** Fixed factory; execution is explicitly attached by the platform after construction. */
export function create_plugin_service(config:PluginConfig):Result<PluginService> {
  if(Object.entries(config.capability_policy).some(([cap,enabled])=>enabled&&!CAPABILITIES.includes(cap)))return failure('invalid_config','Unknown enabled plugin capability');
  const limits=validate_budgets({module_bytes:config.limits.max_module_bytes,memory_pages:config.limits.max_memory_pages,stack_bytes:config.limits.max_stack_bytes,calls_per_turn:config.limits.max_guest_calls,json_bytes:config.limits.max_event_bytes,queue_depth:config.limits.max_queue_depth,pending_requests:config.limits.max_queue_depth,handles:config.limits.max_handles,asset_bytes:Math.min(1024,config.limits.max_asset_bytes),scene_nodes:config.limits.max_scene_nodes,deadline_ms:config.limits.execution_timeout_ms});
  return limits.ok?{ok:true,value:new SerialPluginService(config,limits.value)}:limits;
}
