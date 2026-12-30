import { is_ownerless_system_request, is_screen_unlock } from './system_machine_request';
import type { CoreEffect, CoreEvent, MachineEffect, MachineEvent, PluginEffect, PluginEvent, Result, JsonValue, Origin, MachineIntent, RequestKey, RuntimeSnapshot, PackageMetadata, PluginRequest, ScError, DeliveryState } from '@smoothie-control/contracts';
import { ReadGate } from '../content/read_gate';
import { decode_package_metadata, normalize_content_path } from '@smoothie-control/core';
import { success, failure, boundary_error } from '../result';
import { key_id, SessionRegistry, type ServiceKind } from './session_registry';
import type { ServiceEvent } from './event_pump';
import type { BrowserApplicationConfig } from './types';
import type { BrowserAuthorizationPolicy } from './authorization_policy';
import type { TransportRegistry } from '../transport/transport_registry';
import type { AudioService } from '../platform/audio_service';
import type { DialogService } from '../platform/dialog_service';
import type { ScreenEditService } from '../content/screen_edit_service';
import type { ContentMirror } from '../content/content_files';
import type { DirectoryHandle } from '../content/directory_source';
import { save_card_source } from '../content/sd_card_screens';
import type { PackageSource } from '../content/source';
import { read_inventory } from '../content/read_inventory';
import { browser_interface_id, parse_interface_id } from '../content/interface_ids';
/** What `select` admits: an interface to (re)import from a source, or one already in content storage. */
export type InterfaceSelection={readonly source:PackageSource;readonly interface_id?:string}|{readonly source?:undefined;readonly interface_id:string};
/**
 * Aggregate bound on copying one interface into content storage. Supported bundled interfaces measured 31 seconds
 * in headless mobile qualification; two minutes is about four times that, independent of per-request deadlines.
 */
