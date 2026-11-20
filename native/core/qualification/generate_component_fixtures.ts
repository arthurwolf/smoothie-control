// Generates contracts/fixtures/components/*.json: the TypeScript reference core renders every case in component_cases.ts
// and the exact RenderFrame JSON is stored for the native comparison harness (component_cases.cpp).
//   bun native/core/qualification/generate_component_fixtures.ts [--check] [--out=DIR]
// With --check nothing is written; the process fails when a stored fixture differs from a fresh run.
// External
import { mkdirSync, readFileSync, writeFileSync, readdirSync, existsSync } from "node:fs";
// Ours
import { DEFAULT_LIMITS, success, type CoreEffect, type CoreEvent, type JsonValue, type RenderFrame, type RuntimeConfig, type ThemeTokens } from "../../../packages/contracts/src/index.ts";
import { COMPONENT_REGISTRY, COMPONENT_REGISTRY_SHA256 } from "../../../packages/contracts/src/component_registry.ts";
import { create_runtime, decode_screen_value, decode_theme, resolve_theme } from "../../../packages/core/src/index.ts";
import { CASES, ERROR_CASES, type ParityCase, type Step } from "./component_cases.ts";
import { SNAPSHOT } from "./component_snapshot.ts";
import { entries } from "../../../packages/core/src/test/components_helpers.ts";

const ROOT = new URL("../../../", import.meta.url).pathname;
/** `--out=DIR` writes elsewhere (for example to diff a fresh run against the stored fixtures). */
const OUT = process.argv.find(arg => arg.startsWith("--out="))?.slice(6) ?? `${ROOT}contracts/fixtures/components`;
const DEFAULT_VIEWPORT = { width: 320, height: 240, scale: 1, shape: "rect", density: 1, orientation: "landscape", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } };
const encode = (text: string): Uint8Array => new TextEncoder().encode(text);

function required<T>(result: { ok: true; value: T } | { ok: false; error: { code: string; message: string } }, where: string): T {
 if (!result.ok) throw new Error(`${where}: ${result.error.code}: ${result.error.message}`);
 return result.value;
}
/** Plain JSON view of a value (drops undefined, freezes nothing). */
const plain = (value: unknown): JsonValue => JSON.parse(JSON.stringify(value)) as JsonValue;

function load_theme(case_: ParityCase): { base: ThemeTokens; final: ThemeTokens } {
 const path = case_.theme ?? "themes/light.yaml";
 const base = required(decode_theme(new Uint8Array(readFileSync(`${ROOT}${path}`)), DEFAULT_LIMITS, path), `theme ${path}`);
 let final = base;
 for (const layer of case_.theme_layers ?? []) {
  const parsed = required(decode_theme(encode(JSON.stringify(layer)), DEFAULT_LIMITS, "layer"), "theme layer");
  const resolved = resolve_theme({ base: final, package_theme: parsed, limits: DEFAULT_LIMITS });
  if (resolved.diagnostics.length) throw new Error(`theme layer diagnostics: ${JSON.stringify(resolved.diagnostics)}`);
  final = resolved.tokens;
 }
 return { base, final };
}

interface ResolvedEvent { readonly [key: string]: JsonValue }
interface RecordedStep { label: string; events: ResolvedEvent[]; expected: { frame: JsonValue; effects: JsonValue[] } }

/** Projection of the effects both implementations must agree on (diagnostics and machine requests). */
function project(effects: readonly CoreEffect[]): JsonValue[] {
 const out: JsonValue[] = [];
 for (const effect of effects) {
  if (effect.kind === "diagnostic") out.push({ kind: "diagnostic", code: effect.error.code, message: effect.error.message });
  else if (effect.kind === "machine_request") out.push({ kind: "machine_request", intent: plain(effect.intent) });
 }
 return out;
}
function frame_json(frame: RenderFrame): JsonValue {
 const { theme_tokens: _theme, scene_revision: _scene, ...rest } = frame as RenderFrame & { scene_revision?: number };
 return plain(rest);
}

