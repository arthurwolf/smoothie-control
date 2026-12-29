import { freeze_snapshot } from './freeze_snapshot';
import { ProbeArchive } from './probe_archive';
import { ProbePreferences } from './probe_preferences';
import type { HostRoot, InterfaceMetadata, JsonValue, MachineSnapshot, Result } from '@smoothie-control/contracts';

/**
 * PREVIEW-ONLY host services for the three host-owned roots (`settings`, `network`, `live`).
 *
 * On the ESP32 these come from config.yaml on the SD card, the Wi-Fi driver and the HTTP helper. The browser has none
 * of them, so this module simulates them: settings are validated against the same registry and persisted in this
 * browser's localStorage (never in a file), the network is a timed simulation, and the live data is fetched from
 * open-notify.org when the browser allows it and otherwise generated from a mock orbit. Nothing here is a
 * Wi-Fi connection, a config.yaml or a verified device behavior. docs/wifi-setup/DESIGN.md is the contract.
 */

type JsonObject = {readonly [key: string]: JsonValue};
export type NetworkOverride = 'auto' | 'offline' | 'failed';
export const NETWORK_OVERRIDES: readonly NetworkOverride[] = ['auto', 'offline', 'failed'];
export interface SettingRejection {readonly key: string; readonly message: string}
/** Which kind of data the live root currently holds; shown in the web shell, never trusted by the device. */
export type LiveSource = 'none' | 'open-notify' | 'preview-mock';
export interface HostPreviewState {
 readonly settings: JsonObject;
 readonly network: JsonObject;
 readonly live: JsonObject;
 readonly network_override: NetworkOverride;
 readonly live_source: LiveSource;
 readonly storage_available: boolean;
}
export interface HostPreviewPorts {
 readonly interface_catalogue?:readonly InterfaceMetadata[];
 readonly active_interface?: () => string | undefined;
 readonly storage?: Pick<Storage, 'getItem' | 'setItem' | 'removeItem'>;
 readonly now_ms: () => number;
 /** Wall clock for the mock orbit and its `iss_time`; defaults to Date.now. */
 readonly epoch_ms?: () => number;
 /** Deliver an authoritative full replacement of one root to the core. */
 readonly emit: (root: HostRoot, value: JsonObject, rejected?: readonly SettingRejection[]) => void;
 /** Plain-HTTP fetch of the live source; undefined means "never try the network" (tests, restricted pages). */
 readonly fetch?: (url: string, init: {signal: AbortSignal}) => Promise<{ok: boolean; json: () => Promise<unknown>}>;
 readonly set_timeout: (callback: () => void, delay_ms: number) => unknown;
 readonly clear_timeout: (handle: unknown) => void;
 /** Admit a host command without persisting it as a setting. */
 readonly select_interface?: (family: string) => Result<void>;
 readonly changed?: () => void;
}

/** Same registry as the firmware (docs/wifi-setup/DESIGN.md section 2). */
type Rule = {readonly kind: 'number'; readonly min: number; readonly max: number; readonly default: number; readonly integer?: boolean}
 | {readonly kind: 'boolean'; readonly default: boolean}
 | {readonly kind: 'string'; readonly min: number; readonly max: number; readonly default: string; readonly pattern?: RegExp}
 | {readonly kind: 'input_availability'; readonly default: 'auto'};
