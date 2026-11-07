import type { CoreEffect, CoreEvent, MachineEffect, MachineEvent, PluginEffect, PluginEvent, PackageEffect, PackageEvent, Result, JsonValue, Origin, MachineIntent, RequestKey, RuntimeSnapshot, PackageManifest, PluginRequest, ScError, DeliveryState } from '@smoothie-control/contracts';
import { ReadGate } from '../content/read_gate';
import { decode_manifest, normalize_content_path } from '@smoothie-control/core';
import { success, failure, boundary_error } from '../result';
import { key_id, SessionRegistry, type ServiceKind } from './session_registry';
import type { ServiceEvent } from './event_pump';
import type { BrowserApplicationConfig } from './types';
import type { BrowserAuthorizationPolicy } from './authorization_policy';
import type { TransportRegistry } from '../transport/transport_registry';
import type { AudioService } from '../platform/audio_service';
import type { DialogService } from '../platform/dialog_service';
import type { ActivationStore } from '../content/activation_store';
import type { ScreenEditService } from '../content/screen_edit_service';
import type { ActivationRecord } from '../storage/browser_database';
import type { PackageSource } from '../content/source';
interface Candidate {key:RequestKey;revision:string;generation:number;source?:PackageSource;controller:AbortController;resolve:(result:Result<void>)=>void;manifest?:PackageManifest;recovering:boolean;previous?:ActivationRecord;previous_snapshot:RuntimeSnapshot;}
export interface EffectRouterPorts {
 readonly config:BrowserApplicationConfig;readonly registry:SessionRegistry;readonly authorization:BrowserAuthorizationPolicy;readonly transport:TransportRegistry;readonly audio:AudioService;readonly dialogs:DialogService;readonly activations:ActivationStore;readonly screen_edits:ScreenEditService;
 readonly enqueue:(value:ServiceEvent,replace_key?:string)=>Result<void>;readonly snapshot:()=>RuntimeSnapshot;readonly report:(service:string,operation:string,error:ScError,key?:RequestKey)=>void;
 readonly render:(effect:Extract<CoreEffect,{kind:'render'}>)=>void;readonly machine_changed:(effect:Extract<MachineEffect,{kind:'snapshot_changed'}>)=>void;readonly activated:(revision:string,manifest:PackageManifest,signal:AbortSignal)=>Promise<void>;
 readonly prepare_assets?:(revision:string,manifest:PackageManifest)=>Promise<Result<void>>;
 readonly committed?:(revision:string,manifest:PackageManifest)=>void;
 readonly host_completed:(key:RequestKey,result:Result<JsonValue>)=>void;readonly allowed_intents:()=>readonly MachineIntent['kind'][];
 readonly plugin_retired:(session_id:number)=>void;
 /** Host handler for the `set_setting` effect; the browser preview simulates config.yaml persistence here. */
 readonly setting_write?:(key:string,value:JsonValue)=>void;
 readonly plugin_capabilities:(session_id:number,permissions:readonly string[])=>void;
}
/** All effects are routed synchronously in order; async results reenter the pump. */
export class EffectRouter {
 private home_wait?:{revision:string;path:string;resolve:(result:Result<void>)=>void};
 private wait_for_home(revision:string,path:string):Promise<Result<void>>{
  return new Promise(resolve=>{const timer=this.ports.config.window.setTimeout(()=>{if(this.home_wait?.revision===revision){this.home_wait=undefined;resolve(failure('activation_timeout','Selected home did not render.'));}},this.ports.config.limits.request_timeout_ms);this.home_wait={revision,path,resolve:result=>{this.ports.config.window.clearTimeout(timer);this.home_wait=undefined;resolve(result);}};});
 }
 private snapshot_boundary?:string;private snapshot_group=0;
 private manifests=new Map<string,PackageManifest>();private unloading=new Set<string>();private unload_keys=new Map<string,string>();
 private start_owners=new Map<string,string>();private reads=new ReadGate();private active_revision?:string;private pending_starts=new Map<string,{key:RequestKey;request:Extract<PluginRequest,{kind:'start'}>}>();private plugin_dialogs=new Map<string,{key:RequestKey;session_id:number;action_key:RequestKey}>();private deferred_dialog_actions=new Set<string>();private selection_controller?:AbortController;private selection_source?:PackageSource;private candidate?:Candidate;private jobs=new Set<Promise<void>>();private controllers=new Map<string,AbortController>();private closed=false;private plugin_sessions=new Map<number,{plugin_id:string;package_revision:string;permissions:readonly string[];release:()=>void}>();private plugin_loads=new Map<string,{plugin_id:string;package_revision:string;permissions:readonly string[]}>();
 constructor(private readonly ports:EffectRouterPorts){}
 private now():number{return this.ports.config.now_ms();}
 private enqueue(value:ServiceEvent,replace_key?:string):void{const result=this.ports.enqueue(value,replace_key);if(!result.ok)this.ports.report(value.service,'enqueue',result.error,'key'in value.event?value.event.key:undefined);}
 private task(operation:string,key:RequestKey|undefined,run:()=>Promise<void>,failed?:(error:ScError)=>void):void{const promise=run().catch(error=>{const translated=boundary_error(error,operation);this.ports.report('platform',operation,translated,key);if(failed)failed(translated);}).finally(()=>this.jobs.delete(promise));this.jobs.add(promise);}
 private controller(service:ServiceKind,key:RequestKey):AbortController{const controller=new AbortController();this.controllers.set(service+':'+key_id(key),controller);return controller;}
 private release_controller(service:ServiceKind,key:RequestKey):void{this.controllers.delete(service+':'+key_id(key));}
 core(effect:CoreEffect):void{
  try{this.core_effect(effect);}catch(error){
   const translated=boundary_error(error,'Route core '+effect.kind);if(effect.kind==='render')this.home_wait?.resolve({ok:false,error:translated});this.ports.report('platform',effect.kind,translated,'key'in effect&&effect.kind!=='setting_write'?effect.key:undefined);
   if(effect.kind==='read_content')this.enqueue({service:'core',event:{kind:'content_failed',key:effect.key,error:translated,now_ms:this.now()}});
   else if(effect.kind==='machine_request'){this.cancel('core',effect.key);this.enqueue({service:'core',event:{kind:'machine_completed',key:effect.key,result:{ok:false,error:translated},delivery_state:'not_sent',now_ms:this.now()}});}
   else if(effect.kind==='plugin_request'){this.cancel('core',effect.key);this.enqueue({service:'core',event:{kind:'plugin_finished',key:effect.key,result:{ok:false,error:translated},now_ms:this.now()}});}
   else if(effect.kind==='sound_request')this.enqueue({service:'core',event:{kind:'sound_completed',key:effect.key,result:{ok:false,error:translated},now_ms:this.now()}});
   else if(effect.kind==='platform_dialog')this.enqueue({service:'core',event:{kind:'dialog_failed',key:effect.key,dialog_id:effect.dialog.id,error:translated,now_ms:this.now()}});
   else if(effect.kind==='screen_edit')this.enqueue({service:'core',event:{kind:'screen_edit_completed',key:effect.key,result:{ok:false,error:translated},now_ms:this.now()}});
  }
 }
 private core_effect(effect:CoreEffect):void{
  const p=this.ports;
  switch(effect.kind){
   case 'diagnostic':{p.report('core','dispatch',effect.error);const waiting=this.home_wait;if(waiting&&p.snapshot().package_revision===waiting.revision)waiting.resolve({ok:false,error:effect.error});return;}
   case 'render':{const snapshot=p.snapshot();const revision=snapshot.package_revision;if(revision&&revision!==this.active_revision)this.adopt_revision(revision);p.render(effect);const waiting=this.home_wait;if(waiting&&waiting.revision===revision&&waiting.path===snapshot.screen_path)waiting.resolve(success(undefined));return;}
   case 'read_content':{const controller=this.controller('core',effect.key);const release=p.config.repository.pin(effect.package_revision);this.task('read_content',effect.key,async()=>{try{const result=await p.config.repository.read(effect.package_revision,effect.path,effect.max_bytes,controller.signal);if(controller.signal.aborted||this.closed)return;if(!result.ok&&this.home_wait?.revision===effect.package_revision)this.home_wait.resolve(result);this.enqueue({service:'core',event:result.ok?{kind:'content_loaded',key:effect.key,path:effect.path,bytes:result.value,now_ms:this.now()}:{kind:'content_failed',key:effect.key,error:result.error,now_ms:this.now()}});}finally{release();this.release_controller('core',effect.key);}},error=>this.enqueue({service:'core',event:{kind:'content_failed',key:effect.key,error,now_ms:this.now()}}));return;}
   case 'screen_edit':{const controller=this.controller('core',effect.key);this.task('screen_edit',effect.key,async()=>{try{const result=await p.screen_edits.apply({base_revision:effect.base_revision,path:effect.path,customization:effect.customization});if(controller.signal.aborted||this.closed)return;this.enqueue({service:'core',event:{kind:'screen_edit_completed',key:effect.key,result,now_ms:this.now()}});}finally{this.release_controller('core',effect.key);}},error=>this.enqueue({service:'core',event:{kind:'screen_edit_completed',key:effect.key,result:{ok:false,error},now_ms:this.now()}}));return;}
   case 'machine_request':this.machine_request('core',effect.key,effect.intent);return;
   case 'plugin_request':{
    const request=effect.request;
    if(request.kind==='event'&&request.event&&typeof request.event==='object'&&!Array.isArray(request.event)&&'kind'in request.event&&request.event.kind==='retire'){this.retire_plugin(request.session_id);return;}
    const child=p.registry.route('core',effect.key,'plugin');if(!child.ok){this.enqueue({service:'core',event:{kind:'plugin_finished',key:effect.key,result:child,now_ms:this.now()}});return;}
    if(request.kind==='start')this.start_owners.set(key_id(child.value),request.plugin_id);
    if(request.kind==='start'&&![...this.plugin_sessions.values()].some(owner=>owner.plugin_id===request.plugin_id&&owner.package_revision===p.snapshot().package_revision)){
     if([...this.plugin_loads.values()].some(owner=>owner.plugin_id===request.plugin_id)){this.plugin({kind:'request_completed',key:child.value,result:failure('plugin_busy','This declared plugin is already loading. Retry explicitly after its current request finishes.')});return;}
     const revision=p.snapshot().package_revision;const manifest=revision?this.manifests.get(revision):undefined;const declaration=manifest?.plugins?.find(plugin=>plugin.id===request.plugin_id);
     if(!declaration||!revision){this.plugin({kind:'request_completed',key:child.value,result:failure('undeclared_plugin','Selected package does not declare this plugin.',false)});return;}
     const load_key=p.registry.allocate();if(!load_key.ok){this.plugin({kind:'request_completed',key:child.value,result:load_key});return;}
     this.pending_starts.set(key_id(load_key.value),{key:child.value,request:request});this.plugin_loads.set(key_id(load_key.value),{plugin_id:declaration.id,package_revision:revision,permissions:declaration.permissions});
     this.enqueue({service:'plugin',event:{kind:'request',key:load_key.value,request:{kind:'load',plugin_id:declaration.id,asset:{package_revision:revision,path:declaration.wasm_path},permissions:declaration.permissions,declared_limits:declaration.limits,manifest_digest:manifest?.files.find(file=>file.path===declaration.wasm_path)?.sha256,byte_length:manifest?.files.find(file=>file.path===declaration.wasm_path)?.byte_length,package_id:manifest?.package_id,trusted:false},now_ms:this.now()}});return;
    }
    if(request.kind==='load')this.plugin_loads.set(key_id(child.value),{plugin_id:request.plugin_id,package_revision:request.asset.package_revision,permissions:request.permissions});
    this.enqueue({service:'plugin',event:{kind:'request',key:child.value,request:request,now_ms:this.now()}});return;
   }
   case 'sound_request':this.sound('core',effect.key,effect.request.asset?{package_revision:effect.request.package_revision,path:effect.request.asset}:undefined,effect.request.tone);return;
   case 'platform_dialog':{const plugin_dialog=this.plugin_dialogs.get(effect.dialog.id);if(plugin_dialog){const attached=p.registry.attach('plugin',plugin_dialog.key,'core',effect.key,plugin_dialog.session_id);if(!attached.ok){this.plugin_response(plugin_dialog.key,attached);this.enqueue({service:'core',event:{kind:'dialog_failed',key:effect.key,dialog_id:effect.dialog.id,error:attached.error,now_ms:this.now()}});return;}}const controller=this.controller('core',effect.key);const abort=():void=>p.dialogs.cancel(effect.key);controller.signal.addEventListener('abort',abort,{once:true});this.task('dialog',effect.key,async()=>{try{const result=await p.dialogs.show(effect.key,effect.dialog);if(this.closed||controller.signal.aborted)return;this.enqueue({service:'core',event:result.ok?{kind:'dialog_result',key:effect.key,dialog_id:effect.dialog.id,result:result.value,now_ms:this.now()}:{kind:'dialog_failed',key:effect.key,dialog_id:effect.dialog.id,error:result.error,now_ms:this.now()}});}finally{controller.signal.removeEventListener('abort',abort);this.release_controller('core',effect.key);}},error=>{this.enqueue({service:'core',event:{kind:'dialog_failed',key:effect.key,dialog_id:effect.dialog.id,error,now_ms:this.now()}});});return;}
   case 'cancel':this.cancel('core',effect.key);return;
   case 'setting_write':{if(p.setting_write)p.setting_write(effect.key,effect.value);else p.report('platform','setting_write',{code:'unsupported',message:'This host does not persist settings; the value is kept for this session only.',retryable:false});return;}
   case 'request_completed':{this.controllers.get('core:'+key_id(effect.key))?.abort();this.release_controller('core',effect.key);const route=p.registry.settle('core',effect.key);if(this.deferred_dialog_actions.delete(key_id(effect.key))){if(!effect.result.ok&&route?.service_kind==='plugin'){for(const [id,dialog]of this.plugin_dialogs)if(key_id(dialog.action_key)===key_id(effect.key))this.plugin_dialogs.delete(id);this.plugin_response(route.origin_key,effect.result);}return;}if(route?.service_kind==='plugin'){for(const [id,dialog]of this.plugin_dialogs)if(key_id(dialog.key)===key_id(route.origin_key))this.plugin_dialogs.delete(id);this.plugin_response(route.origin_key,effect.result);}return;}
   case 'plugin_input':{if(!this.plugin_sessions.has(effect.plugin_session_id))return;const key=p.registry.allocate();if(!key.ok){p.report('plugin','input',key.error);return;}this.enqueue({service:'plugin',event:{kind:'request',key:key.value,request:{kind:'event',session_id:effect.plugin_session_id,event:effect.event,scene_revision:effect.scene_revision},now_ms:this.now()}});return;}
  }
 }
 machine(effect:MachineEffect):void{
  const p=this.ports;
  switch(effect.kind){
   case 'diagnostic':p.report('machine','dispatch',effect.error);return;
   case 'snapshot_changed':{const boundary=JSON.stringify([effect.snapshot.session_id,effect.snapshot.connection_state,effect.snapshot.machine_state,effect.snapshot.capabilities,effect.snapshot.alarms]);if(boundary!==this.snapshot_boundary){this.snapshot_boundary=boundary;this.snapshot_group++;}const replace_key='machine_snapshot:'+this.snapshot_group;p.machine_changed(effect);this.enqueue({service:'core',event:{kind:'machine_snapshot',snapshot:effect.snapshot,now_ms:this.now()}},replace_key);this.broadcast_machine(effect.snapshot,replace_key);return;}
   case 'request_completed':{const route=p.registry.settle('machine',effect.key);if(!route){p.report('machine','late_completion',{code:'retired_completion',message:'Machine completion has no live host owner; its delivery record remains diagnostic.',retryable:false},effect.key);return;}
    if(route.service_kind==='core')this.enqueue({service:'core',event:{kind:'machine_completed',key:route.origin_key,result:effect.result,delivery_state:effect.delivery_state,now_ms:this.now()}});
    else if(route.service_kind==='plugin')this.plugin_response(route.origin_key,effect.result,effect.delivery_state);
    else p.host_completed(route.origin_key,effect.result);return;
   }
   case 'open_transport':case 'write_bytes':case 'http_request':case 'websocket_send':case 'close_transport':this.task(effect.kind,effect.key,async()=>{try{await p.transport.route(effect);}catch(error){this.enqueue({service:'machine',event:{kind:'transport_error',key:effect.key,error:boundary_error(error,'Execute machine transport effect'),delivery_state:effect.kind==='open_transport'?'not_sent':'outcome_unknown',now_ms:this.now()}});}});return;
  }
 }
 plugin(effect:PluginEffect):void{
  const p=this.ports;
  switch(effect.kind){
   case 'diagnostic':p.report('plugin','dispatch',effect.error);return;
   case 'execute_guest':this.enqueue({service:'plugin',event:{kind:'execution_trapped',key:effect.key,error:{code:'engine_routing',message:'Plugin service emitted a private engine effect through the public host boundary.',retryable:false},now_ms:this.now()}});return;
   case 'terminate_guest':p.report('plugin','engine_routing',{code:'engine_routing',message:'Plugin termination must be handled by the attached package-owned Worker engine.',retryable:false});return;
   case 'read_plugin_asset':this.read_plugin_asset(effect);return;
   case 'scene_changed':if(!this.plugin_sessions.has(effect.session_id)){if(effect.key)this.plugin_response(effect.key,failure('retired_session','Plugin scene owner retired.',false));return;}if(effect.key)this.plugin_core(effect.key,effect.session_id,{kind:'plugin_scene',session_id:effect.session_id,screen:effect.screen,key:effect.key,scene_revision:effect.scene_revision,now_ms:this.now()});else p.report('plugin','scene_adoption',{code:'missing_request_key',message:'Plugin scene has no completion key.',retryable:false});return;
   case 'core_action':this.plugin_core(effect.key,effect.session_id,{kind:'plugin_action',key:effect.key,plugin_session_id:effect.session_id,action:effect.action,now_ms:this.now()});return;
   case 'state_request':this.plugin_core(effect.key,effect.session_id,{kind:'plugin_state_request',key:effect.key,plugin_session_id:effect.session_id,operation:effect.operation,state_key:effect.state_key,...(effect.value===undefined?{}:{value:effect.value}),now_ms:this.now()});return;
   case 'machine_request':this.machine_request('plugin',effect.key,effect.intent,effect.key.session_id);return;
   case 'sound_request':this.sound('plugin',effect.key,effect.asset,effect.tone);return;
   case 'dialog_request':this.plugin_core(effect.key,effect.key.session_id,{kind:'plugin_action',key:effect.key,plugin_session_id:effect.key.session_id,action:{kind:'show_dialog',dialog:effect.dialog},now_ms:this.now()});return;
   case 'retire_scope':{
    const owner=this.plugin_sessions.get(effect.session_id);owner?.release();this.plugin_sessions.delete(effect.session_id);p.plugin_retired(effect.session_id);if(owner)this.unload(owner.plugin_id);p.authorization.revoke_session('plugin',effect.session_id);p.dialogs.cancel_ids(effect.dialog_ids);
    for(const key of effect.pending_keys)this.cancel('plugin',key);
    for(const route of p.registry.retire_plugin(effect.session_id))if(route.child_service==='machine')this.enqueue({service:'machine',event:{kind:'cancel_request',key:route.child_key,now_ms:this.now()}});
    this.enqueue({service:'core',event:{kind:'plugin_scope_retired',plugin_session_id:effect.session_id,reason:'Plugin owner retired',now_ms:this.now()}});return;
   }
   case 'request_completed':{
    const unloaded=this.unload_keys.get(key_id(effect.key));if(unloaded){this.unload_keys.delete(key_id(effect.key));this.unloading.delete(unloaded);if(!effect.result.ok)p.report('plugin','unload',effect.result.error,effect.key);return;}
    const pending_start=this.pending_starts.get(key_id(effect.key));this.pending_starts.delete(key_id(effect.key));
    const loading=this.plugin_loads.get(key_id(effect.key));
    if(loading){this.plugin_loads.delete(key_id(effect.key));if(!effect.result.ok&&!([...this.plugin_sessions.values()].some(owner=>owner.plugin_id===loading.plugin_id)))this.unload(loading.plugin_id);if(effect.result.ok&&effect.result.value&&typeof effect.result.value==='object'&&!Array.isArray(effect.result.value)){const session_id=(effect.result.value as Readonly<Record<string,JsonValue>>).session_id;if(typeof session_id==='number'){this.plugin_sessions.set(session_id,{...loading,release:p.config.repository.pin(loading.package_revision)});p.plugin_capabilities(session_id,loading.permissions);}}}
    if(pending_start){if(effect.result.ok)this.enqueue({service:'plugin',event:{kind:'request',key:pending_start.key,request:pending_start.request,now_ms:this.now()}});else this.plugin({kind:'request_completed',key:pending_start.key,result:effect.result});return;}
    this.start_owners.delete(key_id(effect.key));const route=p.registry.settle('plugin',effect.key);if(route?.service_kind==='core')this.enqueue({service:'core',event:{kind:'plugin_finished',key:route.origin_key,result:effect.result,now_ms:this.now()}});return;
   }
  }
 }
 private plugin_core(key:RequestKey,session_id:number,event:CoreEvent):void{
  if(!this.plugin_sessions.has(session_id)){this.plugin_response(key,failure('retired_session','Plugin owner is not live.',false));return;}
  const routed=this.ports.registry.route('plugin',key,'core',session_id);if(!routed.ok){this.plugin_response(key,routed);return;}
  // Every forwarded core event here has a key. Preserve all other canonical fields.
  if(event.kind==='plugin_action'&&event.action.kind==='show_dialog'){this.plugin_dialogs.set(event.action.dialog.id,{key,session_id,action_key:routed.value});this.deferred_dialog_actions.add(key_id(routed.value));}
  if('key'in event)this.enqueue({service:'core',event:{...event,key:routed.value}});
 }
 machine_request(service:'core'|'plugin'|'platform',key:RequestKey,intent:MachineIntent,plugin_session_id?:number):void{
  const p=this.ports;const snapshot=p.snapshot();let origin:Origin;
  if(service==='core'){if(snapshot.shutdown||!snapshot.screen_instance_id||key.session_id!==snapshot.session_id){this.enqueue({service:'core',event:{kind:'machine_completed',key,result:failure('retired_session','Screen owner retired.',false),delivery_state:'not_sent',now_ms:this.now()}});return;}origin={service:'core',session_id:snapshot.session_id,screen_instance_id:snapshot.screen_instance_id};}
  else if(service==='plugin'){const owner=plugin_session_id===undefined?undefined:this.plugin_sessions.get(plugin_session_id);if(!owner){this.plugin_response(key,failure('retired_session','Plugin owner retired.',false),'not_sent');return;}origin={service:'plugin',session_id:plugin_session_id??key.session_id,plugin_id:owner.plugin_id};}
  else origin={service:'platform',session_id:key.session_id};
  const child=p.registry.route(service,key,'machine',plugin_session_id);if(!child.ok){if(service==='platform')p.host_completed(key,child);else if(service==='plugin')this.plugin_response(key,child,'not_sent');else this.enqueue({service:'core',event:{kind:'machine_completed',key,result:child,delivery_state:'not_sent',now_ms:this.now()}});return;}
  const kinds:readonly MachineIntent['kind'][]=service==='platform'?(intent.kind==='query'&&intent.query_kind==='machine_config'?['query']:['connect','disconnect']):p.allowed_intents();const grant=p.authorization.mint(origin,kinds,this.now()+30000);
  if(!grant.ok){this.machine({kind:'request_completed',key:child.value,result:grant,delivery_state:'not_sent'});return;}
  const grant_ref=grant.value;p.registry.own('machine',child.value,()=>p.authorization.revoke(grant_ref));
  this.enqueue({service:'machine',event:{kind:'request',request:{key:child.value,intent,origin,grant_ref},now_ms:this.now()}});
 }
 private plugin_response(key:RequestKey,result:Result<JsonValue>,delivery_state?:DeliveryState):void{const event_key=this.ports.registry.allocate();if(!event_key.ok){this.ports.report('plugin','host_response',event_key.error,key);return;}this.enqueue({service:'plugin',event:{kind:'request',key:event_key.value,request:{kind:'host_response',key,result,...(delivery_state?{delivery_state}:{})},now_ms:this.now()}});}
 private sound(service:'core'|'plugin',key:RequestKey,asset:Parameters<AudioService['play']>[0]['asset'],tone:Parameters<AudioService['play']>[0]['tone']):void{
  const controller=this.controller(service,key);this.task('sound',key,async()=>{try{const result=await this.ports.audio.play({id:service+':'+key_id(key),asset,tone,signal:controller.signal});if(this.closed||controller.signal.aborted)return;if(service==='core')this.enqueue({service:'core',event:{kind:'sound_completed',key,result,now_ms:this.now()}});else this.plugin_response(key,result);}finally{this.release_controller(service,key);}},error=>{if(service==='core')this.enqueue({service:'core',event:{kind:'sound_completed',key,result:{ok:false,error},now_ms:this.now()}});else this.plugin_response(key,{ok:false,error});});
 }
 private read_plugin_asset(effect:Extract<PluginEffect,{kind:'read_plugin_asset'}>):void{
  const controller=this.controller('plugin',effect.key);const release=this.ports.config.repository.pin(effect.asset.package_revision);
  this.task('plugin_asset',effect.key,async()=>{let release_slot:(()=>void)|undefined;try{const slot=await this.reads.enter(controller.signal);if(!slot.ok){if(!controller.signal.aborted)this.plugin_response(effect.key,slot);return;}release_slot=slot.value;
   const result=effect.offset!==undefined?await this.ports.config.repository.read_slice(effect.asset.package_revision,effect.asset.path,effect.offset,effect.max_bytes,controller.signal):await this.ports.config.repository.read(effect.asset.package_revision,effect.asset.path,effect.max_bytes,controller.signal);if(controller.signal.aborted||this.closed)return;
   const metadata=await this.ports.config.repository.revision(effect.asset.package_revision);if(!result.ok){this.plugin_response(effect.key,result);return;}if(!metadata.ok){this.plugin_response(effect.key,metadata);return;}
   const event_key=this.ports.registry.allocate();if(!event_key.ok){this.plugin_response(effect.key,event_key);return;}
   // Bytes stay outside JsonValue. Integrity is local verification, never publisher trust.
   const request={kind:'host_response' as const,key:effect.key,result:success<JsonValue>(null),bytes:result.value,integrity_verified:true,trusted:false,package_id:metadata.value.plan?.package_id??effect.asset.package_revision};
   this.enqueue({service:'plugin',event:{kind:'request',key:event_key.value,request,now_ms:this.now()}});
  }finally{release_slot?.();release();this.release_controller('plugin',effect.key);}},error=>this.plugin_response(effect.key,{ok:false,error}));
 }
 private broadcast_machine(snapshot:Extract<MachineEffect,{kind:'snapshot_changed'}>['snapshot'],replace_key:string):void{
  const measurement=(value:Extract<MachineEffect,{kind:'snapshot_changed'}>['snapshot']['axes'][string]):JsonValue=>({value:value.value,unit:value.unit,observed_at:value.observed_at,validity:value.validity});
  const measurements=(values:typeof snapshot.axes):JsonValue=>Object.fromEntries(Object.entries(values).map(([id,value])=>[id,measurement(value)]));
  const event:JsonValue={kind:'machine_snapshot',session_id:snapshot.session_id,connection_state:snapshot.connection_state,machine_state:snapshot.machine_state,timestamp:snapshot.timestamp,capabilities:{...snapshot.capabilities},axes:measurements(snapshot.axes),...(snapshot.machine_axes?{machine_axes:measurements(snapshot.machine_axes)}:{}),...(snapshot.work_axes?{work_axes:measurements(snapshot.work_axes)}:{}),...(snapshot.homed?{homed:{...snapshot.homed}}:{}),...(snapshot.endstops?{endstops:{...snapshot.endstops}}:{}),outputs:measurements(snapshot.outputs),temperatures:measurements(snapshot.temperatures),job:{state:snapshot.job.state,...(snapshot.job.path?{path:snapshot.job.path}:{}),...(snapshot.job.progress?{progress:measurement(snapshot.job.progress)}:{})},alarms:snapshot.alarms.map(alarm=>({code:alarm.code,message:alarm.message}))};
  for(const [session_id,owner]of this.plugin_sessions){this.ports.plugin_capabilities(session_id,owner.permissions);if(!owner.permissions.includes('machine.observe'))continue;const key=this.ports.registry.allocate();if(!key.ok){this.ports.report('plugin','snapshot',key.error);return;}this.enqueue({service:'plugin',event:{kind:'request',key:key.value,request:{kind:'event',session_id,event},now_ms:this.now()}},replace_key+':plugin:'+session_id);}
 }
 package(effect:PackageEffect):void{
  const candidate=this.candidate;const p=this.ports;if(effect.kind==='diagnostic'){p.report('package','dispatch',effect.error);return;}if(!candidate||key_id(candidate.key)!==key_id(effect.key))return;
  switch(effect.kind){
   case 'inspect_file':this.task('inspect_file',effect.key,async()=>{const slot=await this.reads.enter(candidate.controller.signal);if(!slot.ok){if(!candidate.controller.signal.aborted)this.enqueue({service:'package',event:{kind:'inspection_failed',key:effect.key,path:effect.path,error:slot.error,now_ms:this.now()}});return;}try{let result:Result<Uint8Array>;if(candidate.recovering)result=await p.config.repository.read(candidate.revision,effect.path,effect.max_bytes,candidate.controller.signal);else if(candidate.source)result=await candidate.source.read(effect.path,effect.max_bytes,candidate.controller.signal);else result=failure('missing_source','Package source is unavailable.',false);
    if(candidate.controller.signal.aborted||this.candidate!==candidate)return;
    if(!result.ok){this.enqueue({service:'package',event:{kind:'inspection_failed',key:effect.key,path:effect.path,error:result.error,now_ms:this.now()}});return;}
    const stored=candidate.recovering?success({bytes:result.value,sha256:await p.config.repository.digest(result.value)}):await p.config.repository.store_file(candidate.revision,effect.path,result.value);
    if(!stored.ok){this.enqueue({service:'package',event:{kind:'inspection_failed',key:effect.key,path:effect.path,error:stored.error,now_ms:this.now()}});return;}
    this.enqueue({service:'package',event:{kind:'file_inspected',key:effect.key,path:effect.path,byte_length:stored.value.bytes.byteLength,sha256:stored.value.sha256,...(effect.include_document_bytes?{document_bytes:stored.value.bytes}:{}),now_ms:this.now()}});
   }finally{slot.value();}},error=>this.enqueue({service:'package',event:{kind:'inspection_failed',key:effect.key,path:effect.path,error,now_ms:this.now()}}));return;
   case 'publish':this.task('publish',effect.key,async()=>{const result=candidate.recovering?success(undefined):await p.activations.publish(effect.plan,candidate.generation);if(candidate.controller.signal.aborted||this.candidate!==candidate)return;this.enqueue({service:'package',event:{kind:'publication_result',key:effect.key,result,now_ms:this.now()}});},error=>this.enqueue({service:'package',event:{kind:'publication_result',key:effect.key,result:{ok:false,error},now_ms:this.now()}}));return;
   case 'activation_completed':{
    const finish=(result:Result<void>):void=>{candidate.controller.abort();if(this.candidate===candidate)this.candidate=undefined;this.selection_controller=undefined;this.selection_source=undefined;candidate.source?.dispose();candidate.resolve(result);};
    if(!effect.result.ok){finish(effect.result);return;}const manifest=candidate.manifest;if(!manifest){finish(failure('missing_manifest','Activation has no decoded manifest.',false));return;}
    const rollback=async(error:ScError):Promise<void>=>{
     const restored=await p.activations.restore_selection(candidate.revision,candidate.previous,candidate.previous?.revision===candidate.revision?candidate.generation:candidate.generation+1);
     if(!restored.ok){finish(restored);return;}
     if(this.closed){finish({ok:false,error});return;}
     const old_revision=candidate.previous_snapshot.package_revision;const old_manifest=old_revision?this.manifests.get(old_revision):undefined;
     if(old_revision&&old_manifest){await p.activated(old_revision,old_manifest,new AbortController().signal);const home=this.wait_for_home(old_revision,candidate.previous_snapshot.screen_path??old_manifest.entry_screen);const queued=p.enqueue({service:'core',event:{kind:'start',package_revision:old_revision,entry_screen:candidate.previous_snapshot.screen_path??old_manifest.entry_screen,now_ms:this.now()}});if(!queued.ok)this.home_wait?.resolve(queued);const visible=await home;if(!visible.ok){finish(visible);return;}}
     finish({ok:false,error});
    };
    this.task('activate_runtime',effect.key,async()=>{
     if(candidate.recovering){const selected=await p.activations.select_existing(candidate.revision,candidate.generation);if(!selected.ok){finish(selected);return;}}
     const assets=await p.prepare_assets?.(candidate.revision,manifest);if(assets&&!assets.ok){await rollback(assets.error);return;}
     await p.activated(candidate.revision,manifest,candidate.controller.signal);
     if(this.closed||candidate.controller.signal.aborted){await rollback({code:'cancelled',message:'Runtime activation retired.',retryable:true});return;}
     this.manifests.set(candidate.revision,manifest);
     const home=this.wait_for_home(candidate.revision,manifest.entry_screen);
     const accepted=p.enqueue({service:'core',event:{kind:'start',package_revision:candidate.revision,entry_screen:manifest.entry_screen,now_ms:this.now()}});
     if(!accepted.ok)this.home_wait?.resolve(accepted);
     const visible=await home;if(!visible.ok){await rollback(visible.error);return;}
     for(const revision of this.manifests.keys())if(revision!==candidate.revision)this.manifests.delete(revision);
     p.committed?.(candidate.revision,manifest);finish(success(undefined));
    },error=>{this.task('rollback_activation',effect.key,()=>rollback(error),rollback_error=>finish({ok:false,error:rollback_error}));});return;
   }
  }
 }
 async select(selection:{source?:PackageSource;revision:string;stored:boolean}):Promise<Result<void>>{
  if(this.closed)return failure('disposed','Browser application is closed.',false);if(this.candidate)return failure('package_busy','Another package selection is being validated.');
  const key=this.ports.registry.allocate();if(!key.ok)return key;const current=await this.ports.activations.current();if(!current.ok)return current;const controller=new AbortController();this.selection_controller=controller;this.selection_source=selection.source;
  const reject=(result:Result<void>):Result<void>=>{controller.abort();if(this.selection_controller===controller){this.selection_controller=undefined;this.selection_source=undefined;}selection.source?.dispose();return result;};
  try{
  let selected_paths:Set<string>|undefined;
  if(selection.source){const listed=await selection.source.paths(controller.signal);if(!listed.ok)return reject(listed);if(listed.value.length>this.ports.config.package_limits.max_files)return reject(failure('file_limit','Selected package inventory exceeds host limits.',false));const folded=new Set<string>();selected_paths=new Set();for(const path of listed.value){const normalized=normalize_content_path(path);if(!normalized.ok)return reject(normalized);const key=normalized.value.toLocaleLowerCase('en-US');if(folded.has(key))return reject(failure('path_collision','Selected inventory has duplicate or case-colliding paths.',false));folded.add(key);selected_paths.add(normalized.value);}if(!selected_paths.has('package.yaml'))return reject(failure('missing_manifest','Selected package must include package.yaml at its root.',false));}
  const manifest=selection.stored?await this.ports.config.repository.revision(selection.revision):undefined;
  const bytes:Result<Uint8Array>=selection.stored?(manifest?.ok?success(manifest.value.manifest_bytes):failure('missing_revision','Stored revision is missing.',false)):selection.source?await selection.source.read('package.yaml',this.ports.config.limits.max_document_bytes,controller.signal):failure('missing_source','Package source missing.',false);
  if(controller.signal.aborted||this.closed)return reject(failure('cancelled','Package selection retired.'));
  if(!bytes.ok)return reject(bytes);const decoded=decode_manifest(bytes.value,this.ports.config.limits);if(!decoded.ok)return reject(decoded);
  if(selection.source?.inventory==='complete'&&selected_paths&&decoded.value.files.some(file=>!selected_paths.has(file.path)))return reject(failure('missing_file','Manifest lists a file outside the selected inventory.',false));
  if(!selection.stored){const staged=await this.ports.config.repository.stage(selection.revision,bytes.value);if(!staged.ok)return reject(staged);}
  let complete_selection!:(result:Result<void>)=>void;const result=new Promise<Result<void>>(resolve=>{complete_selection=resolve;});const candidate={key:key.value,revision:selection.revision,generation:current.value?.generation??0,source:selection.source,controller,resolve:complete_selection,manifest:decoded.value,recovering:selection.stored,previous:current.value,previous_snapshot:this.ports.snapshot()};this.candidate=candidate;
  const event:PackageEvent=selection.stored?{kind:'recover',key:key.value,revision:selection.revision,manifest_bytes:bytes.value,publication_verified:manifest?.ok===true&&manifest.value.state==='active',now_ms:this.now()}:{kind:'begin',key:key.value,revision:selection.revision,previous_revision:current.value?.revision,manifest_bytes:bytes.value,now_ms:this.now()};
  const accepted=this.ports.enqueue({service:'package',event});if(!accepted.ok){candidate.resolve(accepted);this.candidate=undefined;reject(accepted);}return result;
  }catch(error){return reject({ok:false,error:boundary_error(error,'Select package source')});}
 }
 private adopt_revision(revision:string):void{
  for(const [session_id,owner]of this.plugin_sessions)if(owner.package_revision!==revision)this.retire_plugin(session_id);
  for(const [id,owner]of this.plugin_loads){if(owner.package_revision===revision)continue;const pending=this.pending_starts.get(id);this.pending_starts.delete(id);this.plugin_loads.delete(id);this.controllers.get('plugin:'+id)?.abort();this.unload(owner.plugin_id);if(pending)this.plugin({kind:'request_completed',key:pending.key,result:failure('retired_package','Plugin package owner retired.',false)});}
  this.active_revision=revision;
 }
 private unload(plugin_id:string):void{
  if(this.unloading.has(plugin_id))return;const key=this.ports.registry.allocate();
  if(!key.ok){this.ports.report('plugin','unload',key.error);return;}
  this.unloading.add(plugin_id);this.unload_keys.set(key_id(key.value),plugin_id);
  this.enqueue({service:'plugin',event:{kind:'request',key:key.value,request:{kind:'unload',plugin_id},now_ms:this.now()}});
 }
 private retire_plugin(session_id:number):void{const owner=this.plugin_sessions.get(session_id);if(owner)this.unload(owner.plugin_id);}
 cancel(service:ServiceKind,key:RequestKey):void{
  this.controllers.get(service+':'+key_id(key))?.abort();this.ports.audio.cancel(service+':'+key_id(key));this.ports.dialogs.cancel(key);
  for(const route of this.ports.registry.cancel_origin(service,key)){
   if(route.child_service==='machine')this.enqueue({service:'machine',event:{kind:'cancel_request',key:route.child_key,now_ms:this.now()}});
   if(route.child_service!=='plugin')continue;
   const plugin_id=this.start_owners.get(key_id(route.child_key));this.start_owners.delete(key_id(route.child_key));
   for(const [load_id,pending]of this.pending_starts){if(key_id(pending.key)!==key_id(route.child_key))continue;this.pending_starts.delete(load_id);this.plugin_loads.delete(load_id);this.controllers.get('plugin:'+load_id)?.abort();}
   if(plugin_id)this.unload(plugin_id);
  }
 }
 dispatch_failed(value:ServiceEvent,error:ScError):void{
  this.ports.report(value.service,'dispatch',error,'key'in value.event?value.event.key:undefined);
  if(value.service==='package'&&this.candidate){this.candidate.controller.abort();this.candidate.resolve({ok:false,error});this.candidate.source?.dispose();const failed_key=this.candidate.key;this.candidate=undefined;this.selection_controller=undefined;this.selection_source=undefined;this.enqueue({service:'package',event:{kind:'abort',key:failed_key,now_ms:this.now()}});}
  if(value.service==='machine'&&value.event.kind==='request')this.machine({kind:'request_completed',key:value.event.request.key,result:{ok:false,error},delivery_state:'not_sent'});
  if(value.service==='plugin'&&value.event.kind==='request'&&value.event.request.kind!=='host_response')this.plugin({kind:'request_completed',key:value.event.key,result:{ok:false,error}});
  if(value.service==='core'&&'key'in value.event&&value.event.key)this.core({kind:'request_completed',key:value.event.key,result:{ok:false,error}});
 }
 async dispose():Promise<void>{this.closed=true;this.home_wait?.resolve(failure('cancelled','Application closed before home presentation.'));this.reads.dispose();this.selection_controller?.abort();this.selection_source?.dispose();this.selection_controller=undefined;this.selection_source=undefined;const candidate=this.candidate;this.candidate=undefined;if(candidate){candidate.controller.abort();candidate.source?.dispose();candidate.resolve(failure('cancelled','Package selection cancelled on shutdown.'));}for(const controller of this.controllers.values())controller.abort();this.controllers.clear();for(const owner of this.plugin_sessions.values())owner.release();this.plugin_sessions.clear();this.plugin_loads.clear();this.manifests.clear();this.unloading.clear();this.unload_keys.clear();this.pending_starts.clear();this.start_owners.clear();this.plugin_dialogs.clear();this.deferred_dialog_actions.clear();await Promise.allSettled([...this.jobs]);}
}
