// External
import { describe, expect, it } from "bun:test";
// Ours
import type { CoreEffect, InputEvent, MachineSnapshot, NodeDefinition, RenderFrame, RenderNode, Viewport } from "@smoothie-control/contracts";
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { decode_screen } from "../index.ts";
import { Driver, frame, screen } from "./runtime_helpers.ts";
import { THEME_NAMES, VIEWPORTS, draw_of, entries, example_node, frame_problems, nodes_under, registry, registry_issues, texts_of, themes, type Node, type Rendered } from "./components_helpers.ts";

export const KINDS = ["time_remaining", "console_log", "network_status", "sd_status", "wifi_status", "power_status", "clock"] as const;

const measurement = (value: number, unit: string) => ({ value, unit, observed_at: 1000, validity: "known" as const });
/** Synthetic test fixture of a connected, idle machine with a hotend; never product data. */
export function machine_snapshot(overrides: Partial<MachineSnapshot> = {}): MachineSnapshot {
 const axes = { x: measurement(120.5, "mm"), y: measurement(80.25, "mm"), z: measurement(12.4, "mm") };
 return {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000, capabilities: { jog: true, home: true },
  axes, work_axes: axes, machine_axes: axes,
  homed: { x: "known_homed", y: "known_homed", z: "known_homed" }, endstops: { x_min: "open", y_min: "open", z_min: "open" },
  outputs: {}, temperatures: { T: measurement(205.3, "celsius"), B: measurement(59.8, "celsius") },
  job: { state: "idle" }, alarms: [], ...overrides,
 };
}

interface Options { readonly theme?: string; readonly viewport?: string; readonly state_defaults?: Record<string, unknown>; readonly initial_focus?: string; readonly snapshot?: MachineSnapshot | false }
interface MachineRender extends Rendered { readonly send_snapshot: (snapshot: MachineSnapshot) => Rendered }

/** Decode `nodes` in a padded column root, render, then dispatch a machine snapshot so `machine.*` bindings are known. */
function render_machine(nodes: readonly unknown[], options: Options = {}): MachineRender {
 const driver = new Driver({ registry, theme: themes[options.theme ?? "light"], viewport: VIEWPORTS[options.viewport ?? "rect"] as Viewport });
 const definition = screen("lab", nodes as NodeDefinition[], { ...(options.initial_focus ? { initial_focus: options.initial_focus } : {}), ...(options.state_defaults ? { state_defaults: options.state_defaults as never } : {}) });
 (definition as { root: unknown }).root = { ...definition.root, layout: { direction: "column", padding: 8, gap: 6 } } as never;
 const loaded = driver.load(definition);
 if (!loaded.some(effect => effect.kind === "render")) throw new Error(`load failed: ${JSON.stringify(loaded.map(effect => effect.kind === "diagnostic" ? effect.error : effect.kind)).slice(0, 900)}`);
 const diagnostics = loaded.flatMap(effect => effect.kind === "diagnostic" ? [effect.error] : []);
 const make = (effects: readonly CoreEffect[], base: readonly (typeof diagnostics)[number][]): MachineRender => ({
  frame: frame(effects), diagnostics: [...base, ...effects.flatMap(effect => effect.kind === "diagnostic" ? [effect.error] : [])], driver, effects,
  send_snapshot: snapshot => make(driver.send({ kind: "machine_snapshot", snapshot }), []),
 });
 const initial = make(loaded, diagnostics);
 return options.snapshot === false ? initial : make(driver.send({ kind: "machine_snapshot", snapshot: options.snapshot ?? machine_snapshot() }), diagnostics);
}
const render_one = (node: unknown, options: Options = {}): MachineRender => render_machine([node], options);

it("projects a continuous controller list and keeps directories and duplicate paths unselectable", () => {
 const entries = Array.from({ length: 24 }, (_, index) => ({
  path: `/sd/part-${index}.gcode`, kind: "unknown" as const, selectable: true,
 }));
 const rendered = render_machine([
  { id: "controller_files", kind: "list", layout: { height: 120, shrink: 0 }, window_size: 32,
   bindings: { items: "machine.job_listing.items" } },
  { id: "file_status", kind: "text",
   bindings: { text: 'at(machine.job_listing.selectable, "/sd/folder") == false && at(machine.job_listing.selectable, "/sd/part-0.gcode") == false && at(machine.job_listing.selectable, "/sd/part-23.gcode") == true ? "Ready" : "Wrong listing"' } },
 ], { snapshot: machine_snapshot({ job_listing: {
  entries: [...entries, { path: "/sd/folder", kind: "directory", selectable: false }, entries[0]!],
  complete: true,
 } }) });
 const list = rendered.frame.nodes.find(node => node.id === "controller_files");
 expect(list?.list_keys).toEqual([...entries.map(entry => entry.path), "/sd/folder"]);
 expect(rendered.frame.nodes.find(node => node.id === "file_status")?.text).toBe("Ready");
});