const INPUT_METHODS = ['keyboard', 'touch', 'pointer', 'buttons', 'encoder', 'joystick', 'gamepad'] as const;
const INPUT_RULE: Rule = {kind: 'input_availability', default: 'auto'};
export const SETTINGS_REGISTRY: Readonly<Record<string, Rule>> = {
 ...Object.fromEntries(INPUT_METHODS.map(method => [`inputs.${method}`, INPUT_RULE])),
 'display.brightness': {kind: 'number', min: 5, max: 100, default: 80},
 'display.reduced_motion': {kind: 'boolean', default: false},
 'display.timeout_s': {kind: 'number', min: 0, max: 3600, default: 0},
 'sound.enabled': {kind: 'boolean', default: true},
 'sound.volume_percent': {kind: 'number', min: 0, max: 100, default: 100, integer: true},
 'wifi.enabled': {kind: 'boolean', default: true},
 'wifi.ssid': {kind: 'string', min: 0, max: 32, default: ''},
 'wifi.password': {kind: 'string', min: 0, max: 64, default: ''},
 'network.hostname': {kind: 'string', min: 1, max: 32, default: 'smoothie-control', pattern: /^[A-Za-z0-9][A-Za-z0-9-]*$/},
 'live.enabled': {kind: 'boolean', default: true},
};
export const STORAGE_KEY = 'smoothie-control.preview.settings.v1';
/** Simulated scan result, strongest first. Names are invented; no radio is involved. */
export const PREVIEW_NETWORKS: readonly {ssid: string; rssi: number; secure: boolean}[] = [
 {ssid: 'Workshop WiFi', rssi: -48, secure: true}, {ssid: 'Guest', rssi: -60, secure: false}, {ssid: 'Garage', rssi: -67, secure: true},
 {ssid: 'Neighbour 2.4G', rssi: -78, secure: true}, {ssid: 'Cafe Free', rssi: -84, secure: false}, {ssid: 'Hotspot', rssi: -90, secure: true},
];
export const LIVE_URLS = {position: 'http://api.open-notify.org/iss-now.json', crew: 'http://api.open-notify.org/astros.json'} as const;
const SCAN_MS = 1200, CONNECT_MS = 1500, PROBE_MS = 1200, DEBOUNCE_MS = 800, LIVE_POLL_MS = 10_000, FETCH_TIMEOUT_MS = 4000;
const PREVIEW_PUBLIC_IP = '198.51.100.10';

const is_object = (value: unknown): value is Record<string, unknown> => typeof value === 'object' && value !== null && !Array.isArray(value);
function validate(key: string, value: JsonValue): {ok: true; value: JsonValue} | {ok: false; message: string} {
 const rule = Object.hasOwn(SETTINGS_REGISTRY,key) ? SETTINGS_REGISTRY[key] : undefined;
 if (!rule) return {ok: false, message: 'unknown setting'};
 if (rule.kind === 'input_availability') {
  if (value === 'auto' || value === 'available' || value === 'unavailable') return {ok: true, value};
  return {ok: false, message: 'must be auto, available or unavailable'};
 }
 if (rule.kind === 'boolean') return typeof value === 'boolean' ? {ok: true, value} : {ok: false, message: 'must be true or false'};
 if (rule.kind === 'number') {
  if (typeof value !== 'number' || !Number.isFinite(value)) return {ok: false, message: 'must be a number'};
  if (value < rule.min || value > rule.max) return {ok: false, message: `must be between ${rule.min} and ${rule.max}`};
  if (rule.integer && !Number.isInteger(value)) return {ok: false, message: 'must be an integer'};
  return {ok: true, value: Math.round(value)};
 }
 if (typeof value !== 'string') return {ok: false, message: 'must be text'};
 const length = new TextEncoder().encode(value).length;
 if (length < rule.min || length > rule.max) return {ok: false, message: `must be ${rule.min} to ${rule.max} characters`};
 if (rule.pattern && !rule.pattern.test(value)) return {ok: false, message: 'contains characters that are not allowed'};
 return {ok: true, value};
}
function nest(flat: Readonly<Record<string, JsonValue>>): Record<string, JsonValue> {
 const root: Record<string, JsonValue> = {};
 for (const [key, value] of Object.entries(flat)) {
  const parts = key.split('.');let node = root;
  for (const part of parts.slice(0, -1)) {const next = node[part];node = is_object(next) ? next as Record<string, JsonValue> : (node[part] = {}) as Record<string, JsonValue>;}
  node[parts[parts.length - 1]!] = value;
 }
 return root;
}