function build(case_: ParityCase): Record<string, JsonValue> {
 const { base, final } = load_theme(case_);
 const viewport = { ...DEFAULT_VIEWPORT, ...(case_.viewport ?? {}) };
 const config: RuntimeConfig = {
  limits: DEFAULT_LIMITS, viewport: viewport as never, theme: final, capabilities: { motion: true },
  measurement_port: { measure_text: request => { const natural = request.text.length * 8; const wraps = case_.measurement === "wrapped_cells" && (request.wrap === "char" || request.wrap === "word"); return success({ width: wraps ? Math.min(natural, request.max_width) : natural, height: wraps ? Math.max(1, Math.ceil(natural / Math.max(1, request.max_width))) * 16 : 16, baseline: 12 }); }, measure_asset: () => success({ width: 32, height: 32 }) },
  registry: COMPONENT_REGISTRY,
  ...(case_.controls ? { controls: case_.controls } : {}),
 } as RuntimeConfig;
 const runtime = required(create_runtime(config), `${case_.name} runtime`);
 let now = 0;
 const send = (event: Record<string, unknown>, at?: number): readonly CoreEffect[] => { now = at ?? now + 1; return required(runtime.dispatch({ ...event, now_ms: now } as CoreEvent), `${case_.name} dispatch`); };
 const start = send({ kind: "start", interface_id: "fixture-revision", entry_screen: `${case_.screen.id as string}.yaml` });
 const read = start.find(effect => effect.kind === "read_content");
 if (!read || read.kind !== "read_content") throw new Error(`${case_.name}: expected content read`);
 const loaded = send({ kind: "content_loaded", key: read.key, path: read.path, bytes: encode(JSON.stringify(case_.screen)) });
 const initial = loaded.find(effect => effect.kind === "render");
 if (!initial || initial.kind !== "render") throw new Error(`${case_.name}: expected initial frame (${JSON.stringify(project(loaded))})`);
 let current: RenderFrame = initial.frame;
 const steps: RecordedStep[] = [{ label: "load", events: [], expected: { frame: frame_json(current), effects: project(loaded) } }];

 const center = (id: string): { x: number; y: number } => { const n = current.nodes.find(item => item.id === id); if (!n) throw new Error(`${case_.name}: no node ${id}`); return { x: n.bounds.x + n.bounds.width / 2, y: n.bounds.y + n.bounds.height / 2 }; };
 const resolve = (step: Step): ResolvedEvent[] => {
  if ("events" in step) return step.events.map(event => ({ ...event }));
  // Core events other than input: replayed by kind (controls_changed, tick) at their own timestamp.
  if ("controls" in step) return [{ kind: "controls_changed", scheme: step.controls, timestamp: now + 1 }];
  if ("tick" in step) return [{ kind: "tick", timestamp: step.tick }];
  if ("snapshot" in step) return [{ kind: "machine_snapshot", snapshot: step.snapshot, timestamp: now + 1 }];
  const pointer = (kind: string, x: number, y: number, at: number): ResolvedEvent => ({ kind, source: "pointer", timestamp: at, repeat: false, id: 1, x, y });
  if ("tap" in step) { const c = center(step.tap); return [pointer("pointer_down", c.x, c.y, now + 1), pointer("pointer_up", c.x, c.y, now + 2)]; }
  const node = current.nodes.find(item => item.id === step.local);
  if (!node) throw new Error(`${case_.name}: no node ${step.local}`);
  const kind = { down: "pointer_down", move: "pointer_move", up: "pointer_up", cancel: "pointer_cancel" }[step.phase];
  return [pointer(kind, node.bounds.x + step.x, node.bounds.y + step.y, now + 1)];
 };
 for (const step of case_.steps ?? []) {
  const events = resolve(step);
  const effects: CoreEffect[] = [];
  let last: RenderFrame | undefined;
  for (const event of events) {
    const stamped = { ...event, timestamp: event.kind === "tick" || event.kind === "controls_changed" ? (event.timestamp as number) : now + 1 };
    (event as { timestamp: JsonValue }).timestamp = stamped.timestamp;
    const result = event.kind === "tick" ? send({ kind: "tick" }, stamped.timestamp as number)
     : event.kind === "machine_snapshot" ? send({ kind: "machine_snapshot", snapshot: event.snapshot }, stamped.timestamp as number)
     : event.kind === "controls_changed" ? send({ kind: "controls_changed", scheme: event.scheme }, stamped.timestamp as number)
     : send({ kind: "input", event: stamped }, stamped.timestamp as number);
    effects.push(...result);
    const render = result.find(effect => effect.kind === "render");
    if (render && render.kind === "render") { last = render.frame; current = render.frame; }
  }
  steps.push({ label: step.label, events, expected: { frame: last ? frame_json(last) : null, effects: project(effects) } });
 }
 return {
  format: 1, name: case_.name, description: case_.description, ...(case_.measurement ? { measurement: case_.measurement } : {}), registry_sha256: COMPONENT_REGISTRY_SHA256,
  ...(case_.controls ? { controls: case_.controls } : {}),
  viewport: plain(viewport), theme: plain(base), theme_layers: plain(case_.theme_layers ?? []), expected_theme: plain(final),
  screen: plain(case_.screen), steps: plain(steps),
 };
}

