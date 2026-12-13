// Shared harness of the component-library batch tests (080-*.test.ts): loads every registry YAML under
// contracts/components, expands a component example into a screen through the real decoder and renders it
// with the real scene builder at several viewports and themes.
// Ours
import { DEFAULT_LIMITS, type ComponentRegistry, type CoreEffect, type DrawPrimitive, type NodeDefinition, type RenderFrame, type RenderNode, type ScError, type ThemeTokens, type Viewport } from "@smoothie-control/contracts";
import { decode_screen_value, decode_theme } from "../index.ts";
import { load_registry_sources } from "../../../../contracts/components/lib/load.ts";
import { build_bundle, runtime_components } from "../../../../contracts/components/lib/model.ts";
import { validate_entries } from "../../../../contracts/components/lib/validate.ts";
import { assert_json_value } from "../../../../contracts/components/lib/json_schema.ts";
import { primitive_fields_from_schema } from "../../../../contracts/components/lib/emit_schema.ts";
import type { Issue, RegistryEntry } from "../../../../contracts/components/lib/types.ts";
import { Driver, frame, required, screen } from "./runtime_helpers.ts";

const ROOT = new URL("../../../../", import.meta.url);
const read_json = async (path: string): Promise<Record<string, unknown>> => assert_json_value(JSON.parse(await Bun.file(new URL(path, ROOT)).text())) as unknown as Record<string, unknown>;

/** Every registry entry found in contracts/components/**.yaml, validated like `components:build` does. */
const LOADED = await load_registry_sources(new URL("contracts/components", ROOT).pathname);
const CHECKED = validate_entries(LOADED.entries, { entry_schema: await read_json("contracts/components/registry.schema.json"), primitive_fields: primitive_fields_from_schema(await read_json("contracts/schema/screen.schema.json")) });
/** Entries that pass the registry validator, with all prose and examples. */
export const entries: ReadonlyMap<string, RegistryEntry> = CHECKED.valid_entries;
/** Problems of the registry sources (an author sees the ones of its own files). */
export const registry_issues: readonly Issue[] = [...LOADED.issues, ...CHECKED.issues];
/** The runtime projection the engine consumes, built in memory so it never depends on generated files being fresh (the engine validates it on first use). */
export const registry: ComponentRegistry = { schema_version: "0.1", components: runtime_components(build_bundle(entries)) } as unknown as ComponentRegistry;

/** The six shipped themes, decoded from themes/*.yaml. */
export const THEME_NAMES = ["light", "material-dark", "cyberpunk-dark", "blueprint-dark", "retro", "roobot", "roobot-dark", "botify", "verre", "vector-defense"] as const;
export const themes: Readonly<Record<string, ThemeTokens>> = Object.fromEntries(await Promise.all(THEME_NAMES.map(async name =>
 [name, required(decode_theme(new Uint8Array(await Bun.file(new URL(`themes/${name}.yaml`, ROOT)).arrayBuffer()), DEFAULT_LIMITS))] as const)));

const insets = { top: 0, right: 0, bottom: 0, left: 0 };
export const VIEWPORTS: Readonly<Record<string, Viewport>> = {
 rect: { width: 320, height: 240, scale: 1, shape: "rect", density: 1, orientation: "landscape", safe_insets: insets },
 // A round panel reports the inscribed square as its safe area: (466 - 466 / sqrt 2) / 2 = 68 px on every side.
 round: { width: 466, height: 466, scale: 1, shape: "round", round_layout: { kind: "safe_square" }, density: 1, orientation: "portrait", safe_insets: { top: 68, right: 68, bottom: 68, left: 68 } },
 desktop: { width: 1280, height: 800, scale: 1, shape: "rect", density: 1, orientation: "landscape", safe_insets: insets },
};

export type Node = NodeDefinition & Record<string, unknown>;
/** The `example.minimal` / `example.complete` node of a kind, as authored. */
export function example_node(kind: string, which: "minimal" | "complete"): Node {
 const entry = entries.get(kind);
 if (!entry) throw new Error(`registry has no valid kind ${kind}: ${registry_issues.filter(i => i.kind === kind).map(i => `${i.code} ${i.path} ${i.message}`).join("; ")}`);
 return structuredClone(entry.example[which]) as unknown as Node;
}