export class HostPreview {
 private readonly probe: ProbePreferences;
 private readonly archive: ProbeArchive;
 /** Archive only completed controller reports. Tool changes do not replace the machine archive. */
 observe_history(owner:string,snapshot:MachineSnapshot):void {
  if(!this.disposed&&this.archive.observe(owner,snapshot))this.ports.emit('settings',this.settings_root());
 }
 private probe_owner = '';
 /** Change only the probe preference root when the active controller or tool changes. */
 select_probe(owner:string):void {
  if(this.disposed||this.probe_owner===owner)return;
  this.probe_owner=owner;
  this.probe.select(owner);
  this.ports.emit('settings',this.settings_root());
 }
 private flat: Record<string, JsonValue> = {};
 private nested_settings?: JsonObject;
 private catalogue_view?: { entries: JsonObject; ids: ReadonlySet<string> };
 private storage_available = false;
 private override: NetworkOverride = 'auto';
 private network: JsonObject = {state: 'off', internet: 'unknown', scanning: false, simulated_scan: true, networks: []};
 private live: JsonObject = {status: 'idle'};
 private connection_paused = false;
 private internet_test: JsonObject = {};
 private internet_test_timer: unknown;
 private live_source: LiveSource = 'none';
 private network_timer: unknown;private scan_timer: unknown;private debounce_timer: unknown;private live_timer: unknown;private live_abort?: AbortController;
 private started = false;private disposed = false;private live_generation = 0;

 constructor(private readonly ports: HostPreviewPorts) {
  this.archive=new ProbeArchive(ports.storage);
  this.probe=new ProbePreferences(ports,()=>this.ports.emit('settings',this.settings_root()));
  for (const [key, rule] of Object.entries(SETTINGS_REGISTRY)) this.flat[key] = rule.default;
  this.load();
 }

 /** Read persisted preview values. Unknown or invalid stored entries are ignored, never trusted. */
 private load(): void {
  const storage = this.ports.storage;
  if (!storage) return;
  try {
   const text = storage.getItem(STORAGE_KEY);
   this.storage_available = true;
   if (!text) return;
   const stored: unknown = JSON.parse(text);
   if (!is_object(stored)) return;
   for (const [key, value] of Object.entries(stored)) {const checked = validate(key, value as JsonValue);if (checked.ok) this.flat[key] = checked.value;}
  } catch { /* Blocked or corrupt storage: keep defaults; the settings root reports available:false when writes cannot persist. */ }
 }
 private save(): boolean {
  const storage = this.ports.storage;
  if (!storage) return false;
  try {storage.setItem(STORAGE_KEY, JSON.stringify(this.flat));this.storage_available = true;return true;} catch {this.storage_available = false;return false;}
 }

 private interface_catalogue:readonly InterfaceMetadata[]|undefined;
 private interface_error = '';
 private pending_interface = '';

 /** Publish the latest selection result with the authoritative catalogue. */
 publish_interface_result(message = ''): void {
  if (this.disposed) return;
  this.pending_interface = '';
  this.interface_error = message;
  this.ports.emit('settings', this.settings_root());
  this.ports.changed?.();
 }
 /** Read-only catalogue is host-owned and is never persisted as arbitrary settings. */
 set_interface_catalogue(entries:readonly InterfaceMetadata[]):void{
  this.interface_catalogue=entries;
  this.catalogue_view=undefined;
  this.ports.emit('settings',this.settings_root());
 }
 /** Reuse unchanged settings and catalogue rows on every input and status tick.
  * The selection, pending commands and probe belong to the current session. */
 settings_root(): JsonObject {
  const catalogue=this.interface_catalogue??this.ports.interface_catalogue;
  if(!this.catalogue_view){
   const entries:Record<string,JsonValue>={};
   const ids=new Set<string>();
   for(const [index,entry] of (catalogue??[]).entries()){
    entries[index]=Object.freeze({id:entry.id,title:entry.title,description:entry.description});
    ids.add(entry.id);
   }
   this.catalogue_view={entries:Object.freeze(entries),ids};
  }
  const {entries,ids}=this.catalogue_view;
  const active=this.ports.active_interface?.();
  this.nested_settings??=freeze_snapshot(nest(this.flat));
  return {
   ...this.nested_settings,probe:this.probe.view(),probe_archive:this.archive.view(),available:this.storage_available,
   interfaces:{
    count:catalogue?.length??0,entries,
    ...(this.pending_interface?{loading:this.pending_interface}:{}),
    ...(active&&ids.has(active)?{active}:{}),
    ...(this.interface_error?{error:this.interface_error}:{}),
   },
  };
 }
 state(): HostPreviewState {return {settings: this.settings_root(), network: this.network, live: this.live_root(), network_override: this.override, live_source: this.live_source, storage_available: this.storage_available};}

