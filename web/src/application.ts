import { BUILTIN_INTERFACE_CATALOGUE, INTERFACE_SETS, interface_set_source } from './interface_sets';
import { printer_demo_source } from './demo_package';
import { with_gesture } from './gesture';
import { adaptive_screen_packs } from './adaptive_screen_packs';
import { create_browser_application, directory_source, type DirectoryHandle, type PackageSource, BrowserDatabase, ContentFiles, DEFAULT_PACKAGE_LIMITS, capability_inventory, type BrowserApplication, type BrowserScreenAiEditor, type BrowserTransportEnvironment, type SerialFacade, type BrowserThemeId } from '@smoothie-control/browser-platform';
import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type Limits, type Result, type ThemeTokens } from '@smoothie-control/contracts';
import { decode_locale, decode_theme } from '@smoothie-control/core';
import long_words from '../../examples/i18n/long-words.test.yaml?raw';
import right_to_left from '../../examples/i18n/right-to-left.test.yaml?raw';
import material_dark from '../../themes/material-dark.yaml?raw';
import light from '../../themes/light.yaml?raw';
import cyberpunk from '../../themes/cyberpunk-dark.yaml?raw';
import blueprint from '../../themes/blueprint-dark.yaml?raw';
import retro from '../../themes/retro.yaml?raw';
import roobot from '../../themes/roobot.yaml?raw';
import roobot_dark from '../../themes/roobot-dark.yaml?raw';
import botify from '../../themes/botify.yaml?raw';
import verre from '../../themes/verre.yaml?raw';
import vector_defense from '../../themes/vector-defense.yaml?raw';
const theme_sources:Readonly<Record<BrowserThemeId,string>>={light,'material-dark':material_dark,'cyberpunk-dark':cyberpunk,'blueprint-dark':blueprint,retro,roobot,'roobot-dark':roobot_dark,botify,verre,'vector-defense':vector_defense};
/** Browser engine limits: scroll-more indicators blip at 2 Hz and request min(20, max_animation_fps) fps (controls-and-indicators-v0.1 section 5), so the default of 10 is raised to 20. */
export const BROWSER_LIMITS:Limits={...DEFAULT_LIMITS,max_animation_fps:20};
/** Theme assets are canonical token dictionaries, never authored product screens. */
export function read_theme(name:keyof typeof theme_sources):Result<ThemeTokens>{return decode_theme(new TextEncoder().encode(theme_sources[name]),DEFAULT_LIMITS);}
/** Bundled catalogues; both are test data. The choice is kept per browser and applies on reload. */
export const LANGUAGES = [{ id: '', label: 'English' }, { id: 'long-words', label: 'Long words (test data)' }, { id: 'right-to-left', label: 'Right to left (test data)' }] as const;
const catalogues: Record<string, string> = { 'long-words': long_words, 'right-to-left': right_to_left };
export const LANGUAGE_KEY = 'smoothie.language';
function selected_locale() {
 const source = catalogues[window.localStorage.getItem(LANGUAGE_KEY) ?? ''];
 if (!source) return undefined;
 const decoded = decode_locale(new TextEncoder().encode(source), DEFAULT_LIMITS);
 return decoded.ok ? decoded.value : undefined;
}
/** Serial permission prompts need a user gesture; the desktop shell can supply one when the click happened in another window. */
function gesture_serial(serial:SerialFacade|undefined):SerialFacade|undefined{
 if(!serial)return undefined;
 return {requestPort:()=>with_gesture(()=>serial.requestPort()),getPorts:()=>serial.getPorts(),addEventListener:(type,listener)=>serial.addEventListener(type,listener),removeEventListener:(type,listener)=>serial.removeEventListener(type,listener)};
}
/** Concrete browser facades are created here; domain services receive no globals. */
export function make_application(screen_ai_editor?:BrowserScreenAiEditor):Result<BrowserApplication>{
 const theme=read_theme('material-dark');if(!theme.ok)return theme;
 const themes:Record<string,ThemeTokens>={};
 for(const name of Object.keys(theme_sources) as BrowserThemeId[]){
  const decoded=name==='material-dark'?theme:read_theme(name);
  if(!decoded.ok)return decoded;
  themes[name]=decoded.value;
 }
 const browser_navigator=navigator as Navigator & {serial?:SerialFacade;showDirectoryPicker?:unknown};
 const environment:BrowserTransportEnvironment={fetch:window.fetch.bind(window),create_websocket:url=>new WebSocket(url),origin:window.location.origin,secure_context:window.isSecureContext,serial:gesture_serial(browser_navigator.serial)};
 // A picture-only page (the bench's hidden panel runner) keeps its own storage: sharing the "previous session may have ended with a command in flight" marker would show that warning on the real page.
 const is_picture_page=new URL(window.location.href).searchParams.get('snapshot')==='1';
 const database=new BrowserDatabase(is_picture_page?'smoothie-control-v1-picture':'smoothie-control-v1',()=>window.dispatchEvent(new CustomEvent('smoothie-storage-blocked')));
 const content_files=new ContentFiles(database,DEFAULT_PACKAGE_LIMITS);
 const now_ms=():number=>Math.max(0,Math.floor(window.performance.now()));
 const locale=selected_locale();
 /** A simulated board on a busy computer can take a minute to answer, so a page embedded by the bench waits far longer than a real link would. */
 const link_wait_ms=new URL(window.location.href).searchParams.get('embed')==='1'?180000:15000;
 return create_browser_application({...(locale?{locale}:{}),screen_ai_editor,window,document,now_ms,crypto:window.crypto,environment,database,content_files,registry:COMPONENT_REGISTRY,limits:BROWSER_LIMITS,package_limits:DEFAULT_PACKAGE_LIMITS,
  adaptive_screen_pack:adaptive_screen_packs({content_files,crypto:window.crypto,environment}),
  transport_limits:{max_receive_bytes:65536,max_write_bytes:4096,max_queue_depth:32,connect_timeout_ms:link_wait_ms,read_timeout_ms:link_wait_ms,write_timeout_ms:link_wait_ms,max_receive_work_per_turn:16384},
  plugin_config:{limits:{max_module_bytes:524288,max_memory_pages:32,max_stack_bytes:32768,max_guest_calls:8,max_event_bytes:16384,max_queue_depth:32,max_handles:64,max_asset_bytes:1024,max_scene_nodes:256,execution_timeout_ms:1000},capability_policy:{scene:true,navigation:true,dialogs:true,state:true,sound:true,assets:true,'machine.observe':true,'machine.connection':false,'machine.movement':true,'machine.homing':true,'machine.output':true,'machine.job':true,'machine.console':true},engine_options:{allow_untrusted:true,hard_interrupt_available:true}},
  interface_catalogue:BUILTIN_INTERFACE_CATALOGUE,
  interface_source:async family=>{
   if(family==='demo')return printer_demo_source();
   const known=INTERFACE_SETS.find(item=>item.id===family);
   if(!known)return {ok:false,error:{code:'unknown_interface',message:'Choose a listed interface family.',retryable:false}};
   return interface_set_source(known.id);
  },
  plugin_worker_url:new URL('../../packages/plugins/src/browser/worker_entry.ts',import.meta.url),
  // Static URL in Worker construction lets Vite discover and bundle the package-owned engine.
  worker_factory:()=>new Worker(new URL('../../packages/plugins/src/browser/worker_entry.ts',import.meta.url),{type:'module',name:'smoothie-plugin'}),
  themes,create_resize_observer:callback=>new ResizeObserver(callback),initial_theme:theme.value,viewport:{width:640,height:480,scale:window.devicePixelRatio,shape:'rect',safe_insets:{top:0,right:0,bottom:0,left:0},density:1,orientation:'landscape'},
  capabilities:capability_inventory({window,environment,directory_picker_available:'showDirectoryPicker'in window,audio_available:'AudioContext'in window}),
  create_audio_context:()=>new AudioContext(),decode_image:blob=>createImageBitmap(blob),object_urls:URL,
 });
}