export interface Rendered { readonly frame: RenderFrame; readonly diagnostics: readonly ScError[]; readonly driver: Driver; readonly effects: readonly CoreEffect[] }
export interface RenderOptions { readonly theme?: string; readonly viewport?: string; readonly state_defaults?: Record<string, unknown>; readonly initial_focus?: string }

/** Decode `nodes` inside a padded column root and render the first frame. Throws with the decoder error on failure. */
export function render_nodes(nodes: readonly unknown[], options: RenderOptions = {}): Rendered {
 const driver = new Driver({ registry, theme: themes[options.theme ?? "light"] as ThemeTokens, viewport: VIEWPORTS[options.viewport ?? "rect"] as Viewport });
 const definition = screen("lab", nodes as NodeDefinition[], { ...(options.initial_focus ? { initial_focus: options.initial_focus } : {}), ...(options.state_defaults ? { state_defaults: options.state_defaults as never } : {}) });
 (definition as { root: unknown }).root = { ...definition.root, layout: { direction: "column", padding: 8, gap: 6 } } as never;
 const effects = driver.load(definition);
 if (!effects.some(effect => effect.kind === "render")) throw new Error(`load failed: ${JSON.stringify(effects.map(effect => effect.kind === "diagnostic" ? effect.error : effect.kind)).slice(0, 900)}`);
 return { frame: frame(effects), diagnostics: effects.flatMap(effect => effect.kind === "diagnostic" ? [effect.error] : []), driver, effects };
}

/** Expand and render one node of the library. */
export const render_node = (node: unknown, options: RenderOptions = {}): Rendered => render_nodes([node], options);

/** Decode only (no layout): the screen definition with the registry applied. */
export function decode_nodes(nodes: readonly unknown[]): ReturnType<typeof decode_screen_value> {
 return decode_screen_value(screen("lab", nodes as NodeDefinition[]) as never, DEFAULT_LIMITS, "", { registry } as never);
}

export const find_node = (rendered: Rendered, id: string): RenderNode | undefined => rendered.frame.nodes.find(node => node.id === id);
export const nodes_under = (rendered: Rendered, id: string): RenderNode[] => rendered.frame.nodes.filter(node => node.id === id || node.id.startsWith(`${id}.`));
export function texts_of(rendered: Rendered, id?: string): string[] {
 const scope = id === undefined ? rendered.frame.nodes : nodes_under(rendered, id);
 const out: string[] = [];
 for (const node of scope) {
  if (node.text !== undefined && node.text !== "") out.push(node.text);
  for (const primitive of node.draw ?? []) if (primitive.kind === "text" && primitive.text !== "") out.push(primitive.text);
 }
 return out;
}
export function draw_of(rendered: Rendered, id: string): readonly DrawPrimitive[] {
 return nodes_under(rendered, id).flatMap(node => node.draw ?? []);
}