 /** Deliver the three roots; called once when the application is created. */
 start(): void {
  if (this.started || this.disposed) return;
  this.started = true;
  this.ports.emit('settings', this.settings_root());
  this.restart_network();
 }

 /** The `setting_write` host effect: validate, persist, apply side effects, answer with the authoritative root. */
 write_setting(key: string, value: JsonValue): void {
  if (this.disposed) return;
  if (key === 'probe.save') {
   const accepted=this.probe.write(value);
   this.ports.emit('settings',this.settings_root(),accepted?undefined:[{key,message:'Invalid or expired probe preferences'}]);
   return;
  }
  if (key === 'interface.select') {
   if(this.pending_interface){
    this.ports.emit('settings',this.settings_root(),[{key,message:'An interface is already loading.'}]);
    return;
   }
   this.interface_error = '';
   const result = typeof value === 'string' && value.length > 0 ? this.ports.select_interface?.(value) : undefined;
   const message = result ? result.ok ? undefined : result.error.message : 'Interface selection is unavailable or invalid';
   if(result?.ok && typeof value==='string'){
    const entries=this.interface_catalogue??this.ports.interface_catalogue??[];
    this.pending_interface=entries.find(entry=>entry.id===value)?.title||value;
   }
   this.interface_error = message ?? '';
   this.ports.emit('settings', this.settings_root(), message ? [{key, message}] : undefined);
   return;
  }
  if (key === 'network.scan') {this.scan(value);return;}
  if (key === 'network.connect' || key === 'network.disconnect' || key === 'network.test') {
   this.run_network_command(key, value);
   return;
  }
  const checked = validate(key, value);
  if (!checked.ok) {
   this.ports.emit('settings', this.settings_root(), [{key, message: checked.message}]);
   return;
  }
  const changed = this.flat[key] !== checked.value;
  if(changed)this.nested_settings=undefined;
  this.flat[key] = checked.value;
  this.save();
  this.ports.emit('settings', this.settings_root());
  this.ports.changed?.();
  if (!changed) return;
  if (key.startsWith('wifi.')) {
   this.connection_paused = false;
   this.schedule_network_restart();
  }
  else if (key === 'live.enabled') this.refresh_live();
 }

 /** `network.scan` is a command key, not a stored setting: the answer restores `settings` and the scan runs on a timer. */
 private scan(value: JsonValue): void {
  this.ports.emit('settings', this.settings_root());
  if (value !== true || this.network['state'] === 'off') return;
  this.ports.clear_timeout(this.scan_timer);
  this.network = {...this.network, scanning: true};
  this.ports.emit('network', this.network);
  this.ports.changed?.();
  this.scan_timer = this.ports.set_timeout(() => {
   this.network = this.with_preview_networks(this.network);
   this.ports.emit('network', this.network);
   this.ports.changed?.();
  }, SCAN_MS);
 }

 set_network_override(next: NetworkOverride): void {
  if (this.disposed || next === this.override) return;
  this.override = next;
  this.restart_network();
 }

 /** Forget saved preview settings and restore normal simulated network behavior. */
 reset_settings(): void {
  if (this.disposed) return;
  this.connection_paused = false;
  this.override = 'auto';
  this.nested_settings=undefined;
  for (const [key, rule] of Object.entries(SETTINGS_REGISTRY)) this.flat[key] = rule.default;
  const storage = this.ports.storage;
  try {storage?.removeItem(STORAGE_KEY);} catch { /* nothing persisted to forget */ }
  this.ports.emit('settings', this.settings_root());
  this.restart_network();
 }