/** Start the native directory permission request directly from a shell gesture. */
export async function choose_directory_source():Promise<Result<PackageSource>>{
 const facade=window as Window & {showDirectoryPicker?:()=>Promise<DirectoryHandle>};
 if(!facade.showDirectoryPicker)return {ok:false,error:{code:'directory_unavailable',message:'Use the package folder or individual file picker in this browser.',retryable:false}};
 try{const directory=await with_gesture(()=>facade.showDirectoryPicker!());return {ok:true,value:directory_source(directory,DEFAULT_PACKAGE_LIMITS)};}catch{return {ok:false,error:{code:'directory_permission',message:'Directory access was cancelled or denied. Choose a folder explicitly to retry.',retryable:true}};}
}
/** Grant one SD root explicitly; each data/screens/src/<folder> with package.yaml and interface.yaml is an interface. */
export async function choose_sd_interface_catalogue():Promise<Result<import('@smoothie-control/browser-platform').InterfaceCatalogue>>{
 const facade=window as Window & {showDirectoryPicker?:(options:{mode:'readwrite'})=>Promise<DirectoryHandle>};
 if(!facade.showDirectoryPicker)return {ok:false,error:{code:'directory_unavailable',message:'This browser cannot open an SD folder.',retryable:false}};
 // Read-write: screen edits are saved back to the card with their compiled packs.
 try{const root=await with_gesture(()=>facade.showDirectoryPicker!({mode:'readwrite'}));const {discover_sd_interfaces}=await import('@smoothie-control/browser-platform');return discover_sd_interfaces(root);}catch{return {ok:false,error:{code:'directory_permission',message:'SD directory access was cancelled or denied.',retryable:true}};}
}