/** Decode failures of invalid library usages (one fixture file for all of them). */
function build_errors(): Record<string, JsonValue> {
 const cases = ERROR_CASES.map(case_ => {
  const decoded = decode_screen_value(case_.screen as never, DEFAULT_LIMITS, "", { registry: COMPONENT_REGISTRY } as never);
  if (decoded.ok) throw new Error(`${case_.name}: expected a decode failure`);
  const details = (decoded.error as { details?: Record<string, JsonValue> }).details;
  return { name: case_.name, screen: plain(case_.screen), error: { code: decoded.error.code, message: decoded.error.message, content_pointer: (details?.content_pointer ?? null) as JsonValue } };
 });
 return { format: 1, name: "expander-errors", description: "invalid library component usages fail with the same error", registry_sha256: COMPONENT_REGISTRY_SHA256, cases: plain(cases) };
}

/** One parity case per registry kind: the minimal and the complete example, light and rect; machine kinds also replay a snapshot and a connection loss. */
const KIND_CASES: ParityCase[] = [...entries.values()].map(entry => {
 const minimal = { ...(JSON.parse(JSON.stringify(entry.example.minimal)) as Record<string, JsonValue>), id: "ex_min" };
 const complete = { ...(JSON.parse(JSON.stringify(entry.example.complete)) as Record<string, JsonValue>), id: "ex_full" };
 const screen = { schema_version: "0.1", id: `kind_${entry.kind}`, root: { id: "root", kind: "container", layout: { direction: "column", gap: 6, padding: 6 }, children: [minimal, complete] } } as unknown as Record<string, JsonValue>;
 const steps: Step[] = entry.category === "machine" ? [{ label: "snapshot", snapshot: SNAPSHOT }, { label: "disconnected", snapshot: { ...SNAPSHOT, connection_state: "disconnected", machine_state: "unknown", timestamp: 2000 } }] : [];
 return { name: `kind-${entry.kind}`, description: `${entry.kind}: minimal and complete example`, screen, steps };
});
const check = process.argv.includes("--check");
const prefix_arg = process.argv.find(arg => arg.startsWith("--prefix="));
const prefix = prefix_arg?.slice("--prefix=".length);
/** Round 466 px display used by the themed variants below. */
const ROUND_VIEWPORT = { width: 466, height: 466, scale: 1, shape: "round", round_layout: { kind: "safe_square" }, density: 1, orientation: "portrait", safe_insets: { top: 68, right: 68, bottom: 68, left: 68 } } as Record<string, JsonValue>;
/** Themed variants render only the complete example, which exercises every token the minimal one does. */
const complete_only = (screen: Record<string, JsonValue>): Record<string, JsonValue> => { const root = screen.root as Record<string, JsonValue>; return { ...screen, root: { ...root, children: (root.children as JsonValue[]).slice(1) } }; };
/** A round panel without `round_layout` uses the exact-chord layout, the default; the screenshots exposed a bug only that layout shows. */
const CHORD_VIEWPORT = { width: 466, height: 466, scale: 1, shape: "round", density: 1, orientation: "portrait", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } } as Record<string, JsonValue>;
const THEME_VARIANTS = [{ suffix: "material-dark", theme: "themes/material-dark.yaml", viewport: undefined }, { suffix: "blueprint-dark-chord", theme: "themes/blueprint-dark.yaml", viewport: CHORD_VIEWPORT }, { suffix: "cyberpunk-dark-round", theme: "themes/cyberpunk-dark.yaml", viewport: ROUND_VIEWPORT }];
/** Every kind in every dark theme (and on the round display), so per-component theming is compared natively, not only for machine kinds. */
const KIND_ROUND_CASES: ParityCase[] = KIND_CASES.flatMap(case_ => THEME_VARIANTS.map(variant => ({ ...case_, screen: complete_only(case_.screen), name: `${case_.name}-${variant.suffix}`, description: `${case_.description} (${variant.suffix})`, theme: variant.theme, ...(variant.viewport ? { viewport: variant.viewport } : {}) })));
/** Fractal round layout (rows flow around corner floats) at the shallowest and deepest packing, on a few row-heavy kinds. */
const FRACTAL_KINDS = ["kind-card", "kind-listbox", "kind-alert", "kind-banner", "kind-chip"];
const FRACTAL_CASES: ParityCase[] = KIND_CASES.filter(case_ => FRACTAL_KINDS.includes(case_.name)).flatMap(case_ => ([1, 4] as const).map(depth => ({ ...case_, screen: complete_only(case_.screen), name: `fractal-d${depth}-${case_.name}`, description: `${case_.description} (fractal round layout, depth ${depth})`, viewport: { ...CHORD_VIEWPORT, round_layout: { kind: "fractal", depth } } as Record<string, JsonValue> })));
const ALL_CASES = [...CASES, ...KIND_CASES, ...KIND_ROUND_CASES, ...FRACTAL_CASES];
const selected_cases = prefix ? ALL_CASES.filter(case_ => case_.name.startsWith(prefix)) : ALL_CASES;
if (!check) mkdirSync(OUT, { recursive: true });
let changed = 0;
const names = new Set<string>();
for (const case_ of selected_cases) {
 const fixture = build(case_);
 names.add(`${case_.name}.json`);
 const text = `${JSON.stringify(fixture, null, 1)}\n`;
 const path = `${OUT}/${case_.name}.json`;
 const previous = existsSync(path) ? readFileSync(path, "utf8") : undefined;
 if (previous !== text) { changed++; if (!check) writeFileSync(path, text); }
}
if (!prefix) {
 const text = `${JSON.stringify(build_errors(), null, 1)}\n`;
 const path = `${OUT}/expander-errors.json`;
 names.add("expander-errors.json");
 const previous = existsSync(path) ? readFileSync(path, "utf8") : undefined;
 if (previous !== text) { changed++; if (!check) writeFileSync(path, text); }
}
if (existsSync(OUT)) for (const file of readdirSync(OUT)) if (file.endsWith(".json") && (!prefix || file.startsWith(prefix)) && !names.has(file)) { console.error(`stale fixture ${file}`); changed++; }
console.log(JSON.stringify({ type: "summary", cases: selected_cases.length, changed, check }));
if (check && changed) process.exit(1);