 // ---- Simulated network -------------------------------------------------------------------------------------
 /** Apply transient panel commands without changing the saved network credentials. */
 private run_network_command(key: 'network.connect' | 'network.disconnect' | 'network.test', value: JsonValue): void {
  if (value !== true) {
   this.ports.emit('settings', this.settings_root(), [{key, message: 'must be true'}]);
   return;
  }
  this.ports.emit('settings', this.settings_root());
  if (key === 'network.test') {
   if (this.internet_test.ip_test === 'checking') return;
   this.publish_internet_test({ip_test: 'checking'});
   this.internet_test_timer = this.ports.set_timeout(() => {
    const online = this.network.internet === 'online';
    this.publish_internet_test(online ? {ip_test: 'success', public_ip: PREVIEW_PUBLIC_IP} :
     {ip_test: 'failure', ip_test_error: 'Simulated network is offline'});
   }, PROBE_MS);
   return;
  }
  this.connection_paused = key === 'network.disconnect';
  this.restart_network();
 }

 /** Keep the Wi-Fi test and the live-data feed in the same full-root publication. */
 private publish_internet_test(value: JsonObject): void {
  this.internet_test = value;
  this.ports.emit('live', this.live_root());
  this.ports.changed?.();
 }

 /** Snapshot the independent live feed and Wi-Fi probe results. */
 private live_root(): JsonObject {return {...this.live, ...this.internet_test};}

 private schedule_network_restart(): void {
  this.ports.clear_timeout(this.debounce_timer);
  this.debounce_timer = this.ports.set_timeout(() => this.restart_network(), DEBOUNCE_MS);
 }
 /** Keep the source marker with the fixture, independent of which interface opens Wi-Fi. */
 private with_preview_networks(value: JsonObject): JsonObject {
  return {...value, scanning:false, simulated_scan:true, networks:PREVIEW_NETWORKS.map(item => ({...item}))};
 }
 private publish_network(value: JsonObject): void {
  this.ports.clear_timeout(this.internet_test_timer);
  if (this.internet_test.ip_test) this.publish_internet_test({});
  this.network = this.with_preview_networks(value);
  this.ports.emit('network', this.network);
  this.ports.changed?.();
 }
 private restart_network(): void {
  this.ports.clear_timeout(this.network_timer);this.ports.clear_timeout(this.debounce_timer);this.ports.clear_timeout(this.scan_timer);
  const enabled = this.flat['wifi.enabled'] === true;
  const ssid = String(this.flat['wifi.ssid'] ?? '');
  const password = String(this.flat['wifi.password'] ?? '');
  if (!enabled) {this.publish_network({state: 'off', internet: 'unknown'});this.refresh_live();return;}
  if (ssid === '') {this.publish_network({state: 'no_credentials', internet: 'unknown'});this.refresh_live();return;}
  if (this.connection_paused) {this.publish_network({state: 'disconnected', ssid, internet: 'unknown'});this.refresh_live();return;}
  if (!password && this.override !== 'failed' && PREVIEW_NETWORKS.some(item=>item.ssid===ssid && item.secure)) {
   this.publish_network({state:'no_credentials',ssid,internet:'unknown',error:'Enter the password for this network.'});
   this.refresh_live();
   return;
  }
  this.publish_network({state: 'connecting', ssid, internet: 'unknown'});this.refresh_live();
  this.network_timer = this.ports.set_timeout(() => {
   const known = PREVIEW_NETWORKS.find(item => item.ssid === ssid);
   const failure = this.override === 'failed' ? 'Simulated connection failure'
    : !known ? 'Network not found (simulated)'
    : known.secure && password.length < 8 ? 'Wrong password (simulated)' : undefined;
   if (failure) {this.publish_network({state: 'failed', ssid, internet: 'unknown', error: failure});this.refresh_live();return;}
   let hash = 0;for (const ch of ssid) hash = (hash * 31 + ch.charCodeAt(0)) % 200;
   const connected: JsonObject = {state: 'connected', ssid, ip: `192.0.2.${10 + hash % 200}`, rssi: known?.rssi ?? -60};
   this.publish_network({...connected, internet: 'checking'});this.refresh_live();
   this.network_timer = this.ports.set_timeout(() => {
    this.publish_network({...connected, internet: this.override === 'offline' ? 'offline' : 'online'});this.refresh_live();
   }, PROBE_MS);
  }, CONNECT_MS);
 }

