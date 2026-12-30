import { freeze_snapshot } from './freeze_snapshot';
import { is_system_priority_frame } from './alarm_frame';
import { restrict_capabilities } from './host_restrictions';
import { EMPTY_PREVIEW_FLAGS, MACHINE_PREVIEW_FLAGS, preview_flags, preview_snapshot, type MachinePreviewFlags } from './machine_preview';
import { create_graph_session } from './graph_session';
import { HostPreview, type NetworkOverride } from './host_preview';
import { COMPONENT_REGISTRY } from '@smoothie-control/contracts';
import { create_probing_machine, decode_interface_metadata, create_runtime } from '@smoothie-control/core';
import { create_machine_service } from '@smoothie-control/machine';
import { create_plugin_service, bind_browser_engine, SerialPluginService } from '@smoothie-control/plugins';
import type { ControlScheme, InputEvent, PackageMetadata, JsonValue, MachineService, MachineSnapshot, RenderFrame, RequestKey, Result, ScError, ThemeTokens, Viewport } from '@smoothie-control/contracts';
import { failure, success, boundary_error } from '../result';
import { EntryOverlay, EntryScreenController } from '../input/entry_screen';
import { EventPump, type ServiceEvent } from './event_pump';
import { SessionRegistry, key_id } from './session_registry';
import { BrowserAuthorizationPolicy } from './authorization_policy';
import { EffectRouter } from './effect_router';
import type { BrowserApplicationConfig, BrowserApplication, ConnectionSelection, HostSnapshot, PackageSelection, RecoverStorageOptions } from './types';
import { load_package_theme } from '../content/package_theme';
import { media_type_for } from '../content/media_types';
import { ScreenEditService } from '../content/screen_edit_service';
import { SettingsRepository, DEFAULT_SETTINGS, type BrowserSettings } from '../storage/settings_repository';
import {FavoritesRepository} from '../storage/favorites_repository';
import { GestureSettingsRepository } from '../storage/gesture_settings_repository';
import type { GestureAction, GestureConfiguration, FavoriteConfiguration } from '@smoothie-control/contracts';
import { ConnectionProfiles } from '../storage/connection_profiles';
import { DiagnosticRepository } from '../storage/diagnostic_repository';
import { AssetCache } from '../render/asset_cache';
import { TextMeasurement } from '../render/text_measurement';
import { KEY_HINT_PREFIX, SceneRenderer } from '../render/scene_renderer';
import { bind_scroll } from '../input/scroll_adapter';
import { bind_focus } from '../input/focus_adapter';
import { bind_modality, note_modality } from '../input/modality_adapter';
import { bind_pointer } from '../input/pointer_adapter';
import { bind_keyboard } from '../input/keyboard_adapter';
import { bind_composition } from '../input/composition_adapter';
import { GamepadAdapter } from '../input/gamepad_adapter';
import { TransportRegistry } from '../transport/transport_registry';
import { AudioService } from '../platform/audio_service';
import { DialogService } from '../platform/dialog_service';
import { bind_visibility } from '../platform/visibility_service';
import { DeadlineScheduler } from '../platform/deadline_scheduler';
import { create_editor_session } from './editor_session';
import { create_interface_lookup } from './interface_lookup';
import { ConstructionScope, ThemeRead } from './application_lifetime';
/** Construct services without loading content, prompting permission or opening a machine. */
export function create_browser_application(config:BrowserApplicationConfig):Result<BrowserApplication>{
 const construction_cleanup = new ConstructionScope();
 try{
  if(!Number.isSafeInteger(config.now_ms())||config.now_ms()<0)return failure('invalid_clock','Browser clock must return safe monotonic milliseconds.',false);
  const registry=new SessionRegistry(config.limits.max_pending_effects);construction_cleanup.push(()=>registry.dispose());
  const authorization=new BrowserAuthorizationPolicy(()=>config.crypto.randomUUID());construction_cleanup.push(()=>authorization.revoke_all());
  const diagnostics=new DiagnosticRepository(config.database,config.now_ms);construction_cleanup.push(()=>diagnostics.dispose());
  const profiles=new ConnectionProfiles(config.database);const settings_repository=new SettingsRepository(config.database);const gesture_settings=new GestureSettingsRepository(config.database);const favorites_repository=new FavoritesRepository(config.database);
  let probe_profile='';
  let probe_preference_tool:ConnectionSelection['probe_preference_tool'];
  let pump:EventPump|undefined;let router:EffectRouter|undefined;let renderer:SceneRenderer|undefined;let last_frame:RenderFrame|undefined;let machine:MachineService|undefined;let machine_snapshot:MachineSnapshot|undefined;
  let recovery_promise:Promise<Result<void>>|undefined;const profile_jobs=new Set<Promise<unknown>>();
  let phase:HostSnapshot['phase']='idle';let host_error:ScError|undefined;let selected_interface_id:string|undefined;let stored_interface_id:string|undefined;let settings:BrowserSettings={...DEFAULT_SETTINGS};let saving=false;let prior_outcome_unknown=false;let current_theme=config.initial_theme;let package_theme:ThemeTokens|undefined;let selected_metadata:PackageMetadata|undefined;
  let connection_transport:HostSnapshot['connection_transport'];
  let allowed_intents:ConnectionSelection['allowed_intents']=[];let visible_revision:string|undefined;let mount_cleanup:(()=>void)|undefined;let lifecycle_cleanup:(()=>void)|undefined;let gamepad:GamepadAdapter|undefined;let dispose_promise:Promise<Result<void>>|undefined;let selecting=false;let connection_changing=false;const theme_read = new ThemeRead();let fatal_shutdown_timer:number|undefined;let pending_settings_writes=0;let settings_writes:Promise<Result<void>>=Promise.resolve(success(undefined));
  const grant_revisions=new Map<number,number>();const grant_signatures=new Map<number,string>();const subscribers=new Set<(snapshot:HostSnapshot)=>void>();const host_operations=new Map<string,{resolve:(result:Result<JsonValue>)=>void;timer:number}>();
  const is_closed=():boolean=>phase==='disposing'||phase==='disposed';
  let machine_preview_flags:MachinePreviewFlags|undefined;
  /** PREVIEW-ONLY simulated settings, network and live data (see host_preview.ts). */
  let host_preview:HostPreview|undefined;
  const gesture_preferences:Partial<Record<ControlScheme,GestureConfiguration>>={};
  const gesture_jobs=new Map<ControlScheme|'favorites',Promise<unknown>>();
  let favorites:FavoriteConfiguration={version:1,entries:[]};
  let pending_preference_operations=0;
  // Preference snapshots are immutable. Writers replace the values and invalidate the snapshot.
  let preferences:Pick<HostSnapshot,'favorites'|'gesture_preferences'>|undefined;
  const preference_snapshot=():Pick<HostSnapshot,'favorites'|'gesture_preferences'>=>
   preferences??=freeze_snapshot(structuredClone({favorites,gesture_preferences}));
  let dispatched:HostSnapshot['runtime']|undefined;
  const runtime_snapshot=():HostSnapshot['runtime']=>dispatched??runtime.get_snapshot();
  // Remembered so the same scheme is re-sent after a viewport (re)mount and after a package activation (controls-and-indicators-v0.1 section 2).
  let controls:ControlScheme='none';
  /** Keep a parameterized heading tied to the exact screen instance that painted it. */
  function visible_heading():Pick<HostSnapshot,'screen_title'|'two_button_targets'>{
   if(!last_frame?.screen_instance_id||last_frame.screen_instance_id!==runtime_snapshot().screen_instance_id||last_frame.plugin_session_id!==undefined)return {};
   const heading=last_frame.nodes.find(node=>node.kind==='text'&&node.text?.trim()&&node.clip.width>0&&node.clip.height>0
    &&['title','tiny_title','compact_title'].includes(node.style.text_role??''));
   const title=heading?.text?{screen_title:heading.text}:{};
   if(controls!=='two_button')return title;
   const frame=last_frame;
   const hint=frame.nodes.find(node=>node.decoration && node.id.startsWith(KEY_HINT_PREFIX));
   /** Use the engine's own target, including when a disabled control is skipped. */
   function caption(id:string|undefined):string{
    const node=frame.nodes.find(item=>item.id===id);
    if(!node || node.secret)return '';
    return (node.kind==='button'?node.text?.trim():'') || node.a11y.label.trim();
   }
   return {...title,two_button_targets:{click:caption(frame.focus_id),next:caption(hint?.id.slice(KEY_HINT_PREFIX.length))}};
  }
  const snapshot=():HostSnapshot=>({...preference_snapshot(),...visible_heading(),alarm_active:is_system_priority_frame(last_frame),...(connection_transport?{connection_transport}:{}),...(host_preview?{host_preview:host_preview.state()}:{}),machine_preview:{enabled:machine_preview_flags!==undefined,flags:preview_flags(machine_preview_flags??machine_snapshot?.interface_profile)},phase,storage_mode:config.content_files.storage_mode,runtime:runtime_snapshot(),...(machine_snapshot?{machine:machine_snapshot}:{}),...(selected_interface_id?{selected_interface_id}:{}),...(selected_metadata?{selected_package_id:selected_metadata.package_id}:{}),...(stored_interface_id&&!selected_interface_id?{stored_interface_id}:{}),content_generation:selected_interface_id?config.content_files.generation(selected_interface_id):0,...(host_error?{error:host_error}:{}),diagnostics:diagnostics.snapshot(),capabilities:config.capabilities,settings:{...settings},saving,prior_outcome_unknown});
  const notify=():void=>{if(!subscribers.size||config.document.hidden)return;const value=snapshot();for(const listener of subscribers){try{listener(value);}catch{}}};
  /** A corrected numeric draft must not leave a global error on later screens. */
  function clear_resolved_input_error(frame:RenderFrame):void{
   if(host_error?.code==='invalid_input'&&!frame.nodes.some(node=>node.kind==='number_input'&&node.interaction.error_reason)){
    host_error=undefined;
   }
  }
  const report=(service:string,operation:string,error:ScError,key?:RequestKey):void=>{diagnostics.record(service,operation,error,key);
   // A retired owner cannot act on a late reply. Keep the delivery record for diagnostics.
   // Back at the root leaves the current screen in place and needs no dismissal.
   if(error.code!=='retired_completion'&&error.code!=='at_root')host_error=error;
   notify();};
  const enqueue=(value:ServiceEvent,replace_key?:string):Result<void>=>{const result=pump?.enqueue(value,replace_key)??failure('not_initialized','Browser service pump is unavailable.',false);if(!result.ok&&pump&&!is_closed()&&fatal_shutdown_timer===undefined){host_error=result.error;phase='failed';notify();fatal_shutdown_timer=config.window.setTimeout(()=>{fatal_shutdown_timer=undefined;void dispose().catch(()=>undefined);},0);}return result;};
  // Preloading another interface cannot change this screen's measurements. Keep updates for both the runtime and
  // the last painted interface: the latter can remain visible during a switch or a rollback.
  const assets=new AssetCache(config.content_files,config.decode_image,config.object_urls,config.package_limits.max_decoded_pixels,reference=>{if(is_closed()||(runtime_snapshot().interface_id!==reference.interface_id&&visible_revision!==reference.interface_id))return;const result=enqueue({service:'core',event:{kind:'measurements_changed',generation:++measurement_generation,now_ms:config.now_ms()}},'measurements');if(!result.ok)report('renderer','asset_metrics',result.error);},error=>report('renderer','asset_cleanup',error));construction_cleanup.push(()=>assets.dispose());
  let measurement_generation=0;
  const measurement=new TextMeasurement(config.document,current_theme,reference=>assets.metrics_for(reference),generation=>{const result=enqueue({service:'core',event:{kind:'measurements_changed',generation:++measurement_generation,now_ms:config.now_ms()}},'measurements');if(!result.ok)report('renderer','font_metrics',result.error);},1024,error=>report('renderer','measurement',error));construction_cleanup.push(()=>measurement.dispose());
  const component_registry=config.registry??COMPONENT_REGISTRY;
  const created=create_runtime({request_toasts:true,registry:component_registry,limits:config.limits,viewport:config.viewport,theme:current_theme,measurement_port:measurement,...(config.locale?{locale:config.locale}:{}),capabilities:{serial:config.capabilities.serial,worker:config.capabilities.worker,wasm:config.capabilities.wasm,audio:config.capabilities.audio,indexed_db:config.capabilities.indexed_db,motion:config.capabilities.motion??true,controller_recovery_host_setup:true,screen_ai_edit:config.content_files.storage_mode==='persistent'&&config.screen_ai_editor!==undefined,
   input_touch:config.window.navigator.maxTouchPoints>0,
   input_pointer:config.window.matchMedia?.('(any-pointer: fine)').matches===true}});
  if(!created.ok){construction_cleanup.rollback();return created;}const runtime=created.value;construction_cleanup.push(()=>runtime.dispose());
  const plugins_created=create_plugin_service({registry:component_registry,...config.plugin_config});if(!plugins_created.ok){construction_cleanup.rollback();return plugins_created;}const plugins=plugins_created.value;construction_cleanup.push(()=>plugins.dispose());
  const bound=bind_browser_engine(plugins,{worker_url:config.plugin_worker_url,now_ms:config.now_ms,enqueue:event=>{const accepted=enqueue({service:'plugin',event});if(!accepted.ok){report('plugin','worker_queue',accepted.error);if('session_id'in event)bound.ok&&bound.value.terminate(event.session_id);}},...(config.worker_factory?{worker_factory:config.worker_factory}:{})});
  if(!bound.ok){construction_cleanup.rollback();return bound;}const plugin_engine=bound.value;construction_cleanup.push(()=>plugin_engine.dispose());
  const audio=new AudioService(config.create_audio_context,config.content_files);
  // The device setting is the master switch; the theme can only silence or lower it (the firmware applies the same rule).
  const apply_audio=()=>audio.configure(settings.sound&&current_theme.sound.enabled,Math.min(settings.volume,current_theme.sound.volume));construction_cleanup.push(()=>{void audio.dispose().catch(()=>undefined);});
  const dialogs=new DialogService(config.document,config.limits.max_dialogs,()=>last_frame?.viewport??config.viewport);construction_cleanup.push(()=>dialogs.dispose());
  const screen_edits=new ScreenEditService(config.content_files,{limits:config.limits,registry:component_registry});
  const graph = create_graph_session({
    config, is_closed, enqueue, selected: () => selected_interface_id, metadata: () => selected_metadata,
    snapshot: () => runtime.get_snapshot(), selecting: () => selecting || phase === 'importing',
  });
  const editor = create_editor_session({
    config, screen_edits, component_registry, measurement, is_closed, report, enqueue, notify,
    snapshot: () => runtime.get_snapshot(), frame: () => last_frame, machine: () => machine_snapshot,
    theme: () => current_theme, invalidate_graph: graph.invalidate,
  });
  const lookup = create_interface_lookup({
    config, is_closed, report, selecting: () => selecting, select_package,
    publish: message => host_preview?.publish_interface_result(message),
  });
  const transport=new TransportRegistry(config.environment,{limits:config.transport_limits,now_ms:config.now_ms,emit:event=>{const result=enqueue({service:'machine',event});if(!result.ok)report('transport','event_queue',result.error,'key' in event?event.key:undefined);return result;}},()=>config.crypto.randomUUID());construction_cleanup.push(()=>{void transport.dispose().catch(()=>undefined);});
  const complete_host=(key:RequestKey,result:Result<JsonValue>):void=>{const pending=host_operations.get(key_id(key));if(!pending)return;host_operations.delete(key_id(key));config.window.clearTimeout(pending.timer);pending.resolve(result);};
  host_preview=new HostPreview({now_ms:config.now_ms,set_timeout:(callback,delay)=>config.window.setTimeout(callback,delay),clear_timeout:handle=>{if(handle!==undefined)config.window.clearTimeout(handle as number);},
   select_interface:lookup.request,
   interface_catalogue:config.interface_catalogue,
   active_interface:()=>selected_interface_id?.replace(/^builtin:/,''),
   storage:(()=>{try{return config.window.localStorage;}catch{return undefined;}})(),
   ...(typeof config.window.fetch==='function'?{fetch:(url:string,init:{signal:AbortSignal})=>config.window.fetch(url,{signal:init.signal,cache:'no-store'})}:{}),
   emit:(root,value,rejected)=>{const result=enqueue({service:'core',event:{kind:'host_root_changed',root,value,...(rejected&&rejected.length?{rejected:[...rejected]}:{}),now_ms:config.now_ms()}},root==='settings'?undefined:'host-root:'+root);if(!result.ok)report('platform','host_root',result.error);},changed:()=>notify()});
  router=new EffectRouter({config,registry,authorization,transport,audio,dialogs,screen_edits,enqueue,snapshot:runtime_snapshot,report,
   preview_target:()=>{const {shape,width,height}=last_frame?.viewport??config.viewport;return shape==='round'?`round-${Math.round(width)}`:`rect-${Math.round(width)}x${Math.round(height)}`;},
   render:effect=>{const revision=runtime_snapshot().interface_id;if(revision&&revision!==visible_revision){visible_revision=revision;renderer?.set_interface_id(revision);}if(effect.frame.theme_tokens&&effect.frame.theme_tokens!==current_theme){current_theme=effect.frame.theme_tokens;measurement.set_theme(current_theme);apply_audio();}last_frame=effect.frame;dialogs.set_suspended(is_system_priority_frame(effect.frame));entry_overlay?.render();clear_resolved_input_error(effect.frame);const result=renderer?.render(effect.frame);if(result&&!result.ok){report('renderer','render',result.error);throw new Error(result.error.message);}},
   machine_changed:effect=>{
    machine_snapshot=effect.snapshot;
    const tool=machine_snapshot.tool;
    const ready=machine_snapshot.connection_state==='connected'&&machine_snapshot.interface_profile?.status==='ready'&&machine_snapshot.interface_profile.probe;
    const identity=probe_preference_tool?probe_preference_tool():
        tool?.validity==='known'&&tool.value!==null&&Number.isSafeInteger(tool.value)&&tool.value>=0?String(tool.value):undefined;
    host_preview?.observe_history(ready?probe_profile:'',machine_snapshot);
    host_preview?.select_probe(ready&&probe_profile&&identity?probe_profile+':'+identity:'');
    notify();
   },
   activated:async(interface_id,metadata,signal)=>{theme_read.cancel();const loaded_theme=await load_package_theme({content_files:config.content_files,interface_id,metadata,base:config.initial_theme,user_override:config.themes?.[settings.theme]??config.initial_theme,limits:config.limits,signal,report:error=>report('theme','package',error)});if(signal.aborted)return;theme_read.cancel();package_theme=loaded_theme;current_theme=package_theme;measurement.set_theme(current_theme);renderer?.set_theme(current_theme);const themed=enqueue({service:'core',event:{kind:'theme_changed',tokens:current_theme,now_ms:config.now_ms()}});if(!themed.ok)throw new Error('Theme delivery failed');if(controls!=='none')send_controls();},
   prepare_assets:async(interface_id,_metadata,signal)=>{const listed=await config.content_files.paths(interface_id);if(!listed.ok)return listed;for(const path of listed.value){if(!media_type_for(path).startsWith('image/'))continue;const decoded=await assets.acquire({interface_id,path},signal);if(!decoded.ok)return decoded;decoded.value.release();}return success(undefined);},
   committed:(interface_id,metadata)=>{selected_metadata=metadata;selected_interface_id=interface_id;stored_interface_id=undefined;graph.invalidate();phase='ready';authorization.revoke_all();settings={...settings,selected_interface_id:interface_id};void save_settings(settings).catch(error=>report('settings','selection',boundary_error(error,'Save selected interface')));host_preview?.publish_interface_result();notify();},
   open_screen_ai_editor:target=>{void editor.open(target).catch(error=>report('platform','screen_ai_edit',boundary_error(error,'Open screen editor')));},
   content_changed:()=>{graph.invalidate();notify();},
   setting_write:(key,value)=>host_preview?.write_setting(key,value),host_completed:complete_host,allowed_intents:()=>machine_preview_flags?[]:allowed_intents,
   plugin_retired:session_id=>{grant_revisions.delete(session_id);grant_signatures.delete(session_id);},
   plugin_capabilities:(session_id,permissions)=>{if(!(plugins instanceof SerialPluginService))return;if(!grant_revisions.has(session_id)){const context=plugins.set_context(session_id,{locale:config.window.navigator.language||'und',theme_id:current_theme.id,viewport:last_frame?.viewport??config.viewport});if(!context.ok)report('plugin','environment',context.error);}const host=Object.keys(config.plugin_config.capability_policy).filter(name=>config.plugin_config.capability_policy[name]);const operation_caps:Readonly<Record<string,readonly ConnectionSelection['allowed_intents'][number][]>>={'machine.connection':['connect','disconnect'],'machine.movement':['jog'],'machine.homing':['home'],'machine.output':['set_output'],'machine.job':['job_select','job_start','job_pause','job_resume','job_cancel','job_list','stop'],'machine.console':['console_command']};
    const user=host.filter(name=>!name.startsWith('machine.')||name==='machine.observe'||(operation_caps[name]??[]).some(kind=>allowed_intents.includes(kind)));
    const intent_cap:Readonly<Record<string,string>>={job_list:'job.list',job_select:'job.select',job_start:'job.start',job_pause:'job.pause',job_resume:'job.resume',job_cancel:'job.cancel',console_command:'console'};
    const current_machine=machine_snapshot;const machine_caps=host.filter(name=>!name.startsWith('machine.')||name==='machine.observe'||current_machine?.connection_state==='connected'&&(operation_caps[name]??[]).some(kind=>current_machine.capabilities[intent_cap[kind]??kind]===true));const signature=JSON.stringify([permissions,host,user,machine_caps]);if(grant_signatures.get(session_id)===signature)return;grant_signatures.set(session_id,signature);const revision=(grant_revisions.get(session_id)??0)+1;grant_revisions.set(session_id,revision);
    const result=plugins.set_grants(session_id,{declared:permissions,host,user,machine:machine_caps,active:true,revision});if(!result.ok)report('plugin','capability_update',result.error);}
  });
  const consume=(value:ServiceEvent):void=>{
   if(!router)return;
   try{
   if(value.service==='core'){if(!graph.admit(value.event)){report('core','graph_navigation',{code:'stale_graph',message:'The interface changed before graph navigation was dispatched.',retryable:true});notify();return;}const result=runtime.dispatch(value.event.kind==='machine_snapshot'&&machine_preview_flags?{...value.event,snapshot:preview_snapshot(value.event.snapshot,machine_preview_flags,value.event.now_ms)}:value.event);dispatched=runtime.get_snapshot();if(!result.ok)router.dispatch_failed(value,result.error);else for(const effect of result.value)router.core(effect);if(!is_closed())deadlines.update(runtime_snapshot().next_deadline_ms);}
   else if(value.service==='plugin'){const result=plugins.dispatch(value.event);if(!result.ok)router.dispatch_failed(value,result.error);else for(const effect of result.value)router.plugin(effect);}
   else if(machine){const result=machine.dispatch(value.event);if(!result.ok)router.dispatch_failed(value,result.error);else for(const effect of result.value)router.machine(effect);}
   else if(value.event.kind==='request'){router.machine({kind:'request_completed',key:value.event.request.key,result:failure('not_connected','Choose a machine connection in host setup.'),delivery_state:'not_sent'});}
   editor.reconcile();
   notify();
   }finally{dispatched=undefined;}
  };
  // Timers and animation frames wake the host only when `next_deadline_ms` says so; the slow visibility heartbeat below remains the watchdog for services without a deadline (request timeouts, telemetry polling).
  const deadlines=new DeadlineScheduler({now_ms:config.now_ms,hidden:()=>config.document.hidden,set_timeout:(callback,delay)=>config.window.setTimeout(callback,delay),clear_timeout:handle=>config.window.clearTimeout(handle),...(typeof config.window.requestAnimationFrame==='function'?{request_frame:callback=>config.window.requestAnimationFrame(callback),cancel_frame:handle=>config.window.cancelAnimationFrame(handle)}:{}),on_due:()=>{if(is_closed())return;const result=enqueue({service:'core',event:{kind:'tick',now_ms:config.now_ms()}},'tick:core');if(!result.ok)report('core','deadline_tick',result.error);}});construction_cleanup.push(()=>deadlines.dispose());
  // Begin interactive work at the end of the current event. A budget
  // spill still yields to the browser so a busy service cannot monopolise it.
  let draining=false;
  pump=new EventPump(callback=>{
   if(draining){
    const timer=config.window.setTimeout(run,0);
    return ()=>config.window.clearTimeout(timer);
   }
   let cancelled=false;
   queueMicrotask(()=>{if(!cancelled)run();});
   return ()=>{cancelled=true;};
   function run():void{
    draining=true;
    try{callback();}finally{draining=false;}
   }
  },consume,error=>report('pump','dispatch',error),config.limits.max_pending_effects,32);
  host_preview.start();
  const tick=():void=>{const now_ms=config.now_ms();router?.tick(now_ms);for(const service of ['core','machine','plugin'] as const){const result=enqueue({service,event:{kind:'tick',now_ms}},'tick:'+service);if(!result.ok)report(service,'tick',result.error);}};
  lifecycle_cleanup=bind_visibility({document:config.document,window:config.window,tick_ms:250,tick,changed:visible=>{deadlines.refresh();renderer?.set_visible(visible);gamepad?.set_active(visible);if(visible)notify();},unloading:()=>{if(machine_snapshot?.connection_state==='connected')void config.database.settings.put({key:'prior-session.v1',version:1,value:'outcome_unknown'}).catch(()=>undefined);void dispose().catch(()=>undefined);}});
  async function save_settings(value:BrowserSettings):Promise<Result<void>>{
   if(pending_settings_writes>=32){const result=failure('settings_busy','Preference save queue is full. Retry the latest preference after storage becomes available.');if(!result.ok)report('settings','save',result.error);return result;}
   pending_settings_writes++;saving=true;notify();const serialized={theme:value.theme,density:value.density,sound:value.sound,volume:value.volume,...(value.selected_interface_id?{selected_interface_id:value.selected_interface_id}:{})};
   settings_writes=settings_writes.then(()=>settings_repository.write(serialized),()=>settings_repository.write(serialized));const result=await settings_writes;pending_settings_writes--;saving=pending_settings_writes>0;if(!result.ok)report('settings','save',result.error);notify();return result;
  }
  function send_controls():Result<void>{if(is_closed())return failure('disposed','Browser runtime is closed.',false);const result=enqueue({service:'core',event:{kind:'controls_changed',scheme:controls,now_ms:config.now_ms()}},'controls');if(!result.ok)report('input','controls',result.error);return result;}
  function set_controls(scheme:ControlScheme):Result<void>{controls=scheme;if(scheme==='none')entry_controller.cancel();return send_controls();}
  // Panel touch and simulated controls share the firmware editor.
  let entry_overlay:EntryOverlay|undefined;
  const entry_controller=new EntryScreenController({now_ms:config.now_ms,emit:event=>dispatch_raw_input(event),controls:()=>controls,touch_present:true,frame:()=>last_frame,set_timeout:(callback,delay)=>config.window.setTimeout(callback,delay),clear_timeout:handle=>config.window.clearTimeout(handle as number),on_change:()=>entry_overlay?.render()});
  /** Explicit simulation never changes machine service state, plugin observations, or saved connection grants. */
  function set_machine_preview(flags:MachinePreviewFlags|undefined):Result<void>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(flags&&MACHINE_PREVIEW_FLAGS.some(flag=>typeof flags[flag]!=='boolean'))return failure('invalid_preview','Every preview flag must be boolean.',false);
   const next_flags=flags?preview_flags(flags):undefined;
   const baseline=preview_snapshot(machine_snapshot,next_flags??EMPTY_PREVIEW_FLAGS,config.now_ms());
   const effective=next_flags?baseline:(machine_snapshot??{...baseline,interface_profile:{...baseline.interface_profile!,...EMPTY_PREVIEW_FLAGS,status:'unknown' as const,source:''}});
   const result=enqueue({service:'core',event:{kind:'machine_snapshot',snapshot:effective,now_ms:config.now_ms()}},'preview-machine');
   if(!result.ok)return result;
   machine_preview_flags=next_flags;authorization.revoke_all();notify();return result;
  }
  function dispatch_input(event:InputEvent):Result<void>{if(!is_closed()&&entry_controller.intercept(event))return success(undefined);return dispatch_raw_input(event);}
  /** Serialize preference reads and writes per scheme so a late read cannot publish stale bindings. */
  function gesture_operation<T>(scheme:ControlScheme|'favorites',operation:()=>Promise<Result<T>>):Promise<Result<T>>{
   if(is_closed())return Promise.resolve(failure('disposed','Button preference storage is closed.',false));
   if(pending_preference_operations>=16)return Promise.resolve(failure('preferences_busy','Too many pending preference operations. Retry explicitly.',false));
   pending_preference_operations++;
   const pending=gesture_jobs.get(scheme)??Promise.resolve();
   const result=pending.then(operation,operation);gesture_jobs.set(scheme,result);
   void result.finally(()=>{pending_preference_operations--;if(gesture_jobs.get(scheme)===result)gesture_jobs.delete(scheme);}).catch(()=>undefined);
   return result;
  }
  function read_gesture_settings(scheme:ControlScheme):Promise<Result<GestureConfiguration>>{
   return gesture_operation(scheme,async()=>{const result=await gesture_settings.read(scheme);if(result.ok&&!is_closed()){gesture_preferences[scheme]=structuredClone(result.value);preferences=undefined;notify();}return result;});
  }
  function save_gesture_settings(scheme:ControlScheme,value:GestureConfiguration):Promise<Result<void>>{
   const requested=structuredClone(value);
   return gesture_operation(scheme,async()=>{const result=await gesture_settings.write(scheme,requested);if(result.ok&&!is_closed()){gesture_preferences[scheme]=requested;preferences=undefined;notify();}return result;});
  }
  function read_favorites():Promise<Result<FavoriteConfiguration>>{
   return gesture_operation('favorites',async()=>{const result=await favorites_repository.read();if(result.ok&&!is_closed()){favorites=structuredClone(result.value);preferences=undefined;notify();}return result;});
  }
  function save_favorites(value:FavoriteConfiguration):Promise<Result<void>>{
   const requested=structuredClone(value);
   return gesture_operation('favorites',async()=>{const result=await favorites_repository.write(requested);if(result.ok&&!is_closed()){favorites=requested;preferences=undefined;notify();}return result;});
  }
  function dispatch_gesture(action:GestureAction):Result<void>{
   if(is_closed())return failure('disposed','Browser runtime is closed.',false);
   return enqueue({service:'core',event:{kind:'gesture_action',action,favorites,...(gesture_preferences[controls]?{configuration:gesture_preferences[controls]}:{}),now_ms:config.now_ms()}},'gesture');
  }
  function dispatch_raw_input(event:InputEvent):Result<void>{if(is_closed())return failure('disposed','Browser runtime is closed.',false);const result=enqueue({service:'core',event:{kind:'input',event,now_ms:config.now_ms()}},event.kind==='pointer_move'?`input:pointer:${event.id}`:undefined);if(!result.ok)report('input','dispatch',result.error);return result;}
  function mount(surface:HTMLElement,display?:Pick<Viewport,'width'|'height'|'shape'|'round_layout'>):Result<()=>void>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(display&&(!Number.isInteger(display.width)||!Number.isInteger(display.height)||display.width<128||display.height<128||display.width>4096||display.height>4096||!['rect','round'].includes(display.shape)))return failure('invalid_viewport','Display geometry must be between 128 and 4096 pixels with a supported shape.',false);
   mount_cleanup?.();
   const owned:(()=>void)[]=[];
   let owned_renderer:SceneRenderer|undefined;
   let owned_gamepad:GamepadAdapter|undefined;
   let released=false;
   const release=():void=>{
    if(released)return;released=true;
    for(const cleanup of owned.reverse()){try{cleanup();}catch(error){report('renderer','unmount',boundary_error(error,'Release browser surface resource'));}}
    if(renderer===owned_renderer)renderer=undefined;
    if(gamepad===owned_gamepad)gamepad=undefined;
    if(mount_cleanup===release)mount_cleanup=undefined;
   };
   try{
    const scene=config.document.createElement('div');scene.className='runtime-scene';surface.append(scene);owned.push(()=>scene.remove());
    owned_renderer=new SceneRenderer(scene,assets,current_theme,error=>report('renderer','scene',error),config.limits.max_nodes,config.limits.max_draw_primitives,undefined,measurement);
    const mounted_renderer=owned_renderer;renderer=mounted_renderer;owned.push(()=>mounted_renderer.dispose());
    if(visible_revision)mounted_renderer.set_interface_id(visible_revision);
    if(last_frame){const rendered=mounted_renderer.render(last_frame);if(!rendered.ok)report('renderer','mount_frame',rendered.error);}
    const mounted_overlay=new EntryOverlay(surface,entry_controller,()=>last_frame);entry_overlay=mounted_overlay;owned.push(()=>{if(entry_overlay===mounted_overlay)entry_overlay=undefined;mounted_overlay.dispose();});
    owned.push(bind_focus({surface:scene,now_ms:config.now_ms,emit:dispatch_input}));
    owned.push(bind_modality({surface:scene,has_focus:()=>last_frame?.focus_id!==undefined,now_ms:config.now_ms,emit:dispatch_input}));
    owned.push(bind_pointer({surface:scene,frame:()=>last_frame,now_ms:config.now_ms,emit:dispatch_input,open_context_menu:()=>dispatch_gesture({kind:'screen_context_menu'}).ok}));
    owned.push(bind_scroll({surface:scene,frame:()=>last_frame,now_ms:config.now_ms,emit:dispatch_input}));
    owned.push(bind_keyboard({surface:scene,frame:()=>last_frame,now_ms:config.now_ms,emit:dispatch_input}));
    owned.push(bind_composition({surface:scene,now_ms:config.now_ms,emit:dispatch_input,report:error=>report('input','text',error),max_text_bytes:config.limits.max_string_bytes}));
    owned_gamepad=new GamepadAdapter(config.window,()=>config.window.navigator.getGamepads?.()??[],config.now_ms,event=>{note_modality(scene,event);return dispatch_input(event);},()=>scene.contains(config.document.activeElement),error=>report('input','gamepad',error));
    const mounted_gamepad=owned_gamepad;gamepad=mounted_gamepad;owned.push(()=>mounted_gamepad.dispose());mounted_gamepad.set_active(!config.document.hidden);
    const resize=():void=>{
     if(released)return;
     const bounds=surface.getBoundingClientRect();
     const viewport:Viewport={...config.viewport,width:display?.width??Math.max(1,Math.floor(bounds.width)),height:display?.height??Math.max(1,Math.floor(bounds.height)),shape:display?.shape??config.viewport.shape,...(display?.round_layout?{round_layout:display.round_layout}:{}),scale:Math.min(4,Math.max(1,config.window.devicePixelRatio)),density:settings.density,orientation:(display?.width??bounds.width)>=(display?.height??bounds.height)?'landscape':'portrait'};
     measurement.set_environment(viewport.scale,config.window.navigator.language||'und');const result=enqueue({service:'core',event:{kind:'viewport_changed',viewport,now_ms:config.now_ms()}},'viewport');if(!result.ok)report('renderer','resize',result.error);
     if(controls!=='none')send_controls();
    };
    const observer=config.create_resize_observer(resize);owned.push(()=>observer.disconnect());observer.observe(surface);
    config.window.addEventListener('resize',resize);owned.push(()=>config.window.removeEventListener('resize',resize));resize();
    mount_cleanup=release;return success(release);
   }catch(error){release();return {ok:false,error:boundary_error(error,'Mount browser runtime surface')};}
  }
  async function select_package(selection:PackageSelection):Promise<Result<void>>{
   if(selecting||lookup.busy||is_closed()){if(selection.kind==='source')selection.source.dispose();return is_closed()?failure('disposed','Browser application is closed.',false):failure('package_busy','A package selection is already in progress.');}
   selecting=true;phase='importing';host_error=undefined;notify();
   try{const result=await router!.select(selection.kind==='source'?{source:selection.source,...(selection.interface_id?{interface_id:selection.interface_id}:{})}:{interface_id:selection.interface_id});if(!result.ok){if(!is_closed())phase=selected_interface_id?'ready':'failed';report('package','select',result.error);return result;}return success(undefined);}
   catch(error){if(selection.kind==='source')selection.source.dispose();const result={ok:false as const,error:boundary_error(error,'Select package')};if(!is_closed())phase=selected_interface_id?'ready':'failed';report('package','select',result.error);return result;}
   finally{selecting=false;notify();}
  }
  async function host_machine(intent:{kind:'connect'|'disconnect'}|{kind:'query';query_kind:'machine_config'}):Promise<Result<JsonValue>>{
   if(is_closed())return failure('disposed','Connection owner is closed.',false);const key=registry.allocate();if(!key.ok)return key;const result=new Promise<Result<JsonValue>>(resolve=>{const timer=config.window.setTimeout(()=>{host_operations.delete(key_id(key.value));router?.cancel('platform',key.value);resolve(failure('operation_timeout','Connection operation timed out; reconcile the connection before retrying.'));},(intent.kind==='query'?Math.max(15000,config.transport_limits.read_timeout_ms)+config.transport_limits.write_timeout_ms:config.transport_limits.connect_timeout_ms)+1000);host_operations.set(key_id(key.value),{resolve,timer});});try{router!.machine_request('platform',key.value,intent);}catch(error){complete_host(key.value,{ok:false,error:boundary_error(error,'Admit connection request')});}return result;
  }
  async function request_connection(selection:ConnectionSelection):Promise<Result<JsonValue>>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(connection_changing||machine_snapshot&& !['disconnected','error'].includes(machine_snapshot.connection_state))return failure('connection_busy','Disconnect the owned machine session before changing profiles.');
   connection_changing=true;
   try{if(machine){enqueue({service:'machine',event:{kind:'shutdown',now_ms:config.now_ms()}});pump!.drain_shutdown();await transport.close_owned();if(is_closed())return failure('disposed','Connection change retired during cleanup.',false);machine.dispose();}machine=undefined;machine_snapshot=undefined;authorization.revoke_all();allowed_intents=[];
    // Apply host restrictions before the first snapshot, including reconnects.
    const capabilities=restrict_capabilities({...selection.profile.capabilities,'query.machine_config':selection.profile.firmware_generation!=='unknown'},selection.allowed_intents);
    const qualification=selection.probe_qualification??config.probe_qualification;
    // The coordinated cycle owns its individual legs. Never grant a
    // standalone probe_search intent to the screen on its behalf.
    if(qualification&&capabilities.probe_cycle&&selection.profile.capabilities.probe_search)capabilities.probe_search=true;
    const probing=qualification&&capabilities.probe_cycle&&selection.allowed_intents.includes('stop')&&capabilities.probe_search;
    if(!probing&&capabilities.probe_cycle)capabilities.probe_cycle=false;
    if(!selection.allowed_intents.includes('set_work_offset')&&capabilities.probe_write)capabilities.probe_write=false;
    const machine_config={profile:{...selection.profile,capabilities},limits:config.transport_limits,telemetry_policy:{stale_after_ms:5000,poll_interval_ms:1000,running_poll_interval_ms:300},authorization_port:authorization};
    const created_machine=probing&&qualification?create_probing_machine(machine_config,qualification):create_machine_service(machine_config);
    if(!created_machine.ok){report('machine','configuration',created_machine.error);return created_machine;}machine=created_machine.value;
    const machine_transport=selection.profile.transport;
    transport.refresh_probe_observation=probing?selection.refresh_probe_observation:undefined;
    probe_preference_tool=probing?selection.probe_preference_tool:undefined;
    const endpoint=machine_transport.kind==='serial'?machine_transport.port_id:
        machine_transport.kind==='websocket'?machine_transport.url:machine_transport.base_url;
    probe_profile=endpoint?JSON.stringify([selection.profile.id,endpoint,selection.profile.firmware_version]):'';
    connection_transport=selection.profile.transport.kind;
    const opened=await host_machine({kind:'connect'});
    if(!opened.ok)return opened;
    // Record a session that could carry commands before granting content or plugins command authority.
    try{await config.database.settings.put({key:'prior-session.v1',version:1,value:'outcome_unknown'});}catch(error){report('storage','session_receipt',boundary_error(error,'Save prior-session uncertainty marker'));}
    if(is_closed())return failure('disposed','Connection change retired.',false);
    allowed_intents=selection.allowed_intents.filter(kind=>!['connect','disconnect'].includes(kind));
    return opened;
   }catch(error){const result={ok:false as const,error:boundary_error(error,'Configure machine connection')};report('machine','connection',result.error);return result;}finally{connection_changing=false;notify();}
  }
  function recover_storage(options:RecoverStorageOptions={}):Promise<Result<void>>{
   if(recovery_promise)return recovery_promise;
   recovery_promise=recover_storage_once(options.restore_selection!==false).finally(()=>{recovery_promise=undefined;});return recovery_promise;
  }
  async function recover_storage_once(restore_selection:boolean):Promise<Result<void>>{
   if(is_closed())return failure('disposed','Browser storage owner is closed.',false);
   try{await config.database.open();if(is_closed())return failure('disposed','Browser storage owner retired.',false);const restored_favorites=await read_favorites();if(!restored_favorites.ok)report('settings','favorites_restore',restored_favorites.error);const restored=await settings_repository.read();if(restored.ok){settings=restored.value;apply_audio();}else report('settings','restore',restored.error);
    const prior=await config.database.settings.get('prior-session.v1');prior_outcome_unknown=prior?.value==='outcome_unknown';const restored_theme=config.themes?.[settings.theme];if(restored_theme){const applied=await update_settings(settings,restored_theme);if(!applied.ok)report('settings','restore_theme',applied.error);}
    // Restart recovery (plan A9): reopen the remembered interface when its files are still stored; nothing to verify.
    const remembered=settings.selected_interface_id;if(!remembered||selected_interface_id||selecting){notify();return success(undefined);}
    const stored=await config.content_files.paths(remembered);if(is_closed())return failure('disposed','Storage recovery retired.',false);
    if(!stored.ok||!stored.value.includes('package.yaml')){notify();return success(undefined);}
    // Without restore_selection the stored interface is only offered (stored_interface_id); the user starts it.
    stored_interface_id=remembered;notify();return restore_selection?select_package({kind:'stored',interface_id:remembered}):success(undefined);
   }catch(error){const result={ok:false as const,error:boundary_error(error,'Open browser storage; close other tabs if an upgrade is blocked')};phase=selected_interface_id?'ready':'failed';report('storage','open',result.error);return result;}
  }
  function profile_operation<T>(operation:()=>Promise<Result<T>>):Promise<Result<T>>{
   if(is_closed())return Promise.resolve(failure('disposed','Connection profile storage is closed.',false));
   if(profile_jobs.size>=16)return Promise.resolve(failure('profile_busy','Too many pending connection-profile operations. Retry explicitly.'));
   const pending=Promise.resolve().then(operation).catch(error=>{const translated=boundary_error(error,'Connection profile storage');report('storage','connection_profile',translated);return {ok:false as const,error:translated};}).finally(()=>profile_jobs.delete(pending));
   profile_jobs.add(pending);return pending;
  }
  async function update_settings(value:BrowserSettings,theme?:ThemeTokens):Promise<Result<void>>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(!Number.isFinite(value.density)||value.density<0.5||value.density>2||!Number.isFinite(value.volume)||value.volume<0||value.volume>1)return failure('invalid_settings','Density or sound volume is out of range.',false);
   settings={theme:value.theme,density:value.density,sound:value.sound,volume:value.volume,...(settings.selected_interface_id?{selected_interface_id:settings.selected_interface_id}:{})};apply_audio();
   if(theme){const signal=theme_read.begin();const resolved_theme=selected_interface_id&&selected_metadata?await load_package_theme({content_files:config.content_files,interface_id:selected_interface_id,metadata:selected_metadata,base:theme,user_override:theme,limits:config.limits,signal,report:error=>report('theme','preference',error)}):theme;if(signal.aborted||is_closed())return failure('cancelled','Preference update was superseded.');current_theme=resolved_theme;measurement.set_theme(current_theme);renderer?.set_theme(current_theme);const result=enqueue({service:'core',event:{kind:'theme_changed',tokens:current_theme,now_ms:config.now_ms()}});if(!result.ok)return result;}
   const viewport=last_frame?.viewport??config.viewport;const queued=enqueue({service:'core',event:{kind:'viewport_changed',viewport:{...viewport,density:settings.density},now_ms:config.now_ms()}},'viewport');if(!queued.ok)return queued;return save_settings(settings);
  }
  function dispose():Promise<Result<void>>{
   if(dispose_promise)return dispose_promise;
   dispose_promise=(async()=>{
    phase='disposing';let cleanup_failed=false;
    const release=(operation:string,cleanup:()=>void):void=>{try{cleanup();}catch(error){cleanup_failed=true;report('platform',operation,boundary_error(error,'Release '+operation));}};
    host_preview?.dispose();
    release('interface_lookup', lookup.dispose);
    release('editor', editor.close);
    deadlines.dispose();theme_read.cancel();if(fatal_shutdown_timer!==undefined)config.window.clearTimeout(fatal_shutdown_timer);fatal_shutdown_timer=undefined;notify();
    release('lifecycle',()=>lifecycle_cleanup?.());lifecycle_cleanup=undefined;release('surface',()=>{entry_controller.dispose();mount_cleanup?.();});mount_cleanup=undefined;
    release('pending_events',()=>pump!.drain_shutdown());const now_ms=config.now_ms();
    for(const service of ['core','plugin','machine'] as const){const result=enqueue({service,event:{kind:'shutdown',now_ms}});if(!result.ok){cleanup_failed=true;report(service,'shutdown',result.error);}}
    release('shutdown_events',()=>pump!.drain_shutdown());release('authorization',()=>authorization.revoke_all());release('dialogs',()=>dialogs.dispose());
    const cleanup=await Promise.allSettled([Promise.resolve().then(()=>router!.dispose()),Promise.resolve().then(()=>transport.dispose()),Promise.resolve().then(()=>audio.dispose()),settings_writes,recovery_promise??Promise.resolve(),...profile_jobs,...gesture_jobs.values()]);
    if(cleanup.some(result=>result.status==='rejected'||result.status==='fulfilled'&&result.value&&typeof result.value==='object'&&'ok'in result.value&&!result.value.ok))cleanup_failed=true;
    release('completion_events',()=>pump!.drain_shutdown());
    for(const [id,pending]of host_operations){release('connection_timer',()=>config.window.clearTimeout(pending.timer));pending.resolve(failure('cancelled','Host operation retired during application shutdown.'));host_operations.delete(id);}
    const resources:readonly [string,()=>void][]=[['plugin_engine',()=>plugin_engine.dispose()],['plugins',()=>plugins.dispose()],['machine',()=>machine?.dispose()],['runtime',()=>runtime.dispose()],['event_pump',()=>pump!.dispose()],['request_registry',()=>registry.dispose()],['images',()=>assets.dispose()],['measurement',()=>measurement.dispose()],['content_files',()=>config.content_files.dispose()]];
    for(const [operation,cleanup_resource]of resources)release(operation,cleanup_resource);
    await diagnostics.dispose();release('database',()=>config.database.close());phase='disposed';notify();subscribers.clear();
    return cleanup_failed?failure('cleanup_failed','Application resources retired; one cleanup operation reported failure.'):success(undefined);
   })();return dispose_promise;
  }
  construction_cleanup.commit();
  return success({set_interface_catalogue:(entries,resolve)=>{if(is_closed())return failure('disposed','Browser runtime is closed.',false);if(selecting||lookup.busy)return failure('package_busy','Wait for interface selection to finish.');if(entries.length>64||new Set(entries.map(entry=>entry.id)).size!==entries.length||entries.some(entry=>!decode_interface_metadata(new TextEncoder().encode(JSON.stringify(entry)),entry.id,config.limits).ok))return failure('interface_catalogue_invalid','Invalid interface catalogue.',false);const admitted=entries.map(entry=>({...entry}));lookup.set_source(resolve);host_preview?.set_interface_catalogue(admitted);notify();return success(undefined);},set_network_override:(next:NetworkOverride)=>{if(is_closed())return failure('disposed','Browser runtime is closed.',false);host_preview?.set_network_override(next);notify();return success(undefined);},reset_preview_settings:()=>{if(is_closed())return failure('disposed','Browser runtime is closed.',false);host_preview?.reset_settings();notify();return success(undefined);},set_machine_preview,mount,select_package,get_interface_graph:graph.get_interface_graph,read_interface_screen_yaml:graph.read_interface_screen_yaml,navigate_interface_screen:graph.navigate_interface_screen,request_connection,list_connection_profiles:()=>profile_operation(()=>profiles.list()),save_connection_profile:profile=>profile_operation(()=>profiles.save(profile)),disconnect:()=>host_machine({kind:'disconnect'}),refresh_machine_configuration:()=>host_machine({kind:'query',query_kind:'machine_config'}),pick_serial_port:()=>transport.pick_serial_port(),dispatch_input,dispatch_gesture,read_gesture_settings,save_gesture_settings,read_favorites,save_favorites,set_controls,get_host_snapshot:snapshot,subscribe(listener){if(is_closed()){listener(snapshot());return ()=>undefined;}subscribers.add(listener);listener(snapshot());return ()=>subscribers.delete(listener);},update_settings,unlock_audio:()=>audio.unlock(),recover_storage,use_ephemeral_storage(options){if(is_closed())return failure('disposed','Package storage is closed.',false);if(selected_interface_id||selecting)return failure('storage_busy','Choose temporary storage before selecting a package.');config.content_files.use_ephemeral(options);notify();return success(undefined);},dispose});
 }catch(error){construction_cleanup.rollback();return {ok:false,error:boundary_error(error,'Construct browser application')};}
}
