import type { MachinePreview, MachinePreviewFlags } from './machine_preview';
import type { InterfaceGraph } from './interface_graph';
import type { HostPreviewState, NetworkOverride } from './host_preview';
import type {RuntimeConfig, FavoriteConfiguration,GestureAction,GestureConfiguration } from '@smoothie-control/contracts';
import type { ComponentRegistry, InterfaceMetadata, ControlScheme, CoreEffect, CoreEvent, InputEvent, JsonValue, Limits, MachineIntent, MachineProfile, MachineSnapshot, PluginConfig, RequestKey, Result, RuntimeSnapshot, ScError, ThemeTokens, TransportLimits, Viewport } from '@smoothie-control/contracts';
import type { BrowserEngineOptions } from '@smoothie-control/plugins';
import type { PackageSource, PackageReadLimits } from '../content/source';
import type { ContentFiles } from '../content/content_files';
import type { BrowserDatabase, DiagnosticRecord } from '../storage/browser_database';
import type { BrowserSettings } from '../storage/settings_repository';
import type { BrowserTransportEnvironment } from '../transport/types';
import type { CapabilityInventory } from '../platform/capability_inventory';
import type { ScreenAiEditAttempt, ScreenAiEditScope, ScreenAiEditTarget } from '@smoothie-control/core';
import type { ScreenAiEditController } from '../content/screen_ai_edit_controller';
import type { RenderFrame, ScreenParameter } from '@smoothie-control/contracts';

/** Trusted host ports for the editor launched from a screen context menu. */
export interface BrowserScreenAiEditor {
 readonly registry_sha256: Uint8Array | (() => Promise<Uint8Array>);
 readonly generate: (target: ScreenAiEditTarget, attempt: ScreenAiEditAttempt, signal: AbortSignal, viewport: Viewport) => Promise<Result<Uint8Array>>;
 readonly show: (session: {
  target: ScreenAiEditTarget;
  controller: ScreenAiEditController;
  original_frame: RenderFrame;
  parameters?: Readonly<Record<string, ScreenParameter>>;
  paint: (surface: HTMLElement, frame: RenderFrame) => Result<() => void>;
  stale_override: boolean;
  saved_override_count: number;
  undo: (scope: ScreenAiEditScope, edit_id: string) => Promise<Result<void>>;
 }) => void;
}
export interface BrowserApplicationConfig {
 /** Only trusted controller integrations can supply probing and collision evidence. */
 readonly probe_qualification?:import('@smoothie-control/core').ProbeQualification;
 readonly screen_ai_editor?:BrowserScreenAiEditor;
 /** An optional compiled copy from the embedding application's trusted assets. Imported content supplies only YAML. */
 readonly adaptive_screen_pack?:(request:{readonly interface_id:string;readonly path:string;readonly max_bytes:number;readonly effective_source:Uint8Array;readonly cached_screen_source_sha256?:string;readonly signal:AbortSignal})=>Promise<Extract<CoreEvent,{kind:'content_loaded'}>['adaptive_pack']>;
 /** Component registry used to expand library components in every decoded screen and package; defaults to the generated COMPONENT_REGISTRY. */
 readonly registry?:ComponentRegistry;
 /** Resolve a named interface through the embedding app; no machine authorization is implied. */
 readonly interface_catalogue?:readonly InterfaceMetadata[];
 readonly interface_source?:(family:string)=>Promise<Result<PackageSource>>;
 readonly window:Window;readonly document:Document;readonly now_ms:()=>number;readonly crypto:Crypto;readonly environment:BrowserTransportEnvironment;
 readonly database:BrowserDatabase;readonly content_files:ContentFiles;readonly limits:Limits;readonly package_limits:PackageReadLimits;readonly transport_limits:TransportLimits;
 readonly plugin_config:PluginConfig;readonly plugin_worker_url:URL;readonly worker_factory?:BrowserEngineOptions['worker_factory'];
 readonly themes?:Readonly<Record<string,ThemeTokens>>;readonly create_resize_observer:(callback:()=>void)=>Pick<ResizeObserver,'observe'|'disconnect'>;readonly initial_theme:ThemeTokens;readonly locale?:RuntimeConfig["locale"];readonly viewport:Viewport;readonly capabilities:CapabilityInventory;readonly create_audio_context:()=>AudioContext;
 readonly decode_image:(blob:Blob)=>Promise<ImageBitmap>;readonly object_urls:Pick<typeof URL,'createObjectURL'|'revokeObjectURL'>;
}
/** Import an interface from a source (optionally under an explicit id such as `sd:cnc`), or reopen one already stored. */
export type PackageSelection={readonly kind:'source';readonly source:PackageSource;readonly interface_id?:string}|{readonly kind:'stored';readonly interface_id:string};
export interface ConnectionSelection {
 readonly probe_qualification?:import('@smoothie-control/core').ProbeQualification;
 /** Preference namespace only. Never substitutes for live motion or tool evidence. */
 readonly probe_preference_tool?:()=>string|undefined;
 readonly refresh_probe_observation?:(queued_ms?:number)=>Promise<void>;
 readonly profile:MachineProfile;
 readonly allowed_intents:readonly MachineIntent['kind'][];
}
/** `restore_selection: false` reopens storage without starting the remembered interface; it is then offered through `stored_interface_id`. Default true. */
export interface RecoverStorageOptions {readonly restore_selection?:boolean}
export interface HostSnapshot {readonly alarm_active?:boolean;readonly connection_transport?:MachineProfile['transport']['kind'];readonly screen_title?:string;
 /** Captions from the engine's focus and Next decoration. Never includes editable values. */
 readonly two_button_targets?:{readonly click?:string;readonly next?:string};
 readonly favorites?:FavoriteConfiguration;readonly gesture_preferences?:Readonly<Partial<Record<ControlScheme,GestureConfiguration>>>;/** PREVIEW-ONLY simulated settings, network and live data; absent before the host services start. */readonly host_preview?:HostPreviewState;readonly machine_preview:MachinePreview;readonly phase:'idle'|'importing'|'ready'|'failed'|'disposing'|'disposed';readonly storage_mode:'persistent'|'ephemeral';readonly runtime:RuntimeSnapshot;readonly machine?:MachineSnapshot;/** Interface id (`sd:cnc`, `builtin:universal`, `browser:<package>`) of the committed selection. */readonly selected_interface_id?:string;readonly selected_package_id?:string;/** Interface remembered in settings and present in content storage, offered for explicit reopening when nothing is selected. */readonly stored_interface_id?:string;/** Increases whenever the selected interface's stored files change (re-import or screen edit); watchers reload derived views. */readonly content_generation:number;readonly error?:ScError;readonly diagnostics:readonly DiagnosticRecord[];readonly capabilities:CapabilityInventory;readonly settings:BrowserSettings;readonly saving:boolean;readonly prior_outcome_unknown:boolean;}
