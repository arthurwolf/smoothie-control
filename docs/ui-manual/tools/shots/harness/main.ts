// Throwaway harness (scratch only): renders one examples/component-lab screen through the real runtime,
// the real TextMeasurement and the real SceneRenderer of the web app, with the web app's own CSS.
import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type CoreEffect, type CoreEvent, type Limits, type Result, type ThemeTokens, type Viewport } from '@smoothie-control/contracts';
import { create_runtime, decode_theme } from '@smoothie-control/core';
import { TextMeasurement } from '../../packages/browser-platform/src/render/text_measurement';
import { SceneRenderer } from '../../packages/browser-platform/src/render/scene_renderer';
import { AssetCache } from '../../packages/browser-platform/src/render/asset_cache';
import '../src/styles/tokens.css';
import '../src/styles/shell.css';
const BROWSER_LIMITS: Limits = { ...DEFAULT_LIMITS, max_animation_fps: 20 };
const themes = import.meta.glob<string>('../../themes/*.yaml', { eager: true, query: '?raw', import: 'default' });
const base = (path: string) => path.split('/').pop()!;
const screen_text = new Map<string, string>();
const theme_text = new Map(Object.entries(themes).map(([path, text]) => [base(path).replace(/\.yaml$/, ''), text]));
function required<T>(result: Result<T>): T { if (!result.ok) throw new Error(`${result.error.code}: ${result.error.message}`); return result.value; }
const encode = (text: string) => new TextEncoder().encode(text);
const REVISION = 'lab-shots-revision';
/** Synthetic labelled fixture (mirrors the core tests): a connected idle machine, so machine.* bindings are known. Never product data. */
const measurement = (value: number, unit: string) => ({ value, unit, observed_at: 1000, validity: 'known' });
const axes = { x: measurement(120.5, 'mm'), y: measurement(80.25, 'mm'), z: measurement(12.4, 'mm') };
const SNAPSHOT = {
  session_id: 1, connection_state: 'connected', machine_state: 'Idle', timestamp: 1000, capabilities: { jog: true, home: true },
  axes, work_axes: axes, machine_axes: axes, homed: { x: 'known_homed', y: 'known_homed', z: 'known_homed' }, endstops: { x_min: 'open', y_min: 'open', z_min: 'open' },
  outputs: {}, temperatures: { T: measurement(205.3, 'celsius'), B: measurement(59.8, 'celsius'), C: measurement(31, 'celsius') }, job: { state: 'idle' }, alarms: [],
};
interface IconEntry { path: string; byte_length: number }
let icon_plan: IconEntry[] | undefined;
async function icons(): Promise<IconEntry[]> { icon_plan ??= await (await fetch('./icons/index.json')).json(); return icon_plan!; }
declare global { interface Window { shoot: (screen: string, theme: string, width: number, height: number, shape: 'rect' | 'round', after: Record<string, unknown>[]) => Promise<unknown> } }
window.shoot = async (screen, theme_name, width, height, shape, after) => {
  const plan = await icons();
  screen_text.set(screen + '.yaml', await (await fetch('./screens/' + screen + '.json')).text());
  const diagnostics: string[] = [], renderer_errors: string[] = [], other_effects = new Set<string>(), failed_reads: string[] = [];
  document.documentElement.dataset.theme = theme_name;
  const host = document.getElementById('host')!; host.replaceChildren();
  const stage = document.createElement('div'); stage.id = 'stage'; stage.style.cssText = 'display:inline-block;padding:44px;background:var(--field)';
  const frame_element = document.createElement('div'); frame_element.className = 'device-frame' + (shape === 'round' ? ' is-round' : ''); frame_element.style.cssText = `width:${width}px;height:${height}px`;
  const surface = document.createElement('div'); surface.className = 'runtime-surface'; surface.style.cssText = `width:${width}px;height:${height}px`;
  const scene = document.createElement('div'); scene.className = 'runtime-scene'; surface.append(scene); frame_element.append(surface); stage.append(frame_element); host.append(stage);
  const theme: ThemeTokens = required(decode_theme(encode(theme_text.get(theme_name)!), DEFAULT_LIMITS));
  const viewport: Viewport = { width, height, scale: 1, shape, density: 1, orientation: width >= height ? 'landscape' : 'portrait', safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } };
  // Duck-typed PackageRepository: serves the icon PNGs staged next to this page; only the methods AssetCache calls.
  const repository = {
    revision: async () => ({ ok: true, value: { plan: { files: plan.map(f => ({ path: f.path, byte_length: f.byte_length, sha256: f.path, media_type: 'image/png' })) } } }),
    pin: () => () => undefined,
    read: async (_revision: string, path: string) => { const response = await fetch('./' + path); if (!response.ok) return { ok: false, error: { code: 'asset_missing', message: 'HTTP ' + response.status + ' ' + path, retryable: false } }; return { ok: true, value: new Uint8Array(await response.arrayBuffer()) }; },
  };
  let now = 0, generation = 0, runtime: ReturnType<typeof create_runtime> extends Result<infer R> ? R : never;
  const pending: CoreEvent[] = []; let pumping = false;
  const send = (event: Omit<CoreEvent, 'now_ms'> & { kind: string }) => { pending.push({ ...event, now_ms: (now += 16) } as CoreEvent); pump(); };
  const assets = new AssetCache(repository as never, blob => createImageBitmap(blob), URL, 16 * 1024 * 1024, () => { if (started) send({ kind: 'measurements_changed', generation: ++generation }); }, e => renderer_errors.push('asset_cache ' + e.code + ': ' + e.message));
  const measurement_port = new TextMeasurement(document, theme, ref => assets.metrics_for(ref), () => { if (started) send({ kind: 'measurements_changed', generation: ++generation }); }, 1024, e => renderer_errors.push('measure ' + e.code + ': ' + e.message));
  const renderer = new SceneRenderer(scene, assets, theme, e => renderer_errors.push('renderer ' + e.code + ': ' + e.message), BROWSER_LIMITS.max_nodes, BROWSER_LIMITS.max_draw_primitives, undefined, measurement_port);
  renderer.set_package_revision(REVISION);
  let started = false, nodes = 0, last_frame: { nodes: readonly { id: string; bounds: { x: number; y: number; width: number; height: number } }[] } | undefined;
  const handle = (effects: readonly CoreEffect[]) => {
    for (const effect of effects) {
      if (effect.kind === 'render') { nodes = effect.frame.nodes.length; last_frame = effect.frame as never; const r = renderer.render(effect.frame); if (!r.ok) renderer_errors.push('render ' + r.error.code + ': ' + r.error.message); }
      else if (effect.kind === 'read_content') {
        const text = screen_text.get(base(effect.path));
        if (text === undefined) { failed_reads.push(effect.path); pending.push({ kind: 'content_failed', key: effect.key, error: { code: 'not_found', message: 'No such lab screen ' + effect.path, retryable: false }, now_ms: (now += 16) } as CoreEvent); }
        else pending.push({ kind: 'content_loaded', key: effect.key, path: effect.path, bytes: encode(text), now_ms: (now += 16) } as CoreEvent);
      }
      else if (effect.kind === 'diagnostic') diagnostics.push(effect.error.code + ': ' + effect.error.message);
      else other_effects.add(effect.kind);
    }
  };
  function pump() {
    if (pumping) return; pumping = true;
    try { while (pending.length) { const event = pending.shift()!; handle(required(runtime.dispatch(event))); } } finally { pumping = false; }
  }
  runtime = required(create_runtime({ registry: COMPONENT_REGISTRY, limits: BROWSER_LIMITS, viewport, theme, measurement_port, capabilities: { indexed_db: true } }));
  send({ kind: 'start', package_revision: REVISION, entry_screen: screen + '.yaml' } as never);
  started = true;
  send({ kind: 'machine_snapshot', snapshot: SNAPSHOT } as never);
  await document.fonts.ready;
  for (let i = 0; i < 6; i++) { await new Promise(r => setTimeout(r, 120)); send({ kind: 'tick' } as never); }
  await new Promise(r => setTimeout(r, 400));
  const step_errors: string[] = [];
  const input = (event: Record<string, unknown>) => send({ kind: 'input', event: { source: 'pointer', timestamp: now, repeat: false, ...event } } as never);
  for (const step of after) {
    if (typeof step.tap === 'string') {
      const target = last_frame?.nodes.find(n => n.id === step.tap);
      if (!target) { step_errors.push('tap: no node ' + step.tap); continue; }
      const x = target.bounds.x + target.bounds.width / 2, y = target.bounds.y + target.bounds.height / 2;
      input({ kind: 'pointer_down', id: 1, x, y }); input({ kind: 'pointer_up', id: 1, x, y });
    } else if (typeof step.focus === 'string') input({ kind: 'focus', node_id: step.focus, source: 'keyboard' });
    else if (typeof step.adjust === 'number') input({ kind: 'adjust', delta: step.adjust, source: 'encoder' });
    else if (typeof step.wait_ms === 'number') { for (let t = 0; t < Math.ceil(step.wait_ms / 100); t++) { await new Promise(r => setTimeout(r, 100)); send({ kind: 'tick' } as never); } }
    for (let i = 0; i < 3; i++) { await new Promise(r => setTimeout(r, 80)); send({ kind: 'tick' } as never); }
  }
  await new Promise(r => setTimeout(r, 200));
  return { step_errors, nodes, diagnostics, renderer_errors, failed_reads, other_effects: [...other_effects] };
};
(window as unknown as { shoot_ready: boolean }).shoot_ready = true;
