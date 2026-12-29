import type { BrowserApplication } from '@smoothie-control/browser-platform';
import type { MachineIntent, MachineProfile, TransportConfig } from '@smoothie-control/contracts';
import { bench_connection } from './bench_probe';
import { start_snapshots } from './embed_snapshot';
import { INTERFACE_SETS, interface_set_source } from './interface_sets';

/** What a host page (for example the smoothie-bench workshop) asks for through the URL when it embeds this app. */
export interface EmbedConfig {
 readonly display: string | null;
 readonly interface_id: string | null;
 readonly endpoint: string | null;
 readonly transport: 'websocket' | 'http';
 readonly generation: 'v1' | 'v2' | 'unknown';
 readonly axes: readonly string[];
 readonly outputs: readonly string[];
 readonly filament_build?: string;
 readonly allow_control: boolean;
 readonly allow_console: boolean;
 /** The host shows this page on a 3D touch screen and wants bitmaps of it (`control.frame` messages). */
 readonly snapshot: boolean;
}
/** The embed request in `href`, or undefined for the normal developer host. `?embed=1` switches the host chrome off. */
export function embed_config(href: string = window.location.href): EmbedConfig | undefined {
 const params = new URL(href).searchParams;
 if (params.get('embed') !== '1') return undefined;
 const ws = params.get('ws');
 const http = params.get('http');
 const generation = params.get('generation');
 const build = params.get('filament_build')?.trim();
 return {
  ...(generation === 'v2' && params.get('control') === '1' && build && build.length <= 128 ? { filament_build: build } : {}),
  display: params.get('display'),
  interface_id: params.get('interface'),
  endpoint: ws ?? http,
  transport: ws !== null ? 'websocket' : 'http',
  generation: generation === 'v1' || generation === 'unknown' ? generation : 'v2',
  axes: (params.get('axes') ?? 'XYZ').toUpperCase().split('').filter(letter => 'XYZABC'.includes(letter)),
  outputs: (params.get('outputs') ?? '').split(',').filter(name => name in OUTPUTS),
  allow_control: params.get('control') !== '0',
  allow_console: params.get('console') !== '0',
  snapshot: params.get('snapshot') === '1'
 };
}
const RETRY_MS = 2000;
/** What each output the host may name drives (Smoothieware G-codes and ranges). Heater ids are the designators M105 reports (T hotend, B bed), which is how the screens find a temperature. */
const OUTPUTS: Readonly<Record<string, NonNullable<MachineProfile['output_map']>[number]>> = {
 hotend: { id: 'T', label: 'Hotend', kind: 'heater', unit: 'celsius', min: 0, max: 300, write: { on_code: 'M104', parameter: 'S' } },
 bed: { id: 'B', label: 'Bed', kind: 'heater', unit: 'celsius', min: 0, max: 120, write: { on_code: 'M140', parameter: 'S' } },
 fan: { id: 'fan', kind: 'fan', unit: 'pwm', min: 0, max: 255, write: { on_code: 'M106', off_code: 'M107', parameter: 'S' } },
 spindle: { id: 'spindle', kind: 'spindle', unit: 'normalized', min: 0, max: 1, write: { on_code: 'M3', off_code: 'M5', parameter: 'S' } }
};
/** The profile of the embedded board: its axes and outputs come from the host, the capabilities are those a Smoothieware V2 board documents. */
function embedded_profile(config: EmbedConfig, transport: TransportConfig): MachineProfile {
 const axis_map: Record<string, string> = {};
 const units: Record<string, string> = {};
 for (const letter of config.axes) { axis_map[letter.toLowerCase()] = letter; units[letter.toLowerCase()] = 'XYZ'.includes(letter) ? 'mm' : 'degree'; }
 for (const name of config.outputs) units[OUTPUTS[name]!.id] = OUTPUTS[name]!.unit;
 const capabilities: Record<string, boolean> = { 'protocol.grbl_mode': false, home: true, jog: true, stop: true, console: true, set_output: config.outputs.length > 0, override: true, 'override.feed': true, 'override.speed': true, 'override.flow': true,
  'job.list': true, 'job.select': config.allow_control, 'job.start': config.allow_control, 'job.pause': config.allow_control, 'job.resume': config.allow_control, 'job.cancel': config.allow_control, move_absolute_xy: true, babystep: true, z_offset: true, work_offset: true,
  'query.status': true, 'query.position': true, 'query.temperature': true, 'query.modal_state': true, 'query.endstops': true, 'query.homing': true, 'query.firmware_identity': true, 'query.job_progress': true, 'query.job_time': true };
 const feed = config.allow_control && config.generation === 'v2' && config.outputs.filter(name => name === 'hotend').length === 1 && config.filament_build;
 if (feed) {
  capabilities['jog.extruder'] = true;
  capabilities['query.machine_config'] = true;
 }
 const output_map = config.outputs.map(name => feed && name === 'hotend'
  ? { ...OUTPUTS[name]!, tool: 0, role: 'hotend', readable: true }
  : OUTPUTS[name]!);
 return { ...(feed ? { firmware_version: feed } : {}), id: 'embedded-board', family: 'smoothieware', firmware_generation: config.generation, transport, capabilities, axis_map, units, output_map };
}
/** The intents a connected panel may use; `control=0` keeps it read-only. */
function allowed_intents(config: EmbedConfig): MachineIntent['kind'][] {
 const intents: MachineIntent['kind'][] = ['refresh_status', 'query', 'job_list'];
 if (config.allow_control) intents.push('home', 'jog', 'set_output', 'job_select', 'job_start', 'job_pause', 'job_resume', 'job_cancel', 'stop', 'set_override', 'set_babystep', 'set_z_offset', 'set_tool', 'set_work_offset');
 if (config.allow_console) intents.push('console_command','unlock');
 return intents;
}
/** Loads the requested interface set, connects to the endpoint and keeps reconnecting until the page closes. Returns the stop function. */
export async function start_embed(application: BrowserApplication, config: EmbedConfig, connection_state: () => string | undefined): Promise<() => void> {
 const family = INTERFACE_SETS.find(item => item.id === config.interface_id);
 if (family) {
  const source = await interface_set_source(family.id);
  if (source.ok) {
   const selected = await application.select_package({ kind: 'source', source: source.value });
   if (!selected.ok) console.warn(`smoothie-control embed: interface ${family.id} was not accepted: ${selected.error.message}`);
  } else console.warn(`smoothie-control embed: interface ${family.id} could not be read: ${source.error.message}`);
 }
 const stop_snapshots = config.snapshot ? start_snapshots() : undefined;
 const on_key = (event: KeyboardEvent): void => { if (event.key === 'Escape') window.parent.postMessage({ type: 'control.escape' }, window.location.origin); };
 window.addEventListener('keydown', on_key);
 const stop_display = (): void => {
  stop_snapshots?.();
  window.removeEventListener('keydown', on_key);
 };
 if (config.endpoint === null) return stop_display;
 const transport: TransportConfig = config.transport === 'websocket' ? { kind: 'websocket', url: config.endpoint } : { kind: 'http', base_url: config.endpoint };
 const profile = embedded_profile(config, transport);
 // Tell the host page how the link to the board is doing, so it can show it beside the screen.
 let reported: string | undefined;
 const report = setInterval(() => {
  const state = connection_state() ?? 'disconnected';
  if (state !== reported) { reported = state; window.parent.postMessage({ type: 'control.connection', state }, window.location.origin); }
 }, 500);
 let attempting = false;
 async function attempt(): Promise<void> {
  const state = connection_state();
  if (attempting || state === 'connected' || state === 'connecting') return;
  attempting = true;
  const selection = { profile, allowed_intents: allowed_intents(config) };
  try { await application.request_connection(config.snapshot ? selection : bench_connection(selection, window.frameElement)); }
  finally { attempting = false; }
 }
 void attempt();
 const timer = setInterval(() => { void attempt(); }, RETRY_MS);
 return () => { clearInterval(timer); clearInterval(report); stop_display(); };
}
