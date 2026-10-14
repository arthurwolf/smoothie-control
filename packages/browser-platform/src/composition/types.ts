import type { CoreEffect, InputEvent, JsonValue, Limits, MachineIntent, MachineProfile, MachineSnapshot, PluginConfig, RequestKey, Result, RuntimeSnapshot, ScError, ThemeTokens, TransportLimits, Viewport } from '@smoothie-control/contracts';
import type { BrowserEngineOptions } from '@smoothie-control/plugins';
import type { PackageSource, PackageReadLimits } from '../content/source';
import type { PackageRepository } from '../content/package_repository';
import type { BrowserDatabase, DiagnosticRecord } from '../storage/browser_database';
import type { BrowserSettings } from '../storage/settings_repository';
import type { BrowserTransportEnvironment } from '../transport/types';
import type { CapabilityInventory } from '../platform/capability_inventory';
export interface BrowserApplicationConfig {
 readonly window:Window;readonly document:Document;readonly now_ms:()=>number;readonly crypto:Crypto;readonly environment:BrowserTransportEnvironment;
 readonly database:BrowserDatabase;readonly repository:PackageRepository;readonly limits:Limits;readonly package_limits:PackageReadLimits;readonly transport_limits:TransportLimits;
 readonly plugin_config:PluginConfig;readonly plugin_worker_url:URL;readonly worker_factory?:BrowserEngineOptions['worker_factory'];
 readonly themes?:Readonly<Record<string,ThemeTokens>>;readonly create_resize_observer:(callback:()=>void)=>Pick<ResizeObserver,'observe'|'disconnect'>;readonly initial_theme:ThemeTokens;readonly viewport:Viewport;readonly capabilities:CapabilityInventory;readonly create_audio_context:()=>AudioContext;
 readonly decode_image:(blob:Blob)=>Promise<ImageBitmap>;readonly object_urls:Pick<typeof URL,'createObjectURL'|'revokeObjectURL'>;
}
export type PackageSelection={readonly kind:'source';readonly source:PackageSource}|{readonly kind:'stored';readonly revision:string};
export interface ConnectionSelection {readonly profile:MachineProfile;readonly allowed_intents:readonly MachineIntent['kind'][];}
export interface HostSnapshot {readonly phase:'idle'|'importing'|'ready'|'failed'|'disposing'|'disposed';readonly storage_mode:'persistent'|'ephemeral';readonly runtime:RuntimeSnapshot;readonly machine?:MachineSnapshot;readonly pending_revision?:string;readonly previous_revision?:string;readonly selected_revision?:string;readonly error?:ScError;readonly diagnostics:readonly DiagnosticRecord[];readonly capabilities:CapabilityInventory;readonly settings:BrowserSettings;readonly saving:boolean;readonly prior_outcome_unknown:boolean;}
export interface BrowserApplication {
 mount(surface:HTMLElement):Result<()=>void>;select_package(selection:PackageSelection):Promise<Result<void>>;request_connection(selection:ConnectionSelection):Promise<Result<JsonValue>>;
 list_connection_profiles():Promise<Result<readonly MachineProfile[]>>;save_connection_profile(profile:MachineProfile):Promise<Result<void>>;
 disconnect():Promise<Result<JsonValue>>;pick_serial_port():Promise<Result<string>>;dispatch_input(event:InputEvent):Result<void>;
 get_host_snapshot():HostSnapshot;subscribe(listener:(snapshot:HostSnapshot)=>void):()=>void;
 update_settings(settings:BrowserSettings,theme?:ThemeTokens):Promise<Result<void>>;unlock_audio():Promise<Result<void>>;recover_storage():Promise<Result<void>>;use_ephemeral_storage():Result<void>;dispose():Promise<Result<void>>;
}
export type CoreSoundEffect=Extract<CoreEffect,{kind:'sound_request'}>;
export interface PendingHostOperation {readonly key:RequestKey;readonly resolve:(result:Result<JsonValue>)=>void;}