 // ---- Live data ---------------------------------------------------------------------------------------------
 private stop_live(): void {
  this.live_generation++;
  this.ports.clear_timeout(this.live_timer);this.live_timer = undefined;
  this.live_abort?.abort();this.live_abort = undefined;
 }
 private publish_live(value: JsonObject, source: LiveSource): void {
  this.live = value;this.live_source = source;
  this.ports.emit('live', this.live_root());this.ports.changed?.();
 }
 private refresh_live(): void {
  const wanted = this.network['internet'] === 'online' && this.flat['live.enabled'] === true;
  if (!wanted) {
   const was_running = this.live_timer !== undefined || this.live_abort !== undefined;
   this.stop_live();
   if (this.live['status'] !== 'idle' || was_running) this.publish_live({status: 'idle'}, 'none');
   return;
  }
  if (this.live_timer !== undefined || this.live_abort !== undefined) return;
  this.poll_live();
 }
 private poll_live(): void {
  const generation = ++this.live_generation;
  if (this.live['status'] !== 'ok') this.publish_live({status: 'loading'}, 'none');
  void this.read_live().then(result => {
   if (generation !== this.live_generation || this.disposed) return;
   this.live_abort = undefined;
   this.publish_live(result.value, result.source);
   this.live_timer = this.ports.set_timeout(() => {this.live_timer = undefined;this.poll_live();}, LIVE_POLL_MS);
  });
 }
 private async read_live(): Promise<{value: JsonObject; source: LiveSource}> {
  const fetcher = this.ports.fetch;
  if (fetcher) {
   const controller = new AbortController();this.live_abort = controller;
   const timeout = this.ports.set_timeout(() => controller.abort(), FETCH_TIMEOUT_MS);
   try {
    const position = await (await this.require_ok(fetcher(LIVE_URLS.position, {signal: controller.signal}))).json() as {iss_position?: {latitude?: string; longitude?: string}; timestamp?: number};
    const crew = await (await this.require_ok(fetcher(LIVE_URLS.crew, {signal: controller.signal}))).json() as {number?: number};
    const lat = Number(position.iss_position?.latitude), lon = Number(position.iss_position?.longitude);
    if (Number.isFinite(lat) && Number.isFinite(lon) && typeof position.timestamp === 'number' && typeof crew.number === 'number')
     return {value: {status: 'ok', updated_ms: this.ports.now_ms(), iss_lat: lat, iss_lon: lon, iss_time: position.timestamp, people_in_space: crew.number, craft_count: 1, source: 'open-notify'}, source: 'open-notify'};
   } catch { /* Blocked (mixed content, CORS, offline) or malformed: use the labelled mock below. */ }
   finally {this.ports.clear_timeout(timeout);}
  }
  return {value: this.mock_live(), source: 'preview-mock'};
 }
 private async require_ok<T extends {ok: boolean}>(pending: Promise<T>): Promise<T> {const response = await pending;if (!response.ok) throw new Error('http');return response;}
 /** A circular orbit with the ISS inclination and period; invented data for the preview only. */
 private mock_live(): JsonObject {
  const seconds = (this.ports.epoch_ms?.() ?? Date.now()) / 1000;
  const phase = (seconds % 5560) / 5560 * 2 * Math.PI;
  const lat = 51.6 * Math.sin(phase);
  const lon = ((seconds / 5560 * 360 - seconds / 86164 * 360) % 360 + 540) % 360 - 180;
  return {status: 'ok', updated_ms: this.ports.now_ms(), iss_lat: Math.round(lat * 10000) / 10000, iss_lon: Math.round(lon * 10000) / 10000, iss_time: Math.floor(seconds), people_in_space: 7, craft_count: 1, source: 'preview-mock'};
 }

 dispose(): void {
  this.probe.flush();
  this.disposed = true;
  this.stop_live();
  this.ports.clear_timeout(this.network_timer);this.ports.clear_timeout(this.debounce_timer);this.ports.clear_timeout(this.scan_timer);
  this.ports.clear_timeout(this.internet_test_timer);
 }
}
