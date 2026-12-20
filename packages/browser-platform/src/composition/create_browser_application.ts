import { is_system_priority_frame } from './alarm_frame';
import { restrict_capabilities } from './host_restrictions';
import { EMPTY_PREVIEW_FLAGS, MACHINE_PREVIEW_FLAGS, preview_flags, preview_snapshot, type MachinePreviewFlags } from './machine_preview';
import { read_interface_graph, type InterfaceGraph } from './interface_graph';
import { HostPreview, type NetworkOverride } from './host_preview';
import { COMPONENT_REGISTRY } from '@smoothie-control/contracts';
import { decode_interface_metadata, decode_screen, create_runtime, normalize_content_path, type ScreenAiEditTarget } from '@smoothie-control/core';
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
import { ScreenAiEditController } from '../content/screen_ai_edit_controller';
import { build_screen_ai_preview } from '../content/screen_ai_preview';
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
interface InterfaceSelectionLookup {start_timer?:number;lookup_timer?:number;}
/** Construct services without loading content, prompting permission or opening a machine. */
export function create_browser_application(config:BrowserApplicationConfig):Result<BrowserApplication>{
 const construction_cleanup:(()=>void)[]=[];
 try{
  if(!Number.isSafeInteger(config.now_ms())||config.now_ms()<0)return failure('invalid_clock','Browser clock must return safe monotonic milliseconds.',false);
  const registry=new SessionRegistry(config.limits.max_pending_effects);construction_cleanup.push(()=>registry.dispose());
  const authorization=new BrowserAuthorizationPolicy(()=>config.crypto.randomUUID());construction_cleanup.push(()=>authorization.revoke_all());
  const diagnostics=new DiagnosticRepository(config.database,config.now_ms);construction_cleanup.push(()=>diagnostics.dispose());
  const profiles=new ConnectionProfiles(config.database);const settings_repository=new SettingsRepository(config.database);const gesture_settings=new GestureSettingsRepository(config.database);const favorites_repository=new FavoritesRepository(config.database);
  let pump:EventPump|undefined;let router:EffectRouter|undefined;let renderer:SceneRenderer|undefined;let last_frame:RenderFrame|undefined;let machine:MachineService|undefined;let machine_snapshot:MachineSnapshot|undefined;
  let recovery_promise:Promise<Result<void>>|undefined;const profile_jobs=new Set<Promise<unknown>>();
  let phase:HostSnapshot['phase']='idle';let host_error:ScError|undefined;let selected_interface_id:string|undefined;let stored_interface_id:string|undefined;let settings:BrowserSettings={...DEFAULT_SETTINGS};let saving=false;let prior_outcome_unknown=false;let current_theme=config.initial_theme;let package_theme:ThemeTokens|undefined;let selected_metadata:PackageMetadata|undefined;
  let connection_transport:HostSnapshot['connection_transport'];
  let allowed_intents:ConnectionSelection['allowed_intents']=[];let visible_revision:string|undefined;let mount_cleanup:(()=>void)|undefined;let lifecycle_cleanup:(()=>void)|undefined;let gamepad:GamepadAdapter|undefined;let dispose_promise:Promise<Result<void>>|undefined;let interface_selection:InterfaceSelectionLookup|undefined;let selecting=false;let connection_changing=false;let theme_controller:AbortController|undefined;let theme_generation=0;let fatal_shutdown_timer:number|undefined;let pending_settings_writes=0;let settings_writes:Promise<Result<void>>=Promise.resolve(success(undefined));
  const grant_revisions=new Map<number,number>();const grant_signatures=new Map<number,string>();const subscribers=new Set<(snapshot:HostSnapshot)=>void>();const host_operations=new Map<string,{resolve:(result:Result<JsonValue>)=>void;timer:number}>();
  const is_closed=():boolean=>phase==='disposing'||phase==='disposed';
  let interface_graph:InterfaceGraph|undefined;
  let graph_reading:{readonly interface_id:string;readonly generation:number;readonly result:Promise<Result<InterfaceGraph>>}|undefined;
  let machine_preview_flags:MachinePreviewFlags|undefined;
  /** PREVIEW-ONLY simulated settings, network and live data (see host_preview.ts). */
  let host_preview:HostPreview|undefined;
  let graph_navigation: {event:Extract<import('@smoothie-control/contracts').CoreEvent,{kind:'navigate'}>;interface_id:string}|undefined;
  const gesture_preferences:Partial<Record<ControlScheme,GestureConfiguration>>={};
  const gesture_jobs=new Map<ControlScheme|'favorites',Promise<unknown>>();
  let favorites:FavoriteConfiguration={version:1,entries:[]};
  let pending_preference_operations=0;
  // Preference snapshots are immutable. Writers replace the values and invalidate the snapshot.
  let preferences:Pick<HostSnapshot,'favorites'|'gesture_preferences'>|undefined;
  const preference_snapshot=():Pick<HostSnapshot,'favorites'|'gesture_preferences'>=>
   preferences??=freeze_preferences(structuredClone({favorites,gesture_preferences}));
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
  if(!created.ok){for(const cleanup of construction_cleanup.reverse())cleanup();return created;}const runtime=created.value;construction_cleanup.push(()=>runtime.dispose());
  const plugins_created=create_plugin_service({registry:component_registry,...config.plugin_config});if(!plugins_created.ok){for(const cleanup of construction_cleanup.reverse())cleanup();return plugins_created;}const plugins=plugins_created.value;construction_cleanup.push(()=>plugins.dispose());
  const bound=bind_browser_engine(plugins,{worker_url:config.plugin_worker_url,now_ms:config.now_ms,enqueue:event=>{const accepted=enqueue({service:'plugin',event});if(!accepted.ok){report('plugin','worker_queue',accepted.error);if('session_id'in event)bound.ok&&bound.value.terminate(event.session_id);}},...(config.worker_factory?{worker_factory:config.worker_factory}:{})});
  if(!bound.ok){for(const cleanup of construction_cleanup.reverse())cleanup();return bound;}const plugin_engine=bound.value;construction_cleanup.push(()=>plugin_engine.dispose());
  const audio=new AudioService(config.create_audio_context,config.content_files);
  // The device setting is the master switch; the theme can only silence or lower it (the firmware applies the same rule).
  const apply_audio=()=>audio.configure(settings.sound&&current_theme.sound.enabled,Math.min(settings.volume,current_theme.sound.volume));construction_cleanup.push(()=>{void audio.dispose().catch(()=>undefined);});
  const dialogs=new DialogService(config.document,config.limits.max_dialogs);construction_cleanup.push(()=>dialogs.dispose());
  const screen_edits=new ScreenEditService(config.content_files,{limits:config.limits,registry:component_registry});
  let active_ai_editor: {target:ScreenAiEditTarget; controller:ScreenAiEditController}|undefined;
  const current_edit_target=(target:ScreenAiEditTarget):boolean=>{
   const visible=runtime.get_snapshot();
   return !is_closed()&&visible.session_id===target.session_id&&visible.screen_instance_id===target.screen_instance_id&&
    visible.interface_id===target.interface_id&&visible.screen_path===target.path;
  };
  /** Capture the live screen and compose local-only preview and publication ports. */
  async function open_ai_editor(target:ScreenAiEditTarget):Promise<void>{
   const host=config.screen_ai_editor;
   if(!host||!current_edit_target(target))return;
   const captured=await screen_edits.capture_ai_edit(target);
   if(!current_edit_target(target))return;
   if(!captured.ok){report('platform','screen_ai_edit',captured.error);return;}
   // The core emits the editor request while returning from the context-menu screen.
   const original_frame=last_frame;
   if(!original_frame||original_frame.screen_instance_id!==target.screen_instance_id){
    report('platform','screen_ai_edit',{code:'edit_stale',message:'The original screen is no longer available to compare.',retryable:true});
    return;
   }
   const arguments_:Record<string,string>=Object.create(null);
   for(const [name,value] of Object.entries(target.parameters))if(typeof value==='string')arguments_[name]=value;
   const parameterized=Object.keys(arguments_).length>0;
   const declaration=parameterized ? decode_screen(captured.value.base,config.limits,target.path,{registry:component_registry}) : undefined;
   if(declaration&&!declaration.ok){report('platform','screen_ai_edit',declaration.error);return;}
   const refresh=():void=>{
    interface_graph=undefined;
    if(current_edit_target(target)){
     const queued=enqueue({service:'core',event:{kind:'reload_edited_screen',session_id:target.session_id,screen_instance_id:target.screen_instance_id,now_ms:config.now_ms()}});
     if(!queued.ok)report('core','reload_edited_screen',queued.error);
    }
    notify();
   };
   const opened=ScreenAiEditController.open_captured(target,captured.value,{
    is_current:current_edit_target,
    generate:(origin,attempt,signal)=>host.generate(origin,attempt,signal,original_frame.viewport),
    saved:refresh,
    preview:async(original,candidate,scope)=>build_screen_ai_preview({
     path:target.path,original,candidate,arguments:arguments_,
     render_baseline:scope==='all_versions'&&(parameterized||captured.value.base_sha256!==target.content_sha256),
     environment:{
      config:{viewport:original_frame.viewport,limits:config.limits,theme:original_frame.theme_tokens??current_theme,measurement_port:measurement,...(config.locale?{locale:config.locale}:{})},
      registry:component_registry,registry_sha256:typeof host.registry_sha256==='function'?await host.registry_sha256():host.registry_sha256,...(machine_snapshot?{machine:machine_snapshot}:{}),
      read_local:async path=>{
       const normalized=normalize_content_path(path);if(!normalized.ok)return normalized;
       const file=await config.database.content_files.get([target.interface_id,normalized.value]);
       return file?success(file.bytes):failure('content_missing','A local preview dependency is unavailable.');
      },
     },
    }),
   });
   if(!opened.ok){report('platform','screen_ai_edit',opened.error);return;}
   active_ai_editor?.controller.close();
   active_ai_editor={target,controller:opened.value};
   try {
    host.show({target,controller:opened.value,original_frame,parameters:declaration?.value.parameters,stale_override:captured.value.stale_override,
     saved_override_count:captured.value.saved_override_count,
     paint:(surface,frame)=>{
      const preview_assets=new AssetCache({
       generation:id=>config.content_files.generation(id),
       read:async(_id,path,max_bytes,signal)=>{
        const normalized=normalize_content_path(path);if(!normalized.ok)return normalized;
        const row=await config.database.content_files.get([target.interface_id,normalized.value]);
        if(signal?.aborted)return failure('cancelled','Preview asset read cancelled.');
        return row&&row.bytes.byteLength<=max_bytes?success(row.bytes):failure('content_missing','Local preview asset unavailable.');
       },
      },config.decode_image,config.object_urls,config.package_limits.max_decoded_pixels,()=>undefined);
      const painter=new SceneRenderer(surface,preview_assets,frame.theme_tokens??current_theme,error=>report('renderer','screen_ai_preview',error),
       config.limits.max_nodes,config.limits.max_draw_primitives,undefined,measurement);
      surface.inert=true;
      const cleanup=()=>{painter.dispose();preview_assets.dispose();};
      const painted=painter.render(frame);
      if(!painted.ok){cleanup();return painted;}
      return success(cleanup);
     },
     undo:async(scope,edit_id)=>{
      const result=await captured.value.undo(scope,edit_id);
      if(result.ok)refresh();
      return result;
     }});
   } catch(error) {
    opened.value.close();active_ai_editor=undefined;
    report('platform','screen_ai_edit',boundary_error(error,'Show screen editor'));
   }
  }
  const transport=new TransportRegistry(config.environment,{limits:config.transport_limits,now_ms:config.now_ms,emit:event=>{const result=enqueue({service:'machine',event});if(!result.ok)report('transport','event_queue',result.error,'key' in event?event.key:undefined);return result;}},()=>config.crypto.randomUUID());construction_cleanup.push(()=>{void transport.dispose().catch(()=>undefined);});
  const complete_host=(key:RequestKey,result:Result<JsonValue>):void=>{const pending=host_operations.get(key_id(key));if(!pending)return;host_operations.delete(key_id(key));config.window.clearTimeout(pending.timer);pending.resolve(result);};
  host_preview=new HostPreview({now_ms:config.now_ms,set_timeout:(callback,delay)=>config.window.setTimeout(callback,delay),clear_timeout:handle=>{if(handle!==undefined)config.window.clearTimeout(handle as number);},
   select_interface:request_interface_selection,
   interface_catalogue:config.interface_catalogue,
   active_interface:()=>selected_interface_id?.replace(/^builtin:/,''),
   storage:(()=>{try{return config.window.localStorage;}catch{return undefined;}})(),
   ...(typeof config.window.fetch==='function'?{fetch:(url:string,init:{signal:AbortSignal})=>config.window.fetch(url,{signal:init.signal,cache:'no-store'})}:{}),
   emit:(root,value,rejected)=>{const result=enqueue({service:'core',event:{kind:'host_root_changed',root,value,...(rejected&&rejected.length?{rejected:[...rejected]}:{}),now_ms:config.now_ms()}},root==='settings'?undefined:'host-root:'+root);if(!result.ok)report('platform','host_root',result.error);},changed:()=>notify()});
  router=new EffectRouter({config,registry,authorization,transport,audio,dialogs,screen_edits,enqueue,snapshot:runtime_snapshot,report,
   preview_target:()=>{const {shape,width,height}=last_frame?.viewport??config.viewport;return shape==='round'?`round-${Math.round(width)}`:`rect-${Math.round(width)}x${Math.round(height)}`;},
   render:effect=>{const revision=runtime_snapshot().interface_id;if(revision&&revision!==visible_revision){visible_revision=revision;renderer?.set_interface_id(revision);}if(effect.frame.theme_tokens&&effect.frame.theme_tokens!==current_theme){current_theme=effect.frame.theme_tokens;measurement.set_theme(current_theme);apply_audio();}last_frame=effect.frame;dialogs.set_suspended(is_system_priority_frame(effect.frame));entry_overlay?.render();clear_resolved_input_error(effect.frame);const result=renderer?.render(effect.frame);if(result&&!result.ok){report('renderer','render',result.error);throw new Error(result.error.message);}},
   machine_changed:effect=>{machine_snapshot=effect.snapshot;notify();},
   activated:async(interface_id,metadata,signal)=>{package_theme=await load_package_theme({content_files:config.content_files,interface_id,metadata,base:config.initial_theme,user_override:config.themes?.[settings.theme]??config.initial_theme,limits:config.limits,signal,report:error=>report('theme','package',error)});if(signal.aborted)return;current_theme=package_theme;measurement.set_theme(current_theme);renderer?.set_theme(current_theme);const themed=enqueue({service:'core',event:{kind:'theme_changed',tokens:current_theme,now_ms:config.now_ms()}});if(!themed.ok)throw new Error('Theme delivery failed');if(controls!=='none')send_controls();},
   prepare_assets:async(interface_id)=>{const listed=await config.content_files.paths(interface_id);if(!listed.ok)return listed;for(const path of listed.value){if(!media_type_for(path).startsWith('image/'))continue;const decoded=await assets.acquire({interface_id,path});if(!decoded.ok)return decoded;decoded.value.release();}return success(undefined);},
   committed:(interface_id,metadata)=>{selected_metadata=metadata;selected_interface_id=interface_id;stored_interface_id=undefined;interface_graph=undefined;phase='ready';authorization.revoke_all();settings={...settings,selected_interface_id:interface_id};void save_settings(settings).catch(error=>report('settings','selection',boundary_error(error,'Save selected interface')));host_preview?.publish_interface_result();notify();},
   open_screen_ai_editor:target=>{void open_ai_editor(target).catch(error=>report('platform','screen_ai_edit',boundary_error(error,'Open screen editor')));},
   content_changed:()=>{interface_graph=undefined;notify();},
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
   if(value.service==='core'){if(graph_navigation?.event===value.event){const expected=graph_navigation.interface_id;graph_navigation=undefined;if(selecting||selected_interface_id!==expected||runtime.get_snapshot().interface_id!==expected){report('core','graph_navigation',{code:'stale_graph',message:'The interface changed before graph navigation was dispatched.',retryable:true});notify();return;}}const result=runtime.dispatch(value.event.kind==='machine_snapshot'&&machine_preview_flags?{...value.event,snapshot:preview_snapshot(value.event.snapshot,machine_preview_flags,value.event.now_ms)}:value.event);dispatched=runtime.get_snapshot();if(!result.ok)router.dispatch_failed(value,result.error);else for(const effect of result.value)router.core(effect);if(!is_closed())deadlines.update(runtime_snapshot().next_deadline_ms);}
   else if(value.service==='plugin'){const result=plugins.dispatch(value.event);if(!result.ok)router.dispatch_failed(value,result.error);else for(const effect of result.value)router.plugin(effect);}
   else if(machine){const result=machine.dispatch(value.event);if(!result.ok)router.dispatch_failed(value,result.error);else for(const effect of result.value)router.machine(effect);}
   else if(value.event.kind==='request'){router.machine({kind:'request_completed',key:value.event.request.key,result:failure('not_connected','Choose a machine connection in host setup.'),delivery_state:'not_sent'});}
   if(active_ai_editor&&!current_edit_target(active_ai_editor.target)){
    active_ai_editor.controller.close();active_ai_editor=undefined;
   }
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
  // Preview-only counterpart of the firmware entry screen: while a control scheme is simulated, activating a text or number field opens it instead of the native input (input/entry_screen.ts).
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
  async function get_interface_graph():Promise<Result<InterfaceGraph>>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   const selected_id=selected_interface_id;const metadata=selected_metadata;
   if(!selected_id||!metadata)return failure('no_package','Select an interface package first.',false);
   if(snapshot().phase==='importing'||runtime.get_snapshot().interface_id!==selected_id)return failure('package_busy','Interface activation is in progress.');
   if(interface_graph?.interface_id===selected_id&&interface_graph.generation===config.content_files.generation(selected_id))return success(interface_graph);
   // Callers that ask while the screens are being read share that one reading.
   const generation=config.content_files.generation(selected_id);
   if(graph_reading?.interface_id!==selected_id||graph_reading.generation!==generation){
    const reading={interface_id:selected_id,generation,result:read_interface_graph(config.content_files,selected_id,metadata,config.limits,config.registry??COMPONENT_REGISTRY).finally(()=>{if(graph_reading===reading)graph_reading=undefined;})};
    graph_reading=reading;
   }
   const result=await graph_reading.result;
   if(is_closed()||snapshot().phase==='importing'||selected_interface_id!==selected_id||runtime.get_snapshot().interface_id!==selected_id)return failure('stale_graph','The selected interface changed while its graph was loading.');
   if(result.ok)interface_graph=result.value;return result;
  }
  async function read_interface_screen_yaml(path:string,expected_interface_id:string):Promise<Result<Uint8Array>>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(selecting||selected_interface_id!==expected_interface_id||runtime.get_snapshot().interface_id!==expected_interface_id)return failure('stale_graph','The interface changed. Reopen its graph before exporting.');
   const graph=await get_interface_graph();if(!graph.ok)return graph;
   if(graph.value.interface_id!==expected_interface_id||!graph.value.nodes.some(node=>node.path===path))return failure('unknown_screen','Choose an authored screen from the active interface graph.',false);
   const result=await config.content_files.read(expected_interface_id,path,config.limits.max_document_bytes);
   if(is_closed()||selecting||selected_interface_id!==expected_interface_id||runtime.get_snapshot().interface_id!==expected_interface_id)return failure('stale_graph','The interface changed while its screen YAML was being read.');
   return result;
  }
  function navigate_interface_screen(path:string,expected_interface_id:string,mode:"push"|"replace"="replace"):Result<void>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(selecting||selected_interface_id!==expected_interface_id||runtime.get_snapshot().interface_id!==expected_interface_id)return failure('stale_graph','The interface changed. Reopen its graph before navigating.');
   if(graph_navigation)return failure('navigation_busy','A graph navigation request is already queued.');
   if(interface_graph?.interface_id!==expected_interface_id||!interface_graph.nodes.some(node=>node.path===path))return failure('unknown_screen','Choose a decoded screen from the current interface graph.',false);
   const current=runtime.get_snapshot();
   if(current.screen_path===path)return success(undefined);
   if(mode==='push'&&current.stack_depth>=config.limits.max_navigation_depth)return failure('limit_exceeded','Use Back in the preview before opening another screen.');
   const event:Extract<import('@smoothie-control/contracts').CoreEvent,{kind:'navigate'}>={kind:'navigate',target:path,mode,now_ms:config.now_ms()};
   const result=enqueue({service:'core',event});
   if(result.ok)graph_navigation={event,interface_id:expected_interface_id};return result;
  }
  /** Retire only this lookup; late completions cannot release a newer operation's lock. */
  function retire_interface_lookup(operation:InterfaceSelectionLookup):void{
   if(operation.start_timer!==undefined)config.window.clearTimeout(operation.start_timer);
   if(operation.lookup_timer!==undefined)config.window.clearTimeout(operation.lookup_timer);
   if(interface_selection===operation)interface_selection=undefined;
  }
  /** Defer package replacement until dispatch ends; bound source lookup separately from package activation. */
  let interface_source=config.interface_source;
  function request_interface_selection(family:string):Result<void>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(!interface_source)return failure('interface_unavailable','Interface selection is unavailable.',false);
   if(selecting||interface_selection)return failure('package_busy','An interface selection is already in progress.');
   const operation:InterfaceSelectionLookup={};interface_selection=operation;
   operation.start_timer=config.window.setTimeout(()=>{
    operation.start_timer=undefined;
    operation.lookup_timer=config.window.setTimeout(()=>{
     if(interface_selection!==operation||is_closed())return;
     retire_interface_lookup(operation);
     const message='Interface source lookup timed out. Try again.';
     host_preview?.publish_interface_result(message);
     report('package','interface_source',{code:'interface_source_timeout',message,retryable:true});
    },30000);
    void resolve_interface_selection(family,operation).catch(error=>{
     if(interface_selection!==operation||is_closed())return;
     retire_interface_lookup(operation);
     const failure=boundary_error(error,'Select interface');
     host_preview?.publish_interface_result(failure.message);
     report('package','interface_select',failure);
    });
   },0);
   return success(undefined);
  }
  /** Ignore retired lookups, dispose their late sources, and let package activation own its own lifecycle. */
  async function resolve_interface_selection(family:string,operation:InterfaceSelectionLookup):Promise<void>{
   if(is_closed()||interface_selection!==operation)return;
   const source=await interface_source!(family);
   if(is_closed()||interface_selection!==operation){if(source.ok)source.value.dispose();return;}
   retire_interface_lookup(operation);
   if(!source.ok){host_preview?.publish_interface_result(source.error.message);report('package','interface_source',source.error);return;}
   const selected=await select_package({kind:'source',source:source.value});
   if(!selected.ok)host_preview?.publish_interface_result(selected.error.message);
  }
  async function select_package(selection:PackageSelection):Promise<Result<void>>{
   if(selecting||interface_selection||is_closed()){if(selection.kind==='source')selection.source.dispose();return is_closed()?failure('disposed','Browser application is closed.',false):failure('package_busy','A package selection is already in progress.');}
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
    const created_machine=create_machine_service({profile:{...selection.profile,capabilities},limits:config.transport_limits,telemetry_policy:{stale_after_ms:5000,poll_interval_ms:1000,running_poll_interval_ms:300},authorization_port:authorization});if(!created_machine.ok){report('machine','configuration',created_machine.error);return created_machine;}machine=created_machine.value;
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
   if(theme){theme_controller?.abort();theme_controller=new AbortController();const signal=theme_controller.signal;const generation=++theme_generation;const resolved_theme=selected_interface_id&&selected_metadata?await load_package_theme({content_files:config.content_files,interface_id:selected_interface_id,metadata:selected_metadata,base:theme,user_override:theme,limits:config.limits,signal,report:error=>report('theme','preference',error)}):theme;if(signal.aborted||generation!==theme_generation||is_closed())return failure('cancelled','Preference update was superseded.');current_theme=resolved_theme;measurement.set_theme(current_theme);renderer?.set_theme(current_theme);const result=enqueue({service:'core',event:{kind:'theme_changed',tokens:current_theme,now_ms:config.now_ms()}});if(!result.ok)return result;}
   const viewport=last_frame?.viewport??config.viewport;const queued=enqueue({service:'core',event:{kind:'viewport_changed',viewport:{...viewport,density:settings.density},now_ms:config.now_ms()}},'viewport');if(!queued.ok)return queued;return save_settings(settings);
  }
  function dispose():Promise<Result<void>>{
   if(dispose_promise)return dispose_promise;
   dispose_promise=(async()=>{
    phase='disposing';let cleanup_failed=false;
    const release=(operation:string,cleanup:()=>void):void=>{try{cleanup();}catch(error){cleanup_failed=true;report('platform',operation,boundary_error(error,'Release '+operation));}};
    host_preview?.dispose();
    if(interface_selection)retire_interface_lookup(interface_selection);
    deadlines.dispose();theme_controller?.abort();theme_generation++;if(fatal_shutdown_timer!==undefined)config.window.clearTimeout(fatal_shutdown_timer);fatal_shutdown_timer=undefined;notify();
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
  return success({set_interface_catalogue:(entries,resolve)=>{if(is_closed())return failure('disposed','Browser runtime is closed.',false);if(selecting||interface_selection)return failure('package_busy','Wait for interface selection to finish.');if(entries.length>64||new Set(entries.map(entry=>entry.id)).size!==entries.length||entries.some(entry=>!decode_interface_metadata(new TextEncoder().encode(JSON.stringify(entry)),entry.id,config.limits).ok))return failure('interface_catalogue_invalid','Invalid interface catalogue.',false);const admitted=entries.map(entry=>({...entry}));interface_source=resolve;host_preview?.set_interface_catalogue(admitted);notify();return success(undefined);},set_network_override:(next:NetworkOverride)=>{if(is_closed())return failure('disposed','Browser runtime is closed.',false);host_preview?.set_network_override(next);notify();return success(undefined);},reset_preview_settings:()=>{if(is_closed())return failure('disposed','Browser runtime is closed.',false);host_preview?.reset_settings();notify();return success(undefined);},set_machine_preview,mount,select_package,get_interface_graph,read_interface_screen_yaml,navigate_interface_screen,request_connection,list_connection_profiles:()=>profile_operation(()=>profiles.list()),save_connection_profile:profile=>profile_operation(()=>profiles.save(profile)),disconnect:()=>host_machine({kind:'disconnect'}),refresh_machine_configuration:()=>host_machine({kind:'query',query_kind:'machine_config'}),pick_serial_port:()=>transport.pick_serial_port(),dispatch_input,dispatch_gesture,read_gesture_settings,save_gesture_settings,read_favorites,save_favorites,set_controls,get_host_snapshot:snapshot,subscribe(listener){if(is_closed()){listener(snapshot());return ()=>undefined;}subscribers.add(listener);listener(snapshot());return ()=>subscribers.delete(listener);},update_settings,unlock_audio:()=>audio.unlock(),recover_storage,use_ephemeral_storage(){if(is_closed())return failure('disposed','Package storage is closed.',false);if(selected_interface_id||selecting)return failure('storage_busy','Choose temporary storage before selecting a package.');config.content_files.use_ephemeral();notify();return success(undefined);},dispose});
 }catch(error){for(const cleanup of construction_cleanup.reverse()){try{cleanup();}catch{}}return {ok:false,error:boundary_error(error,'Construct browser application')};}
}

/** Freeze only copies of the validated gesture and favourite data exposed to subscribers. */
function freeze_preferences<T>(value:T):T{
 if(value&&typeof value==='object'&&!Object.isFrozen(value)){
  Object.freeze(value);
  for(const item of Object.values(value))freeze_preferences(item);
 }
 return value;
}