const IMPORT_TIMEOUT_MS=120000;
/** An interface admitted for activation; `keep_source` is true when the source stays attached for read-through. */
interface AdmittedInterface {readonly interface_id:string;readonly metadata:PackageMetadata;readonly keep_source:boolean}
export interface EffectRouterPorts {
 readonly config:BrowserApplicationConfig;readonly registry:SessionRegistry;readonly authorization:BrowserAuthorizationPolicy;readonly transport:TransportRegistry;readonly audio:AudioService;readonly dialogs:DialogService;readonly screen_edits:ScreenEditService;
 readonly enqueue:(value:ServiceEvent,replace_key?:string)=>Result<void>;readonly snapshot:()=>RuntimeSnapshot;readonly report:(service:string,operation:string,error:ScError,key?:RequestKey)=>void;
 readonly render:(effect:Extract<CoreEffect,{kind:'render'}>)=>void;readonly machine_changed:(effect:Extract<MachineEffect,{kind:'snapshot_changed'}>)=>void;readonly activated:(interface_id:string,metadata:PackageMetadata,signal:AbortSignal)=>Promise<void>;
 readonly prepare_assets?:(interface_id:string,metadata:PackageMetadata,signal:AbortSignal)=>Promise<Result<void>>;
 readonly committed?:(interface_id:string,metadata:PackageMetadata)=>void;
 /** Stored files of an interface changed outside selection (a committed screen edit). */
 readonly content_changed?:(interface_id:string)=>void;
 readonly open_screen_ai_editor?:(effect:Extract<CoreEffect,{kind:"open_screen_ai_editor"}>)=>void;
 readonly host_completed:(key:RequestKey,result:Result<JsonValue>)=>void;readonly allowed_intents:()=>readonly MachineIntent['kind'][];
 readonly plugin_retired:(session_id:number)=>void;
 /** Host handler for the `set_setting` effect; the browser preview simulates config.yaml persistence here. */
 readonly setting_write?:(key:string,value:JsonValue)=>void;
 readonly plugin_capabilities:(session_id:number,permissions:readonly string[])=>void;
 /** Board target key of the previewed viewport, compiled for SD cards without a target folder. */
 readonly preview_target:()=>string;
}
/** All effects are routed synchronously in order; async results reenter the pump. */
export class EffectRouter {
 private home_wait?:{revision:string;path:string;resolve:(result:Result<void>)=>void};
 private wait_for_home(revision:string,path:string):Promise<Result<void>>{
  return new Promise(resolve=>{const timer=this.ports.config.window.setTimeout(()=>{if(this.home_wait?.revision===revision){this.home_wait=undefined;resolve(failure('activation_timeout','Selected home did not render.'));}},this.ports.config.limits.request_timeout_ms);this.home_wait={revision,path,resolve:result=>{this.ports.config.window.clearTimeout(timer);this.home_wait=undefined;resolve(result);}};});
 }
 private snapshot_boundary?:string;private snapshot_group=0;
 private metadata=new Map<string,PackageMetadata>();private remote?:{interface_id:string;source:PackageSource;detach:()=>void};private unloading=new Set<string>();private unload_keys=new Map<string,string>();
 private start_owners=new Map<string,string>();private reads=new ReadGate();private active_revision?:string;private pending_starts=new Map<string,{key:RequestKey;request:Extract<PluginRequest,{kind:'start'}>}>();private plugin_dialogs=new Map<string,{key:RequestKey;session_id:number;action_key:RequestKey}>();private deferred_dialog_actions=new Set<string>();private selection_controller?:AbortController;private selection_source?:PackageSource;private selecting=false;private selection_deadline?:{expires_ms:number;expire:()=>void};private jobs=new Set<Promise<void>>();private controllers=new Map<string,AbortController>();private closed=false;private plugin_sessions=new Map<number,{plugin_id:string;interface_id:string;permissions:readonly string[]}>();private plugin_loads=new Map<string,{plugin_id:string;interface_id:string;permissions:readonly string[]}>();
 constructor(private readonly ports:EffectRouterPorts){}
 private now():number{return this.ports.config.now_ms();}
 /** Ordinary screen reads may use a local override. Theme and other reads retain the plain file boundary. */
 private async read_core_content(effect:Extract<CoreEffect,{kind:'read_content'}>,signal:AbortSignal):Promise<Result<Uint8Array>>{
  const {config,screen_edits}=this.ports;
  if(effect.screen_arguments===undefined)return config.content_files.read(effect.interface_id,effect.path,effect.max_bytes,signal);
  const result=await screen_edits.read_screen({interface_id:effect.interface_id,path:effect.path,max_bytes:effect.max_bytes,arguments:effect.screen_arguments,signal});
  if(!result.ok)return result;
  if(result.value.stale_override&&!signal.aborted&&!this.closed)this.ports.report('platform','read_content',{
   code:'screen_override_stale',message:'A saved edit for this screen version is stale. The base screen is displayed.',path:effect.path,retryable:false,
  },effect.key);
  return success(result.value.bytes);
 }
 /** Pack delivery follows effective-source selection and remains optional on every read. */
 private async read_adaptive_pack(effect:Extract<CoreEffect,{kind:'read_content'}>,effective_source:Uint8Array,signal:AbortSignal):Promise<Extract<CoreEvent,{kind:'content_loaded'}>['adaptive_pack']>{
  if(effect.screen_arguments===undefined||signal.aborted)return undefined;
  try{
   return await this.ports.config.adaptive_screen_pack?.({interface_id:effect.interface_id,path:effect.path,max_bytes:effect.max_bytes,effective_source,cached_screen_source_sha256:effect.cached_screen_source_sha256,signal});
  }catch{
   return undefined;
  }
 }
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
   case 'diagnostic':{p.report('core','dispatch',effect.error);const waiting=this.home_wait;if(waiting&&p.snapshot().interface_id===waiting.revision)waiting.resolve({ok:false,error:effect.error});return;}
   case 'render':{const snapshot=p.snapshot();const revision=snapshot.interface_id;if(revision&&revision!==this.active_revision)this.adopt_revision(revision);p.render(effect);const waiting=this.home_wait;if(waiting&&waiting.revision===revision&&waiting.path===snapshot.screen_path)waiting.resolve(success(undefined));return;}
   case 'read_content':{const controller=this.controller('core',effect.key);this.task('read_content',effect.key,async()=>{try{const result=await this.read_core_content(effect,controller.signal);if(controller.signal.aborted||this.closed)return;if(!result.ok&&this.home_wait?.revision===effect.interface_id)this.home_wait.resolve(result);const adaptive_pack=result.ok?await this.read_adaptive_pack(effect,result.value,controller.signal):undefined;if(controller.signal.aborted||this.closed)return;this.enqueue({service:'core',event:result.ok?{kind:'content_loaded',key:effect.key,path:effect.path,bytes:result.value,...(adaptive_pack?{adaptive_pack}:{}),now_ms:this.now()}:{kind:'content_failed',key:effect.key,error:result.error,now_ms:this.now()}});}finally{this.release_controller('core',effect.key);}},error=>this.enqueue({service:'core',event:{kind:'content_failed',key:effect.key,error,now_ms:this.now()}}));return;}
   case 'screen_edit':{const controller=this.controller('core',effect.key);this.task('screen_edit',effect.key,async()=>{try{const result=await p.screen_edits.apply({interface_id:effect.base_interface_id,path:effect.path,customization:effect.customization});if(controller.signal.aborted||this.closed)return;if(result.ok&&result.value.changed)p.content_changed?.(result.value.interface_id);this.enqueue({service:'core',event:{kind:'screen_edit_completed',key:effect.key,result,now_ms:this.now()}});}finally{this.release_controller('core',effect.key);}},error=>this.enqueue({service:'core',event:{kind:'screen_edit_completed',key:effect.key,result:{ok:false,error},now_ms:this.now()}}));return;}
   case 'open_screen_ai_editor':{
    const active=p.snapshot();
    if(active.session_id===effect.session_id&&active.screen_instance_id===effect.screen_instance_id&&
       active.interface_id===effect.interface_id&&active.screen_path===effect.path)p.open_screen_ai_editor?.(effect);
    return;
   }
   case 'machine_request':{
    const probing=effect.intent.kind==='probe_cycle';
    if(probing||effect.intent.kind==='move_absolute_xy'){
     const active=p.snapshot();
     const origin=effect.origin;
     if(!effect.direct_activation||origin.service!=='core'||origin.session_id!==effect.key.session_id||
        !active.screen_instance_id||origin.screen_instance_id!==active.screen_instance_id||!origin.node_id||origin.plugin_id||
        (effect.intent.kind==='probe_cycle'&&origin.node_id!=='probe_'+effect.intent.target)){
      this.enqueue({service:'core',event:{kind:'machine_completed',key:effect.key,
       result:failure('permission_denied',probing?'Probing requires an active operator control.':'Absolute move requires an active operator control.',false),
       delivery_state:'not_sent',now_ms:this.now()}});
      return;
     }
    }
    const active=p.snapshot();
    const system=is_ownerless_system_request(effect,active.session_id)||is_screen_unlock(effect,active);
    if(effect.intent.kind==='unlock'&&!system){
     this.enqueue({service:'core',event:{kind:'machine_completed',key:effect.key,
      result:failure('permission_denied','Unlock requires the active alarm controls.',false),delivery_state:'not_sent',now_ms:this.now()}});
     return;
    }
    this.machine_request('core',effect.key,effect.intent,undefined,system||probing ? effect.origin : undefined);return;
   }
   case 'plugin_request':{
    const request=effect.request;
    if(request.kind==='event'&&request.event&&typeof request.event==='object'&&!Array.isArray(request.event)&&'kind'in request.event&&request.event.kind==='retire'){this.retire_plugin(request.session_id);return;}
    const child=p.registry.route('core',effect.key,'plugin');if(!child.ok){this.enqueue({service:'core',event:{kind:'plugin_finished',key:effect.key,result:child,now_ms:this.now()}});return;}
    if(request.kind==='start')this.start_owners.set(key_id(child.value),request.plugin_id);
    if(request.kind==='start'&&![...this.plugin_sessions.values()].some(owner=>owner.plugin_id===request.plugin_id&&owner.interface_id===p.snapshot().interface_id)){
     if([...this.plugin_loads.values()].some(owner=>owner.plugin_id===request.plugin_id)){this.plugin({kind:'request_completed',key:child.value,result:failure('plugin_busy','This declared plugin is already loading. Retry explicitly after its current request finishes.')});return;}
     const revision=p.snapshot().interface_id;const metadata=revision?this.metadata.get(revision):undefined;const declaration=metadata?.plugins.find(plugin=>plugin.id===request.plugin_id);
     if(!declaration||!revision){this.plugin({kind:'request_completed',key:child.value,result:failure('undeclared_plugin','Selected package does not declare this plugin.',false)});return;}
     const load_key=p.registry.allocate();if(!load_key.ok){this.plugin({kind:'request_completed',key:child.value,result:load_key});return;}
     this.pending_starts.set(key_id(load_key.value),{key:child.value,request:request});this.plugin_loads.set(key_id(load_key.value),{plugin_id:declaration.id,interface_id:revision,permissions:declaration.permissions});
     this.enqueue({service:'plugin',event:{kind:'request',key:load_key.value,request:{kind:'load',plugin_id:declaration.id,asset:{interface_id:revision,path:declaration.wasm_path},permissions:declaration.permissions,declared_limits:declaration.limits,package_id:metadata?.package_id,trusted:false},now_ms:this.now()}});return;
    }
    if(request.kind==='load')this.plugin_loads.set(key_id(child.value),{plugin_id:request.plugin_id,interface_id:request.asset.interface_id,permissions:request.permissions});
    this.enqueue({service:'plugin',event:{kind:'request',key:child.value,request:request,now_ms:this.now()}});return;
   }
   case 'sound_request':this.sound('core',effect.key,effect.request.asset?{interface_id:effect.request.interface_id,path:effect.request.asset}:undefined,effect.request.tone);return;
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
    const owner=this.plugin_sessions.get(effect.session_id);this.plugin_sessions.delete(effect.session_id);p.plugin_retired(effect.session_id);if(owner)this.unload(owner.plugin_id);p.authorization.revoke_session('plugin',effect.session_id);p.dialogs.cancel_ids(effect.dialog_ids);
    for(const key of effect.pending_keys)this.cancel('plugin',key);
    for(const route of p.registry.retire_plugin(effect.session_id))if(route.child_service==='machine')this.enqueue({service:'machine',event:{kind:'cancel_request',key:route.child_key,now_ms:this.now()}});
    this.enqueue({service:'core',event:{kind:'plugin_scope_retired',plugin_session_id:effect.session_id,reason:'Plugin owner retired',now_ms:this.now()}});return;
   }
   case 'request_completed':{
    const unloaded=this.unload_keys.get(key_id(effect.key));if(unloaded){this.unload_keys.delete(key_id(effect.key));this.unloading.delete(unloaded);if(!effect.result.ok)p.report('plugin','unload',effect.result.error,effect.key);return;}
    const pending_start=this.pending_starts.get(key_id(effect.key));this.pending_starts.delete(key_id(effect.key));
    const loading=this.plugin_loads.get(key_id(effect.key));
    if(loading){this.plugin_loads.delete(key_id(effect.key));if(!effect.result.ok&&!([...this.plugin_sessions.values()].some(owner=>owner.plugin_id===loading.plugin_id)))this.unload(loading.plugin_id);if(effect.result.ok&&effect.result.value&&typeof effect.result.value==='object'&&!Array.isArray(effect.result.value)){const session_id=(effect.result.value as Readonly<Record<string,JsonValue>>).session_id;if(typeof session_id==='number'){this.plugin_sessions.set(session_id,{...loading});p.plugin_capabilities(session_id,loading.permissions);}}}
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
 machine_request(service:'core'|'plugin'|'platform',key:RequestKey,intent:MachineIntent,plugin_session_id?:number,system_origin?:Origin):void{
  const p=this.ports;const snapshot=p.snapshot();let origin:Origin;
  if(service==='core'){if(snapshot.shutdown||(!snapshot.screen_instance_id&&!system_origin)||key.session_id!==snapshot.session_id){this.enqueue({service:'core',event:{kind:'machine_completed',key,result:failure('retired_session','Screen owner retired.',false),delivery_state:'not_sent',now_ms:this.now()}});return;}origin=system_origin??{service:'core',session_id:snapshot.session_id,screen_instance_id:snapshot.screen_instance_id};}
  else if(service==='plugin'&&intent.kind==='move_absolute_xy'){
   this.plugin_response(key,failure('permission_denied','Absolute move requires an active operator control.',false),'not_sent');
   return;
  }
  else if(service==='plugin'){const owner=plugin_session_id===undefined?undefined:this.plugin_sessions.get(plugin_session_id);if(!owner){this.plugin_response(key,failure('retired_session','Plugin owner retired.',false),'not_sent');return;}origin={service:'plugin',session_id:plugin_session_id??key.session_id,plugin_id:owner.plugin_id};}
  else origin={service:'platform',session_id:key.session_id};
  const child=p.registry.route(service,key,'machine',plugin_session_id);if(!child.ok){if(service==='platform')p.host_completed(key,child);else if(service==='plugin')this.plugin_response(key,child,'not_sent');else this.enqueue({service:'core',event:{kind:'machine_completed',key,result:child,delivery_state:'not_sent',now_ms:this.now()}});return;}
  const kinds:readonly MachineIntent['kind'][]=service==='platform'?(intent.kind==='query'&&intent.query_kind==='machine_config'?['query']:['connect','disconnect']):p.allowed_intents();
  const grant=intent.kind==='probe_cycle'&&kinds.includes('probe_cycle')
   ?p.authorization.mint_probe(origin,intent,this.now())
   :p.authorization.mint(origin,kinds,this.now()+30000);
  if(!grant.ok){this.machine({kind:'request_completed',key:child.value,result:grant,delivery_state:'not_sent'});return;}
  const grant_ref=grant.value;p.registry.own('machine',child.value,()=>p.authorization.revoke(grant_ref));
  this.enqueue({service:'machine',event:{kind:'request',request:{key:child.value,intent,origin,grant_ref},now_ms:this.now()}});
 }
 private plugin_response(key:RequestKey,result:Result<JsonValue>,delivery_state?:DeliveryState):void{const event_key=this.ports.registry.allocate();if(!event_key.ok){this.ports.report('plugin','host_response',event_key.error,key);return;}this.enqueue({service:'plugin',event:{kind:'request',key:event_key.value,request:{kind:'host_response',key,result,...(delivery_state?{delivery_state}:{})},now_ms:this.now()}});}
 private sound(service:'core'|'plugin',key:RequestKey,asset:Parameters<AudioService['play']>[0]['asset'],tone:Parameters<AudioService['play']>[0]['tone']):void{
  const controller=this.controller(service,key);this.task('sound',key,async()=>{try{const result=await this.ports.audio.play({id:service+':'+key_id(key),asset,tone,signal:controller.signal});if(this.closed||controller.signal.aborted)return;if(service==='core')this.enqueue({service:'core',event:{kind:'sound_completed',key,result,now_ms:this.now()}});else this.plugin_response(key,result);}finally{this.release_controller(service,key);}},error=>{if(service==='core')this.enqueue({service:'core',event:{kind:'sound_completed',key,result:{ok:false,error},now_ms:this.now()}});else this.plugin_response(key,{ok:false,error});});
 }
 private read_plugin_asset(effect:Extract<PluginEffect,{kind:'read_plugin_asset'}>):void{
  const controller=this.controller('plugin',effect.key);
  this.task('plugin_asset',effect.key,async()=>{let release_slot:(()=>void)|undefined;try{const slot=await this.reads.enter(controller.signal);if(!slot.ok){if(!controller.signal.aborted)this.plugin_response(effect.key,slot);return;}release_slot=slot.value;
   const result=effect.offset!==undefined?await this.ports.config.content_files.read_slice(effect.asset.interface_id,effect.asset.path,effect.offset,effect.max_bytes,controller.signal):await this.ports.config.content_files.read(effect.asset.interface_id,effect.asset.path,effect.max_bytes,controller.signal);if(controller.signal.aborted||this.closed)return;
   if(!result.ok){this.plugin_response(effect.key,result);return;}
   const event_key=this.ports.registry.allocate();if(!event_key.ok){this.plugin_response(effect.key,event_key);return;}
   // Bytes stay outside JsonValue. `integrity_verified` means bytes from local content storage, never publisher trust.
   const request={kind:'host_response' as const,key:effect.key,result:success<JsonValue>(null),bytes:result.value,integrity_verified:true,trusted:false,package_id:this.metadata.get(effect.asset.interface_id)?.package_id??effect.asset.interface_id};
   this.enqueue({service:'plugin',event:{kind:'request',key:event_key.value,request,now_ms:this.now()}});
  }finally{release_slot?.();this.release_controller('plugin',effect.key);}},error=>this.plugin_response(effect.key,{ok:false,error}));
 }
 private broadcast_machine(snapshot:Extract<MachineEffect,{kind:'snapshot_changed'}>['snapshot'],replace_key:string):void{
  const measurement=(value:Extract<MachineEffect,{kind:'snapshot_changed'}>['snapshot']['axes'][string]):JsonValue=>({value:value.value,unit:value.unit,observed_at:value.observed_at,validity:value.validity});
  const measurements=(values:typeof snapshot.axes):JsonValue=>Object.fromEntries(Object.entries(values).map(([id,value])=>[id,measurement(value)]));
  const event:JsonValue={kind:'machine_snapshot',session_id:snapshot.session_id,connection_state:snapshot.connection_state,machine_state:snapshot.machine_state,timestamp:snapshot.timestamp,...(snapshot.status_observed_at===undefined?{}:{status_observed_at:snapshot.status_observed_at}),capabilities:{...snapshot.capabilities},axes:measurements(snapshot.axes),...(snapshot.machine_axes?{machine_axes:measurements(snapshot.machine_axes)}:{}),...(snapshot.work_axes?{work_axes:measurements(snapshot.work_axes)}:{}),...(snapshot.status_work_axes?{status_work_axes:measurements(snapshot.status_work_axes)}:{}),...(snapshot.status_machine_axes?{status_machine_axes:measurements(snapshot.status_machine_axes)}:{}),...(snapshot.homed?{homed:{...snapshot.homed}}:{}),...(snapshot.endstops?{endstops:{...snapshot.endstops}}:{}),outputs:measurements(snapshot.outputs),temperatures:measurements(snapshot.temperatures),job:{state:snapshot.job.state,...(snapshot.job.path?{path:snapshot.job.path}:{}),...(snapshot.job.progress?{progress:measurement(snapshot.job.progress)}:{})},alarms:snapshot.alarms.map(alarm=>({code:alarm.code,message:alarm.message}))};
  for(const [session_id,owner]of this.plugin_sessions){this.ports.plugin_capabilities(session_id,owner.permissions);if(!owner.permissions.includes('machine.observe'))continue;const key=this.ports.registry.allocate();if(!key.ok){this.ports.report('plugin','snapshot',key.error);return;}this.enqueue({service:'plugin',event:{kind:'request',key:key.value,request:{kind:'event',session_id,event},now_ms:this.now()}},replace_key+':plugin:'+session_id);}
 }
 /**
  * Make one interface the running interface (plan A9: plain files, no revisions). A source is first copied into
  * content storage under its interface id (all files for a complete listing; package.yaml plus read-through for an
  * HTTP directory). The runtime then starts at the entry screen; when the home screen does not render, the previously
  * running interface is restarted and the error returned. Resolves with the selected interface id.
  */
 async select(selection:InterfaceSelection):Promise<Result<string>>{
  if(this.closed){selection.source?.dispose();return failure('disposed','Browser application is closed.',false);}
  if(this.selecting){selection.source?.dispose();return failure('package_busy','Another interface selection is in progress.');}
  this.selecting=true;const controller=new AbortController();this.selection_controller=controller;this.selection_source=selection.source;const previous=this.ports.snapshot();
  let keep_source=false;
  let retained_interface=previous.interface_id;
  // Bound the whole copy (not each read) on the host clock; a late read after expiry is aborted and never stored.
  let expire!:()=>void;const expired=new Promise<Result<never>>(resolve=>{expire=()=>{controller.abort();resolve(failure('timeout','Interface import exceeded its two-minute bound. The current interface is unchanged.'));};});
  const deadline={expires_ms:this.now()+IMPORT_TIMEOUT_MS,expire};this.selection_deadline=deadline;
  try{
   const admitted=await Promise.race([selection.source?this.import_source(selection.source,selection.interface_id,controller.signal):this.read_stored(selection.interface_id,controller.signal),expired]);
   if(this.selection_deadline===deadline)this.selection_deadline=undefined;
   if(!admitted.ok)return admitted;
   if(controller.signal.aborted||this.closed)return failure('cancelled','Interface selection retired.');
   keep_source=admitted.value.keep_source;
   const activated=await this.activate(admitted.value.interface_id,admitted.value.metadata,previous,controller.signal);
   if(!activated.ok){if(keep_source)this.drop_remote(admitted.value.interface_id);keep_source=false;return activated;}
   retained_interface=admitted.value.interface_id;
   return success(admitted.value.interface_id);
  }catch(error){return {ok:false,error:boundary_error(error,'Select interface')};}
  finally{
   if(this.selection_deadline===deadline)this.selection_deadline=undefined;
   this.selecting=false;if(this.selection_controller===controller){this.selection_controller=undefined;this.selection_source=undefined;}
   this.ports.config.content_files.retain_ephemeral_interface(retained_interface);
   if(!keep_source)selection.source?.dispose();
  }
 }
 /** Validate a source listing, decode package.yaml (any legacy `files:` list is ignored) and copy the interface into content storage. */
 private async import_source(source:PackageSource,requested_id:string|undefined,signal:AbortSignal):Promise<Result<AdmittedInterface>>{
  const limits=this.ports.config.package_limits;
  if(this.ports.config.content_files.active_only_ephemeral&&(source.inventory!=='complete'||source.card))return failure('temporary_source_unsupported','Active-only temporary storage requires a complete disposable package.',false);
  const listed=await source.paths(signal);if(!listed.ok)return listed;
  if(listed.value.length>limits.max_files)return failure('file_limit','Selected interface has more files than the host limit.',false);
  const folded=new Set<string>();const paths=new Set<string>();
  for(const path of listed.value){
   const normalized=normalize_content_path(path);if(!normalized.ok)return normalized;
   const lower=normalized.value.toLowerCase();if(folded.has(lower))return failure('path_collision','Selected inventory has duplicate or case-colliding paths.',false);
   folded.add(lower);paths.add(normalized.value);
  }
  if(!paths.has('package.yaml'))return failure('missing_manifest','Selected interface must include package.yaml at its root.',false);
  const package_bytes=await source.read('package.yaml',this.ports.config.limits.max_document_bytes,signal);if(!package_bytes.ok)return package_bytes;
  const metadata=this.decode_manifest(package_bytes.value);if(!metadata.ok)return metadata;
  if(source.inventory==='complete'&&!paths.has(metadata.value.entry_screen))return failure('missing_file',`Entry screen ${metadata.value.entry_screen} is not in the selected interface.`,false);
  // A partial source has no directory listing. Keep the dependencies we
  // already need to fetch for admission, so opening them needs no second GET.
  const inventory=source.inventory==='complete'?paths:new Set(['package.yaml']);
  for(const path of metadata.value.required_content??[]){
   if(source.inventory==='complete'){
    if(!paths.has(path))return failure('missing_file',`Required content ${path} is not in the selected interface.`,false);
   }else inventory.add(path);
  }
  if(inventory.size>limits.max_files)return failure('file_limit','Required files exceed the host limit.',false);
  const interface_id=requested_id??source.interface_id??browser_interface_id(metadata.value.package_id);
  if(!parse_interface_id(interface_id))return failure('invalid_interface_id',`Invalid interface id ${interface_id}.`,false);
  if(this.ports.config.content_files.active_only_ephemeral&&this.ports.snapshot().interface_id===interface_id)
   return failure('temporary_reimport_unsupported','Reopen the current disposable interface from storage instead of replacing it.',false);
  // Read every byte before the storage transaction: IndexedDB transactions close across unrelated awaits.
  const files=await read_inventory({source,paths:inventory,manifest:package_bytes.value,limits,signal});
  if(!files.ok)return files;
  if(signal.aborted||this.closed)return failure('cancelled','Interface import retired.');
  const stored=await this.ports.config.content_files.replace_interface(interface_id,files.value);if(!stored.ok)return stored;
  // A re-import from anywhere else detaches the previous card.
  this.ports.config.content_files.attach_mirror(interface_id,source.card?this.card_mirror(interface_id,source.card):undefined);
  const keep_source=source.inventory!=='complete';
  if(!keep_source)this.drop_remote(interface_id);
  if(keep_source){this.drop_remote();this.remote={interface_id,source,detach:this.ports.config.content_files.attach_remote(interface_id,(path,max,read_signal)=>source.read(path,max,read_signal))};}
  return success({interface_id,metadata:metadata.value,keep_source});
 }
 /** Save each stored screen edit back to the SD folder the interface came from, one at a time. */
 private card_mirror(interface_id:string,root:DirectoryHandle):ContentMirror{
  let queue:Promise<void>=Promise.resolve();
  return (path,bytes)=>{
   queue=queue.then(async()=>{
    const saved=await save_card_source({root,interface_id,path,bytes,preview_target:this.ports.preview_target()});
    if(!saved.ok){this.ports.report('content','sd_save',saved.error);return;}
    const first=saved.value.diagnostics[0];
    if(first)this.ports.report('content','sd_compile',{code:first.code,message:`Saved ${path} to the SD folder, but it does not compile (${first.target}): ${first.path}:${first.line}:${first.column}: ${first.message}`,retryable:false});
   });
   return queue;
  };
 }
 /** Keep parser diagnostics and identify the package file the user needs to inspect. */
 private decode_manifest(bytes:Uint8Array):Result<PackageMetadata>{
  const result=decode_package_metadata(bytes,this.ports.config.limits);
  if(result.ok)return result;
  return {ok:false,error:{...result.error,message:`Could not read package.yaml. ${result.error.message}`}};
 }
 /** Reopen an interface already in content storage (restart recovery, explicit stored selection). */
 private async read_stored(interface_id:string,signal:AbortSignal):Promise<Result<AdmittedInterface>>{
  const bytes=await this.ports.config.content_files.read(interface_id,'package.yaml',this.ports.config.limits.max_document_bytes,signal);if(!bytes.ok)return bytes;
  const metadata=this.decode_manifest(bytes.value);if(!metadata.ok)return metadata;
  const paths=metadata.value.required_content;
  if(paths?.length){
   const required=await this.ports.config.content_files.check_required({
    interface_id,paths,signal,max_bytes:this.ports.config.package_limits.max_file_bytes,
   });
   if(!required.ok)return required;
  }
  return success({interface_id,metadata:metadata.value,keep_source:false});
 }
 /** Start the runtime on the interface and wait for its home screen; restart the previous interface on failure. */
 private async activate(interface_id:string,metadata:PackageMetadata,previous:RuntimeSnapshot,signal:AbortSignal):Promise<Result<void>>{
  const p=this.ports;const prior_metadata=this.metadata.get(interface_id);
  const rollback=async(error:ScError):Promise<Result<void>>=>{
   if(prior_metadata)this.metadata.set(interface_id,prior_metadata);else if(previous.interface_id!==interface_id)this.metadata.delete(interface_id);
   if(this.closed)return {ok:false,error};
   const old_id=previous.interface_id;const old_metadata=old_id?this.metadata.get(old_id):undefined;
   if(old_id&&old_metadata){
    await p.activated(old_id,old_metadata,new AbortController().signal);const entry=previous.screen_path??old_metadata.entry_screen;
    const home=this.wait_for_home(old_id,entry);const queued=p.enqueue({service:'core',event:{kind:'start',interface_id:old_id,entry_screen:entry,...(old_metadata.frame?{frame:old_metadata.frame}:{}),now_ms:this.now()}});if(!queued.ok)this.home_wait?.resolve(queued);
    const visible=await home;if(!visible.ok)return visible;
   }
   return {ok:false,error};
  };
  try{
   if(this.closed||signal.aborted)return failure('cancelled','Interface activation retired.');
   const assets=await p.prepare_assets?.(interface_id,metadata,signal);
   if(this.closed||signal.aborted)return failure('cancelled','Interface activation retired.');
   if(assets&&!assets.ok)return await rollback(assets.error);
   await p.activated(interface_id,metadata,signal);
   if(this.closed||signal.aborted)return await rollback({code:'cancelled',message:'Runtime activation retired.',retryable:true});
   this.metadata.set(interface_id,metadata);
   const home=this.wait_for_home(interface_id,metadata.entry_screen);
   const accepted=p.enqueue({service:'core',event:{kind:'start',interface_id,entry_screen:metadata.entry_screen,...(metadata.frame?{frame:metadata.frame}:{}),now_ms:this.now()}});
   if(!accepted.ok)this.home_wait?.resolve(accepted);
   const visible=await home;if(!visible.ok)return await rollback(visible.error);
   for(const id of this.metadata.keys())if(id!==interface_id)this.metadata.delete(id);
   if(this.remote&&this.remote.interface_id!==interface_id)this.drop_remote();
   p.committed?.(interface_id,metadata);return success(undefined);
  }catch(error){return rollback(boundary_error(error,'Activate interface'));}
 }
 /** Detach the HTTP read-through source (only when it belongs to `interface_id`, if given). */
 private drop_remote(interface_id?:string):void{const remote=this.remote;if(!remote||(interface_id!==undefined&&remote.interface_id!==interface_id))return;this.remote=undefined;remote.detach();remote.source.dispose();}
 /** Host clock tick: expire an interface import that exceeded its aggregate bound. */
 tick(now_ms:number):void{const deadline=this.selection_deadline;if(deadline&&now_ms>=deadline.expires_ms){this.selection_deadline=undefined;deadline.expire();}}
 /** Package metadata of the running interface (plugin declarations, entry screen, theme). */
 metadata_for(interface_id:string):PackageMetadata|undefined{return this.metadata.get(interface_id);}
 private adopt_revision(revision:string):void{
  for(const [session_id,owner]of this.plugin_sessions)if(owner.interface_id!==revision)this.retire_plugin(session_id);
  for(const [id,owner]of this.plugin_loads){if(owner.interface_id===revision)continue;const pending=this.pending_starts.get(id);this.pending_starts.delete(id);this.plugin_loads.delete(id);this.controllers.get('plugin:'+id)?.abort();this.unload(owner.plugin_id);if(pending)this.plugin({kind:'request_completed',key:pending.key,result:failure('retired_package','Plugin package owner retired.',false)});}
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
  if(value.service==='machine'&&value.event.kind==='request')this.machine({kind:'request_completed',key:value.event.request.key,result:{ok:false,error},delivery_state:'not_sent'});
  if(value.service==='plugin'&&value.event.kind==='request'&&value.event.request.kind!=='host_response')this.plugin({kind:'request_completed',key:value.event.key,result:{ok:false,error}});
  if(value.service==='core'&&'key'in value.event&&value.event.key)this.core({kind:'request_completed',key:value.event.key,result:{ok:false,error}});
 }
 async dispose():Promise<void>{this.closed=true;this.home_wait?.resolve(failure('cancelled','Application closed before home presentation.'));this.reads.dispose();this.selection_controller?.abort();this.selection_source?.dispose();this.selection_controller=undefined;this.selection_source=undefined;this.drop_remote();for(const controller of this.controllers.values())controller.abort();this.controllers.clear();this.plugin_sessions.clear();this.plugin_loads.clear();this.metadata.clear();this.unloading.clear();this.unload_keys.clear();this.pending_starts.clear();this.start_owners.clear();this.plugin_dialogs.clear();this.deferred_dialog_actions.clear();await Promise.allSettled([...this.jobs]);}
}