function machine_matrix_problems(node: Node): string[] {
 const out: string[] = [];
 for (const theme of THEME_NAMES) for (const viewport of Object.keys(VIEWPORTS)) {
  try {
   const rendered = render_one(structuredClone(node), { theme, viewport });
   for (const problem of frame_problems(rendered, { expect_text: true })) out.push(`[${theme}/${viewport}] ${problem}`);
  } catch (error) { out.push(`[${theme}/${viewport}] ${error instanceof Error ? error.message : String(error)}`); }
 }
 return out;
}

describe("machine batch B registry", () => {
 it("should have every delivered kind registered without issues", () => {
  expect(KINDS.filter(kind => !entries.has(kind))).toEqual([]);
  expect(registry_issues.filter(issue => (KINDS as readonly string[]).includes(issue.kind ?? "")).map(issue => `${issue.kind} ${issue.code} ${issue.path} ${issue.message}`)).toEqual([]);
 });
 it("should declare machine actuation only with a safety note and only in the machine category", () => {
  for (const kind of KINDS) {
   const entry = entries.get(kind) as unknown as Record<string, unknown>;
   expect(entry.category).toBe("machine");
   if (entry.actuates === true) expect(String(entry.safety ?? "").length).toBeGreaterThan(40);
  }
 });
});

describe("machine batch B matrix", () => {
 for (const kind of KINDS) for (const which of ["minimal", "complete"] as const) {
  it(`should render ${kind} ${which} at four themes and three viewports without problems`, () => {
   expect(machine_matrix_problems(example_node(kind, which))).toEqual([]);
  });
 }
 it("should change the output between the themes", () => {
  const key = (theme: string) => JSON.stringify(render_one(example_node("power_status", "complete"), { theme }).frame.nodes.map(node => [node.style, node.draw]));
  expect(key("light")).not.toBe(key("cyberpunk-dark"));
  expect(key("material-dark")).not.toBe(key("blueprint-dark"));
 });
 it("should look different in the light and the cyberpunk theme for every kind", () => {
  const key = (kind: string, theme: string) => JSON.stringify(render_one(example_node(kind, "complete"), { theme, snapshot: false }).frame.nodes.map(node => [node.style, node.draw]));
  expect(KINDS.filter(kind => key(kind, "light") === key(kind, "cyberpunk-dark"))).toEqual([]);
 });
});

// ---- behavior helpers ----------------------------------------------------------------------------------------------------
type Intent = Record<string, unknown>;
const pointer = (driver: Driver, kind: "pointer_down" | "pointer_move" | "pointer_up", x: number, y: number): InputEvent => ({ kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x, y }) as InputEvent;
const requests = (effects: readonly CoreEffect[]): Intent[] => effects.flatMap(effect => effect.kind === "machine_request" ? [effect.intent as unknown as Intent] : []);
const newest = new WeakMap<Driver, RenderFrame>();
const track = (rendered: Rendered, effects: readonly CoreEffect[]): CoreEffect[] => {
 const renders = effects.filter(effect => effect.kind === "render");
 const last = renders[renders.length - 1];
 if (last && last.kind === "render") newest.set(rendered.driver, last.frame);
 return [...effects];
};
const current = (rendered: Rendered): RenderFrame => newest.get(rendered.driver) ?? rendered.frame;
const node_now = (rendered: Rendered, id: string): RenderNode | undefined => current(rendered).nodes.find(node => node.id === id);
const center_of = (rendered: Rendered, id: string): { x: number; y: number } => {
 const node = node_now(rendered, id);
 if (!node) throw new Error(`no node ${id}`);
 return { x: node.bounds.x + node.bounds.width / 2, y: node.bounds.y + node.bounds.height / 2 };
};
const down = (rendered: Rendered, x: number, y: number) => track(rendered, rendered.driver.send({ kind: "input", event: pointer(rendered.driver, "pointer_down", x, y) }));
const up = (rendered: Rendered, x: number, y: number) => track(rendered, rendered.driver.send({ kind: "input", event: pointer(rendered.driver, "pointer_up", x, y) }));
function tap_at(rendered: Rendered, x: number, y: number): CoreEffect[] { return [...down(rendered, x, y), ...up(rendered, x, y)]; }
const tap_node = (rendered: Rendered, id: string): CoreEffect[] => { const c = center_of(rendered, id); return tap_at(rendered, c.x, c.y); };
const all_texts = (rendered: Rendered, id: string): string[] => { const frame_now = current(rendered); return frame_now.nodes.filter(n => n.id === id || n.id.startsWith(`${id}.`)).flatMap(n => [...(n.text ? [n.text] : []), ...(n.draw ?? []).flatMap(p => p.kind === "text" ? [p.text] : [])]); };
describe("console_log behavior", () => {
 it("should show the placeholder without text, the bound text otherwise, and send the item's line from a quick button", () => {
  const empty = render_machine([example_node("console_log", "minimal")], { snapshot: false });
  expect(all_texts(empty, "console")).toContain("No output yet");
  const rendered = render_machine([example_node("console_log", "complete")], { snapshot: false });
  expect(all_texts(rendered, "terminal")).toContain("ok\nX:120.5 Y:80.2 Z:12.4\nok T:21.4 /0.0 B:20.9 /0.0");
  expect(all_texts(rendered, "terminal")).not.toContain("No output yet");
  expect(requests(tap_node(rendered, "terminal.command.1"))).toEqual([{ kind: "console_command", text: "M105" }]);
 });
});