const HEX = /^#[0-9a-f]{6}([0-9a-f]{2})?$/iu;
/** Problems of one rendered frame: unresolved tokens, overflow beyond the viewport, missing text. Empty list = healthy. */
export function frame_problems(rendered: Rendered, options: { readonly expect_text: boolean; readonly root_id?: string }): string[] {
 const problems: string[] = [];
 for (const diagnostic of rendered.diagnostics) problems.push(`diagnostic ${diagnostic.code} ${diagnostic.path ?? ""}: ${diagnostic.message}`);
 const viewport = rendered.frame.viewport;
 const scope = options.root_id === undefined ? rendered.frame.nodes : nodes_under(rendered, options.root_id);
 if (scope.length === 0) problems.push("no nodes rendered");
 for (const node of scope) {
  const b = node.bounds;
  if (b.width < 0 || b.height < 0) problems.push(`${node.id}: negative size`);
  if (node.interaction.unknown && node.kind !== "canvas") problems.push(`${node.id}: unknown value shown`);
  // Only the part of a node that survives its clip is visible: content scrolled out of its window is legitimate, a visible part that
  // leaves the screen is not. Text never wraps, so a horizontal cut loses characters for good; a vertical cut is a scroll window.
  const c = node.clip, tolerance = 0.5;
  const x0 = Math.max(b.x, c.x), x1 = Math.min(b.x + b.width, c.x + c.width), y0 = Math.max(b.y, c.y), y1 = Math.min(b.y + b.height, c.y + c.height);
  const visible = x1 - x0 > tolerance && y1 - y0 > tolerance;
  if (visible && (x0 < -tolerance || y0 < -tolerance || x1 > viewport.width + tolerance || y1 > viewport.height + tolerance)) problems.push(`${node.id}: bounds ${JSON.stringify(b)} leave the ${viewport.width}x${viewport.height} viewport`);
  const has_text = node.text !== undefined && node.text !== "";
  if ((node.kind === "text" || node.kind === "button") && has_text && visible && (b.x + b.width > c.x + c.width + tolerance || b.x < c.x - tolerance)) problems.push(`${node.id}: "${node.text}" is cut off: bounds ${JSON.stringify(b)} exceed its clip ${JSON.stringify(c)}`);
  if (node.kind === "text" && has_text && b.height < 1) problems.push(`${node.id}: "${node.text}" is squeezed to ${b.height} px high`);
  if (node.kind === "container" && (b.width < tolerance || b.height < tolerance) && rendered.frame.nodes.some(other => other.id.startsWith(`${node.id}.`) && other.bounds.width > tolerance && other.bounds.height > tolerance && other.text !== undefined && other.text !== "")) problems.push(`${node.id}: collapsed to ${b.width}x${b.height} although its children have size`);
  for (const key of ["foreground", "background", "border_color"] as const) {
   const value = node.style[key];
   if (value !== undefined && !HEX.test(value)) problems.push(`${node.id}: unresolved ${key} "${value}"`);
  }
  for (const primitive of node.draw ?? []) {
   const color = (primitive as { color?: string }).color;
   if (color !== undefined && !HEX.test(color)) problems.push(`${node.id}: unresolved draw color "${color}"`);
   const from = (primitive as { from?: string }).from, to = (primitive as { to?: string }).to;
   for (const gradient of [from, to]) if (gradient !== undefined && !HEX.test(gradient)) problems.push(`${node.id}: unresolved gradient color "${gradient}"`);
  }
 }
 if (options.expect_text && texts_of(rendered, options.root_id).length === 0) problems.push("no text rendered");
 return problems;
}

/** Render `node` at every theme and viewport and return the problem list per combination (empty = all healthy). */
export function matrix_problems(node: Node, options: { readonly expect_text: boolean; readonly state_defaults?: Record<string, unknown> }): string[] {
 const out: string[] = [];
 for (const theme of THEME_NAMES) for (const viewport of Object.keys(VIEWPORTS)) {
  try {
   const rendered = render_node(structuredClone(node), { theme, viewport, ...(options.state_defaults ? { state_defaults: options.state_defaults } : {}) });
   for (const problem of frame_problems(rendered, options)) out.push(`[${theme}/${viewport}] ${problem}`);
  } catch (error) { out.push(`[${theme}/${viewport}] ${error instanceof Error ? error.message : String(error)}`); }
 }
 return out;
}

/** One-line-per-node dump for debugging layouts. */
export function dump(rendered: Rendered): string {
 return rendered.frame.nodes.map(n => `${n.id} ${n.kind} ${Math.round(n.bounds.x)},${Math.round(n.bounds.y)} ${Math.round(n.bounds.width)}x${Math.round(n.bounds.height)} bg=${n.style.background ?? "-"} fg=${n.style.foreground ?? "-"}${n.text !== undefined ? ` "${n.text}"` : ""}${n.draw ? ` draw=${n.draw.length}` : ""}`).join("\n");
}