export interface BrowserApplication {
 /** Replace the available installations after an explicit SD directory grant; selection still uses transactional admission. */
 set_interface_catalogue(entries:readonly InterfaceMetadata[],resolve:(id:string)=>Promise<Result<PackageSource>>):Result<void>;
 mount(surface:HTMLElement,display?:Pick<Viewport,'width'|'height'|'shape'|'round_layout'>):Result<()=>void>;select_package(selection:PackageSelection):Promise<Result<void>>;request_connection(selection:ConnectionSelection):Promise<Result<JsonValue>>;
 list_connection_profiles():Promise<Result<readonly MachineProfile[]>>;save_connection_profile(profile:MachineProfile):Promise<Result<void>>;
 disconnect():Promise<Result<JsonValue>>;pick_serial_port():Promise<Result<string>>;dispatch_input(event:InputEvent):Result<void>;
 /** Recognized special presses use the same serial event pump as ordinary input. */
 dispatch_gesture(action:GestureAction):Result<void>;
 read_favorites():Promise<Result<FavoriteConfiguration>>;
 save_favorites(value:FavoriteConfiguration):Promise<Result<void>>;
 read_gesture_settings(scheme:ControlScheme):Promise<Result<GestureConfiguration>>;
 save_gesture_settings(scheme:ControlScheme,value:GestureConfiguration):Promise<Result<void>>;
 /** Refresh advisory interface visibility from the connected controller's configuration. */
 refresh_machine_configuration():Promise<Result<JsonValue>>;
 /** Presentation-only flags; undefined restores automatic discovery. Never persists or grants machine operations. */
 set_machine_preview(flags:MachinePreviewFlags|undefined):Result<void>;
 /** PREVIEW-ONLY: force the simulated network to report an offline internet or a failed connection. Never persisted. */
 set_network_override(next:NetworkOverride):Result<void>;
 /** PREVIEW-ONLY: forget the simulated settings stored in this browser and restore the registry defaults. */
 reset_preview_settings():Result<void>;
 /** Select the simulated control scheme (key hints). Remembered and re-sent after each viewport mount and package activation. */
 set_controls(scheme:ControlScheme):Result<void>;
 get_interface_graph():Promise<Result<InterfaceGraph>>;
 /** Read the stored YAML bytes of an authored screen of the selected interface. */
 read_interface_screen_yaml(path:string,expected_interface_id:string):Promise<Result<Uint8Array>>;
 navigate_interface_screen(path:string,expected_interface_id:string,mode?:"push"|"replace"):Result<void>;
 get_host_snapshot():HostSnapshot;subscribe(listener:(snapshot:HostSnapshot)=>void):()=>void;
 update_settings(settings:BrowserSettings,theme?:ThemeTokens):Promise<Result<void>>;unlock_audio():Promise<Result<void>>;recover_storage(options?:RecoverStorageOptions):Promise<Result<void>>;use_ephemeral_storage(options?:{readonly retain_only_active?:boolean}):Result<void>;dispose():Promise<Result<void>>;
}
export type CoreSoundEffect=Extract<CoreEffect,{kind:'sound_request'}>;
export interface PendingHostOperation {readonly key:RequestKey;readonly resolve:(result:Result<JsonValue>)=>void;}