describe("bound status widgets", () => {
 const text_now = (rendered: Rendered, id: string): string => all_texts(rendered, id).join(" | ");
 it("should show formatted remaining time", () => {
  const rendered = render_machine([example_node("time_remaining", "complete")], { snapshot: false });
  expect(text_now(rendered, "job_left")).toMatch(/1\s*h|1:05|65|1 h/u);
 });
 it("should count hours, minutes and seconds on the panel clock in mode elapsed", () => {
  const rendered = render_machine([{ id: "up", kind: "clock", mode: "elapsed", bindings: { since: "1000" } }], { snapshot: false });
  rendered.driver.now = 1000 + 3725000;
  track(rendered, rendered.driver.send({ kind: "tick" }));
  expect(all_texts(rendered, "up")).toContain("1:02:05");
  rendered.driver.now += 4000;
  track(rendered, rendered.driver.send({ kind: "tick" }));
  expect(all_texts(rendered, "up")).toContain("1:02:09");
 });
 it("should take the job, card, power and network readings from the machine snapshot when nothing is bound", () => {
  const snapshot = machine_snapshot({
   job: { state: "running", path: "gcode/a.gcode", percent: measurement(42, "percent"), layer: measurement(12, "layer"), layer_count: measurement(140, "layer"), remaining_s: measurement(3909, "s"), elapsed_s: measurement(1800, "s") } as never,
   probe: "triggered", door: "open", sd_present: false, power: { state: "on", voltage: measurement(23.4, "volt"), current: measurement(1.5, "amp") }, network: { connected: true, ssid: "shopnet", rssi: measurement(-58, "dbm") },
  } as never);
  const ids = ["time_remaining", "sd_status", "power_status", "wifi_status"];
  const nodes = ids.map(kind => ({ id: `m_${kind}`, kind, ...(kind === "wifi_status" ? { label: "WiFi" } : {}) }));
  const rendered = render_machine(nodes as never, { snapshot });
  const text = (kind: string) => all_texts(rendered, `m_${kind}`).join(" ");
  expect(text("time_remaining")).toContain("1:05:09");
  expect(text("sd_status")).toContain("Missing");
  expect(text("power_status")).toContain("23.4 V");
  expect(text("wifi_status")).toContain("shopnet");
 });
 it("should show the bound clock and wifi values", () => {
  const rendered = render_machine([example_node("clock", "complete"), example_node("wifi_status", "complete")], { snapshot: false });
  expect(all_texts(rendered, "wall_clock").join(" ")).toContain("14:35");
  expect(all_texts(rendered, "shop_wifi").join(" ")).toContain("workshop");
 });
});

describe("component lab screen", () => {
 it("should decode the composed machine-b lab screen with every delivered kind", async () => {
  const path = new URL("../../../../examples/component-lab/machine-b.yaml", import.meta.url);
  const bytes = new Uint8Array(await Bun.file(path).arrayBuffer());
  const result = decode_screen(bytes, DEFAULT_LIMITS, "examples/component-lab/machine-b.yaml", { registry } as never);
  expect(result.ok).toBe(true);
  const text = new TextDecoder().decode(bytes);
  for (const kind of KINDS) expect(text).toMatch(new RegExp(`kind: "?${kind}"?$`, "mu"));
 });
});
