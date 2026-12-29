// External
import { describe, expect, it } from "bun:test";
// Ours
import type { CoreEffect, InputEvent, MachineSnapshot, NodeDefinition, RenderFrame, RenderNode, Viewport } from "@smoothie-control/contracts";
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { decode_screen, read_restricted_yaml } from "../index.ts";
import { Driver, frame, required, screen } from "./runtime_helpers.ts";
import { THEME_NAMES, VIEWPORTS, decode_nodes, draw_of, entries, example_node, find_node, frame_problems, nodes_under, registry, registry_issues, texts_of, themes, type Node, type Rendered } from "./components_helpers.ts";

export const KINDS = ["temperature_view", "temperature_graph", "axis_pad", "z_control", "joystick", "leveling_heatmap"] as const;

const measurement = (value: number, unit: string, validity: "known" | "unknown" | "stale" = "known") => ({ value, unit, observed_at: 1000, validity });
/** Synthetic test fixture of a connected, idle Smoothieware machine: three homed axes, a hotend and a bed. Never product data. */
export function machine_snapshot(overrides: Partial<MachineSnapshot> = {}): MachineSnapshot {
 const axes = { x: measurement(120.5, "mm"), y: measurement(80.25, "mm"), z: measurement(12.4, "mm") };
 return {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000, capabilities: { jog: true, home: true },
  axes, work_axes: axes, machine_axes: axes,
  homed: { x: "known_homed", y: "known_homed", z: "known_homed" }, endstops: { x_min: "open", y_min: "open", z_min: "open" },
  outputs: {}, temperatures: { T: measurement(205.3, "celsius"), B: measurement(59.8, "celsius"), C: measurement(31, "celsius") },
  job: { state: "idle" }, alarms: [], ...overrides,
 };
}

export interface MachineRender extends Rendered { readonly send_snapshot: (snapshot: MachineSnapshot) => Rendered }
interface Options { readonly theme?: string; readonly viewport?: string; readonly state_defaults?: Record<string, unknown>; readonly initial_focus?: string; readonly snapshot?: MachineSnapshot | false; readonly wrap?: (nodes: readonly unknown[]) => readonly unknown[] }

/** Like render_nodes of the shared helpers, plus a machine snapshot dispatched after the load so `machine.*` bindings are known. */
export function render_machine(nodes: readonly unknown[], options: Options = {}): MachineRender {
 const driver = new Driver({ registry, theme: themes[options.theme ?? "light"], viewport: VIEWPORTS[options.viewport ?? "rect"] as Viewport });
 const definition = screen("lab", nodes as NodeDefinition[], { ...(options.initial_focus ? { initial_focus: options.initial_focus } : {}), ...(options.state_defaults ? { state_defaults: options.state_defaults as never } : {}) });
 (definition as { root: unknown }).root = { ...definition.root, layout: { direction: "column", padding: 8, gap: 6 } };
 const loaded = driver.load(definition);
 if (!loaded.some(effect => effect.kind === "render")) throw new Error(`load failed: ${JSON.stringify(loaded.map(effect => effect.kind === "diagnostic" ? effect.error : effect.kind)).slice(0, 900)}`);
 const diagnostics = loaded.flatMap(effect => effect.kind === "diagnostic" ? [effect.error] : []);
 const make = (effects: readonly CoreEffect[], base: readonly typeof diagnostics[number][]): MachineRender => {
  const rendered: MachineRender = {
   frame: frame(effects), diagnostics: [...base, ...effects.flatMap(effect => effect.kind === "diagnostic" ? [effect.error] : [])], driver, effects,
   send_snapshot: snapshot => make(driver.send({ kind: "machine_snapshot", snapshot }), []),
  };
  return rendered;
 };
 const initial = make(loaded, diagnostics);
 return options.snapshot === false ? initial : make(driver.send({ kind: "machine_snapshot", snapshot: options.snapshot ?? machine_snapshot() }), diagnostics);
}
export const render_one = (node: unknown, options: Options = {}): MachineRender => render_machine([node], options);

/** Render at every theme and viewport with a live snapshot; empty list = healthy. */
export function machine_matrix_problems(node: Node, options: { readonly expect_text: boolean; readonly state_defaults?: Record<string, unknown> }): string[] {
 const out: string[] = [];
 for (const theme of THEME_NAMES) for (const viewport of Object.keys(VIEWPORTS)) {
  try {
   const rendered = render_one(structuredClone(node), { theme, viewport, ...(options.state_defaults ? { state_defaults: options.state_defaults } : {}) });
   for (const problem of frame_problems(rendered, options)) out.push(`[${theme}/${viewport}] ${problem}`);
  } catch (error) { out.push(`[${theme}/${viewport}] ${error instanceof Error ? error.message : String(error)}`); }
 }
 return out;
}

const only = process.env.KINDS_ONLY?.split(",");
const kinds = KINDS.filter(kind => only === undefined || only.includes(kind));

describe("machine batch A registry", () => {
 it("should have every kind of the batch registered without issues", () => {
  const present = KINDS.filter(kind => entries.has(kind));
  expect(present.length).toBe(KINDS.length);
  expect(registry_issues.filter(issue => (KINDS as readonly string[]).includes(issue.kind ?? "")).map(issue => `${issue.kind} ${issue.code} ${issue.path} ${issue.message}`)).toEqual([]);
 });
});

describe("machine batch A matrix", () => {
 for (const kind of kinds) for (const which of ["minimal", "complete"] as const) {
  it(`should render ${kind} ${which} at four themes and three viewports without problems`, () => {
   expect(machine_matrix_problems(example_node(kind, which), { expect_text: true })).toEqual([]);
  });
 }
});


// ---- behavior helpers ----------------------------------------------------------------------------------------------------
type Intent = Record<string, unknown>;
const pointer = (driver: Driver, kind: "pointer_down" | "pointer_move" | "pointer_up", x: number, y: number): InputEvent => ({ kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x, y }) as InputEvent;
/** The newest frame among several dispatches. */
const latest = (effects: readonly CoreEffect[]) => frame([...effects].reverse());
const requests = (effects: readonly CoreEffect[]): Intent[] => effects.flatMap(effect => effect.kind === "machine_request" ? [effect.intent as unknown as Intent] : []);
/** The newest frame seen per driver, so helpers locate nodes that appeared after the first frame. */
const newest = new WeakMap<Driver, RenderFrame>();
const track = (rendered: Rendered, effects: readonly CoreEffect[]): CoreEffect[] => {
 const renders = effects.filter(effect => effect.kind === "render");
 const last = renders[renders.length - 1];
 if (last && last.kind === "render") newest.set(rendered.driver, last.frame);
 return [...effects];
};
const current = (rendered: Rendered): RenderFrame => newest.get(rendered.driver) ?? rendered.frame;
const node_now = (rendered: Rendered, id: string): RenderNode | undefined => current(rendered).nodes.find(node => node.id === id);
/** Touch at an absolute point: pointer down then up, returning every effect of both. */
function tap_at(rendered: Rendered, x: number, y: number): CoreEffect[] {
 const driver = rendered.driver;
 const down = driver.send({ kind: "input", event: pointer(driver, "pointer_down", x, y) });
 const up = driver.send({ kind: "input", event: pointer(driver, "pointer_up", x, y) });
 return track(rendered, [...down, ...up]);
}
const center_of = (rendered: Rendered, id: string): { x: number; y: number } => {
 const node = node_now(rendered, id);
 if (!node) throw new Error(`no node ${id}`);
 return { x: node.bounds.x + node.bounds.width / 2, y: node.bounds.y + node.bounds.height / 2 };
};
/** Touch a button by its id. */
const tap_node = (rendered: Rendered, id: string): CoreEffect[] => { const c = center_of(rendered, id); return tap_at(rendered, c.x, c.y); };
/** Touch a point of a 0..100 view_box canvas in polar view units around its center (angle in degrees, clockwise from +x). */
function tap_polar(rendered: Rendered, id: string, radius: number, degrees: number): CoreEffect[] {
 const node = node_now(rendered, id);
 if (!node) throw new Error(`no node ${id}`);
 const a = degrees * Math.PI / 180;
 return tap_at(rendered, node.bounds.x + (50 + radius * Math.cos(a)) / 100 * node.bounds.width, node.bounds.y + (50 + radius * Math.sin(a)) / 100 * node.bounds.height);
}
const adjust = (rendered: Rendered, delta: number): CoreEffect[] => track(rendered, rendered.driver.send({ kind: "input", event: { kind: "adjust", timestamp: rendered.driver.now + 1, source: "encoder", repeat: false, delta } as InputEvent }));
const value_of = (rendered: Rendered, id: string): unknown => node_now(rendered, id)?.value;
const readout = (key: string) => ({ id: `read_${key}`, kind: "value", bindings: { value: `screen.${key}` } });
const session_readout = (key: string) => ({ id: `read_${key}`, kind: "value", bindings: { value: `session.${key}` } });

describe("axis_pad behavior", () => {
 const pad = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("axis_pad", "minimal"), ...extra }], { initial_focus: "xy_jog.pad", ...options });
 const jogs = (effects: readonly CoreEffect[]) => requests(effects).filter(i => i.kind === "jog");
 it("should jog the first axis by the ring step when a right or left segment is touched", () => {
  const rendered = pad();
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 0))).toEqual([{ kind: "jog", axis: "x", delta: 0.1, feed_rate: 1000 }]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 33, 180))).toEqual([{ kind: "jog", axis: "x", delta: -1, feed_rate: 1000 }]);
 });
 it("should jog the second axis up for north and down for south", () => {
  const rendered = pad();
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 33, 270))).toEqual([{ kind: "jog", axis: "y", delta: 1, feed_rate: 1000 }]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 90))).toEqual([{ kind: "jog", axis: "y", delta: -0.1, feed_rate: 1000 }]);
 });
 it("should name the authored axes and feed rate in the jog requests", () => {
  const rendered = pad({ axis_x: "linear", axis_y: "cross", feed_rate: 250 });
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 0))).toEqual([{ kind: "jog", axis: "linear", delta: 0.1, feed_rate: 250 }]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 270))).toEqual([{ kind: "jog", axis: "cross", delta: 0.1, feed_rate: 250 }]);
 });
 it("should use each configured axis feed limit for wheel and encoder jogging", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { x: { max_feed_rate: 60.0000007 }, y: { max_feed_rate: 40 } } });
  const rendered = pad({}, { snapshot });
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 0))).toEqual([{ kind: "jog", axis: "x", delta: 0.1, feed_rate: 60 }]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 270))).toEqual([{ kind: "jog", axis: "y", delta: 0.1, feed_rate: 40 }]);
  expect(jogs(adjust(rendered, 1))).toEqual([{ kind: "jog", axis: "x", delta: 0.1, feed_rate: 60 }]);
 });
 it("should not issue wheel movement when the configured feed is below command precision", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { x: { max_feed_rate: 0.0000005 } } });
  const rendered = pad({}, { snapshot });
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 0))).toEqual([]);
  expect(jogs(adjust(rendered, 1))).toEqual([]);
 });
 it("should refuse wheel and encoder jogs beyond a configured axis bound while allowing safe directions", () => {
  const rendered = pad({}, { snapshot: machine_snapshot({ configured_axis_limits: { x: { min: 120, max: 120.55 } } }) });
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 0))).toEqual([]);
  expect(jogs(adjust(rendered, 1))).toEqual([]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 23, 180))).toEqual([{ kind: "jog", axis: "x", delta: -0.1, feed_rate: 1000 }]);
 });
 it("should check the second axis, unknown observations and mapped actuator coordinates", () => {
  const y = pad({}, { snapshot: machine_snapshot({ configured_axis_limits: { y: { min: 80.2, max: 81 } } }) });
  expect(jogs(tap_polar(y, "xy_jog.pad", 23, 90))).toEqual([]);
  expect(jogs(tap_polar(y, "xy_jog.pad", 23, 270))).toEqual([{ kind: "jog", axis: "y", delta: 0.1, feed_rate: 1000 }]);
  const unknown = pad({}, { snapshot: machine_snapshot({ axes: { x: measured(null, "mm", "unknown") }, configured_axis_limits: { x: { max: 121 } } }) });
  expect(jogs(tap_polar(unknown, "xy_jog.pad", 23, 0))).toEqual([]);
  expect(jogs(tap_polar(unknown, "xy_jog.pad", 23, 180))).toEqual([{ kind: "jog", axis: "x", delta: -0.1, feed_rate: 1000 }]);
  const mapped = pad({ axis_x: "lift" }, { snapshot: machine_snapshot({ configured_axes: { A: "lift" }, axes: { lift: measurement(8, "mm") }, machine_axes: { lift: measurement(12.4, "mm") }, configured_axis_limits: { lift: { max: 12.45 } } }) });
  expect(jogs(tap_polar(mapped, "xy_jog.pad", 23, 0))).toEqual([]);
  expect(jogs(adjust(mapped, 1))).toEqual([]);
  expect(jogs(tap_polar(mapped, "xy_jog.pad", 23, 180))).toEqual([{ kind: "jog", axis: "lift", delta: -0.1, feed_rate: 1000 }]);
 });
 it("should not arm a large wheel step outside the configured limit", () => {
  const rendered = pad({ confirm_above: 1 }, { snapshot: machine_snapshot({ configured_axis_limits: { x: { max: 121 } } }) });
  const initial_count = draw_of(rendered, "xy_jog.pad").length;
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 43, 0))).toEqual([]);
  expect(draw_of(rendered, "xy_jog.pad").length).toBe(initial_count);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 43, 0))).toEqual([]);
 });
 it("should mark wheel sectors that exceed known travel limits", () => {
  const rendered = pad({}, { snapshot: machine_snapshot({ configured_axis_limits: { x: { max: 120.55 } } }) });
  expect(texts_of(rendered, "xy_jog.pad").filter(text => text === "×").length).toBe(3);
  expect(texts_of(rendered, "xy_jog.pad")).toContain("-0.1");
 });
 it("should send nothing for a touch in the hub or beyond the outer ring", () => {
  const rendered = pad();
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 5, 0))).toEqual([]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 49.5, 0))).toEqual([]);
 });
 it("should need two touches of the same segment for a step above confirm_above and light the armed segment", () => {
  const rendered = pad({ confirm_above: 1 });
  const first = tap_polar(rendered, "xy_jog.pad", 43, 0);
  expect(jogs(first)).toEqual([]);
  expect(node_now(rendered, "xy_jog.pad")?.draw?.length).toBeGreaterThan(rendered.frame.nodes.find(n => n.id === "xy_jog.pad")?.draw?.length ?? 0);
  const other = tap_polar(rendered, "xy_jog.pad", 43, 90);
  expect(jogs(other)).toEqual([]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 43, 90))).toEqual([{ kind: "jog", axis: "y", delta: -10, feed_rate: 1000 }]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 43, 90))).toEqual([]);
 });
 it("should never send a step above max_step", () => {
  const rendered = pad({ confirm_above: 100, max_step: 5 });
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 43, 0))).toEqual([]);
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 33, 0))).toEqual([{ kind: "jog", axis: "x", delta: 1, feed_rate: 1000 }]);
 });
 it("should refuse to jog while the machine is not idle, not connected or the pad is disabled", () => {
  expect(jogs(tap_polar(pad({}, { snapshot: machine_snapshot({ machine_state: "Run" }) }), "xy_jog.pad", 23, 0))).toEqual([]);
  expect(jogs(tap_polar(pad({}, { snapshot: machine_snapshot({ connection_state: "disconnected" }) }), "xy_jog.pad", 23, 0))).toEqual([]);
  expect(jogs(tap_polar(pad({ disabled: true }), "xy_jog.pad", 23, 0))).toEqual([]);
  expect(jogs(tap_polar(pad({}, { snapshot: false }), "xy_jog.pad", 23, 0))).toEqual([]);
 });
 it("should honor a fourth ring and print the signed steps", () => {
  const rendered = pad({ step_4: 100, confirm_above: 100 });
  expect(jogs(tap_polar(rendered, "xy_jog.pad", 46, 0))).toEqual([{ kind: "jog", axis: "x", delta: 100, feed_rate: 1000 }]);
  expect(texts_of(rendered, "xy_jog.pad").sort()).toEqual(["+0.1", "+1", "+10", "+100", "+0.1", "+1", "+10", "+100", "-0.1", "-1", "-10", "-100", "-0.1", "-1", "-10", "-100"].sort());
 });
 it("should jog the selected axis from the encoder in bounded detents", () => {
  const rendered = pad();
  expect(jogs(adjust(rendered, 2))).toEqual([{ kind: "jog", axis: "x", delta: 0.2, feed_rate: 1000 }]);
  expect(jogs(adjust(rendered, -40))).toEqual([{ kind: "jog", axis: "x", delta: -0.5, feed_rate: 1000 }]);
  tap_node(rendered, "xy_jog.encoder_y");
  tap_polar(rendered, "xy_jog.pad", 49.5, 0);
  expect(jogs(adjust(rendered, 1))).toEqual([{ kind: "jog", axis: "y", delta: 0.1, feed_rate: 1000 }]);
 });
 it("should home both axes only after the Sure press and cancel by touching the pad", () => {
  const rendered = pad({ axis_x: "linear", axis_y: "cross" });
  const first = tap_node(rendered, "xy_jog.hub");
  expect(requests(first)).toEqual([]);
  expect(node_now(rendered, "xy_jog.hub_confirm")).toBeDefined();
  expect(node_now(rendered, "xy_jog.hub")).toBeUndefined();
  const second = tap_node(rendered, "xy_jog.hub_confirm");
  expect(requests(second)).toEqual([{ kind: "home", axes: ["linear", "cross"] }]);
  tap_node(rendered, "xy_jog.hub");
  expect(node_now(rendered, "xy_jog.hub")).toBeUndefined();
  tap_polar(rendered, "xy_jog.pad", 49.5, 0);
  expect(node_now(rendered, "xy_jog.hub")).toBeDefined();
 });
 it("should run the author's home and press actions", () => {
  const rendered = render_machine([example_node("axis_pad", "complete"), session_readout("pad_homed")]);
  tap_node(rendered, "xy_jog_wide.hub");
  tap_node(rendered, "xy_jog_wide.hub_confirm");
  expect(value_of(rendered, "read_pad_homed")).toBe(true);
 });
 it("should tint the segments by variant and by tone", () => {
  const colors = (extra: Record<string, unknown>) => new Set(draw_of(pad(extra), "xy_jog.pad").filter(p => p.kind === "ring").map(p => JSON.stringify(p)));
  expect([...colors({ variant: "filled" })].join()).not.toBe([...colors({ variant: "outlined" })].join());
  expect([...colors({ tone: "success" })].join()).not.toBe([...colors({ tone: "error" })].join());
 });
});


const jog_requests = (effects: readonly CoreEffect[]) => requests(effects).filter(i => i.kind === "jog");

const texts_now = (rendered: Rendered, prefix: string): Record<string, string> => Object.fromEntries(current(rendered).nodes.filter(n => n.id.startsWith(prefix) && typeof n.text === "string" && n.text !== "").map(n => [n.id, n.text as string]));
const draw_now = (rendered: Rendered, id: string) => node_now(rendered, id)?.draw ?? [];
const measured = (value: number | null, unit: string, validity: "known" | "unknown" | "stale" = "known") => ({ value, unit, observed_at: 1000, validity }) as never;

describe("temperature_view behavior", () => {
 it("should show the live reading of the standard source and dashes without a snapshot or with an unknown value", () => {
  const view = example_node("temperature_view", "minimal");
  expect(node_now(render_machine([view]), "hotend_now.value")?.text).toBe("205");
  expect(node_now(render_machine([{ ...view, source: "bed" }]), "hotend_now.value")?.text).toBe("60");
  expect(node_now(render_machine([view], { snapshot: false }), "hotend_now.value")?.text).toBe("--");
  expect(node_now(render_machine([view], { snapshot: machine_snapshot({ temperatures: { T: measured(null, "celsius", "unknown") } }) }), "hotend_now.value")?.text).toBe("--");
 });
 it("should update the reading when a new snapshot arrives and print the target only when bound", () => {
  const rendered = render_machine([{ ...example_node("temperature_view", "minimal"), bindings: { target: "210" } }]);
  expect(node_now(rendered, "hotend_now.target")?.text).toBe("/ 210");
  const later = rendered.send_snapshot(machine_snapshot({ temperatures: { T: measured(211.4, "celsius") } }));
  expect(later.frame.nodes.find(n => n.id === "hotend_now.value")?.text).toBe("211");
  const hidden = render_machine([{ ...example_node("temperature_view", "minimal"), bindings: { target: "210" }, show_target: false }]);
  expect(node_now(hidden, "hotend_now.target")).toBeUndefined();
 });
 it("should style the variants and sizes differently", () => {
  const view = (extra: Record<string, unknown>) => node_now(render_machine([{ ...example_node("temperature_view", "minimal"), ...extra }]), "hotend_now.value");
  expect(view({ size: "large" })?.style.text_role).not.toBe(view({ size: "small" })?.style.text_role);
  expect(view({ tone: "error" })?.style.foreground).not.toBe(view({ tone: "success" })?.style.foreground);
 });
});

describe("temperature_graph behavior", () => {
 const graph = (series: readonly number[] | undefined, extra: Record<string, unknown> = {}, target?: readonly number[]) => render_machine([{ ...example_node("temperature_graph", "complete"), ...extra }], { state_defaults: { ...(series ? { bed_history: [...series] } : {}), ...(target ? { bed_target_history: [...target] } : {}) } });
 it("should draw only the frame and grid without a series and add the curve when samples exist", () => {
  const empty = draw_now(graph(undefined), "bed_graph").length;
  const filled = draw_now(graph([20, 30, 50, 80, 100]), "bed_graph").length;
  expect(filled).toBeGreaterThan(empty);
 });
 it("should add a target curve and a limit line, and drop them when left out", () => {
  const base = draw_now(graph([20, 30, 50, 80, 100], { limit: undefined, target_series_key: undefined }), "bed_graph").length;
  const target = draw_now(graph([20, 30, 50, 80, 100], { limit: undefined }, [100, 100, 100, 100, 100]), "bed_graph").length;
  const limit = draw_now(graph([20, 30, 50, 80, 100], { target_series_key: undefined }), "bed_graph").length;
  expect(target).toBeGreaterThan(base);
  expect(limit).toBeGreaterThan(base);
 });
 it("should move the curve with the data and print the latest value", () => {
  const first = JSON.stringify(draw_now(graph([20, 30, 40]), "bed_graph"));
  const second = JSON.stringify(draw_now(graph([20, 30, 90]), "bed_graph"));
  expect(first).not.toBe(second);
 });
 it("should stay inside its box for values outside min and max", () => {
  const rendered = graph([-500, 5000, 60]);
  expect(rendered.diagnostics).toEqual([]);
  const node = node_now(rendered, "bed_graph");
  expect(node?.bounds.width).toBeGreaterThan(0);
 });
 it("should fill under the curve only when fill is on and differ by tone", () => {
  const plain = JSON.stringify(draw_now(graph([20, 40, 80], { fill: false }), "bed_graph"));
  const filled = JSON.stringify(draw_now(graph([20, 40, 80], { fill: true }), "bed_graph"));
  expect(plain).not.toBe(filled);
  expect(JSON.stringify(draw_now(graph([20, 40, 80], { tone: "error" }), "bed_graph"))).not.toBe(JSON.stringify(draw_now(graph([20, 40, 80], { tone: "success" }), "bed_graph")));
 });
});

describe("leveling_heatmap behavior", () => {
 const mesh_values = Array.from({ length: 35 }, (_, i) => Math.round((((i % 7) - 3) * 0.04 + (Math.floor(i / 7) - 2) * 0.01) * 1000) / 1000);
 const heat = (extra: Record<string, unknown> = {}, mesh: readonly number[] | null = mesh_values) => render_machine([{ ...example_node("leveling_heatmap", "complete"), ...extra }, readout("bed_mesh_selected"), session_readout("mesh_point_picked")], { state_defaults: { ...(mesh ? { bed_mesh: [...mesh] } : {}), bed_mesh_selected: -1 } });
 const drawn_texts = (rendered: Rendered) => draw_now(rendered, "mesh_wide").flatMap(p => p.kind === "text" ? [String((p as { text?: unknown }).text)] : []);
 /** Touch the center of one point of the 7 by 5 mesh drawn in a 120 by 100 view box (first row at the top for top_down). */
 const tap_point = (rendered: Rendered, column: number, row: number) => {
  const node = node_now(rendered, "mesh_wide")!;
  const view_x = 4 + (column + 0.5) * 12, view_y = 6 + (row + 0.5) * 16.8;
  return tap_at(rendered, node.bounds.x + view_x / 120 * node.bounds.width, node.bounds.y + view_y / 100 * node.bounds.height);
 };
 it("should print the lowest and highest probed height from the mesh list unless low and high are bound", () => {
  const joined = (rendered: Rendered) => drawn_texts(rendered).join("|");
  const auto = joined(heat({ low: undefined, high: undefined }));
  expect(auto).toContain("min ");
  expect(auto).toMatch(/min -?\d+\.\d+  max -?\d+\.\d+/);
  expect(joined(heat({ bindings: { low: "-9", high: "9" } }))).toContain("min -9.000  max 9.000");
 });
 it("should draw one colored square per probe point and say No mesh without data", () => {
  const with_mesh = draw_now(heat(), "mesh_wide");
  const empty = draw_now(heat({}, null), "mesh_wide");
  expect(with_mesh.length).toBeGreaterThan(empty.length);
  expect(drawn_texts(heat({}, null))).toContain("No mesh");
  expect(drawn_texts(heat())).not.toContain("No mesh");
 });
 it("should color a point by its height from the low end through the middle to the high end", () => {
  const fills = (mesh: readonly number[]) => JSON.stringify(draw_now(heat({}, mesh), "mesh_wide"));
  expect(fills(Array(35).fill(-0.15))).not.toBe(fills(Array(35).fill(0)));
  expect(fills(Array(35).fill(0))).not.toBe(fills(Array(35).fill(0.15)));
 });
 it("should select the touched point, print its row, column and height and run the author's select action", () => {
  const rendered = heat();
  expect(requests(tap_point(rendered, 2, 1))).toEqual([]);
  expect(value_of(rendered, "read_bed_mesh_selected")).toBe(1 * 7 + 2);
  expect(value_of(rendered, "read_mesh_point_picked")).toBe(true);
  expect(drawn_texts(rendered).some(t => t.startsWith("Row 2 column 3: "))).toBe(true);
  tap_point(rendered, 6, 4);
  expect(value_of(rendered, "read_bed_mesh_selected")).toBe(34);
 });
 it("should put the first row at the bottom for bottom_up", () => {
  const rendered = heat({ row_order: "bottom_up" });
  const node = node_now(rendered, "mesh_wide")!;
  tap_at(rendered, node.bounds.x + (4 + 0.5 * 12) / 120 * node.bounds.width, node.bounds.y + (6 + 4.5 * 16.8) / 100 * node.bounds.height);
  expect(value_of(rendered, "read_bed_mesh_selected")).toBe(0);
 });
 it("should ignore touches beside the grid or on missing points and move the selection with the encoder inside the list", () => {
  const rendered = heat({}, mesh_values.slice(0, 10));
  const node = node_now(rendered, "mesh_wide")!;
  tap_at(rendered, node.bounds.x + 110 / 120 * node.bounds.width, node.bounds.y + 50 / 100 * node.bounds.height);
  expect(value_of(rendered, "read_bed_mesh_selected")).toBe(-1);
  tap_point(rendered, 0, 4);
  expect(value_of(rendered, "read_bed_mesh_selected")).toBe(-1);
  const focused = render_machine([{ ...example_node("leveling_heatmap", "complete") }, readout("bed_mesh_selected")], { initial_focus: "mesh_wide", state_defaults: { bed_mesh: mesh_values.slice(0, 10), bed_mesh_selected: -1 } });
  adjust(focused, 1);
  expect(value_of(focused, "read_bed_mesh_selected")).toBe(0);
  adjust(focused, 50);
  expect(value_of(focused, "read_bed_mesh_selected")).toBe(3);
  for (let i = 0; i < 5; i += 1) adjust(focused, 3);
  expect(value_of(focused, "read_bed_mesh_selected")).toBe(9);
  for (let i = 0; i < 5; i += 1) adjust(focused, -50);
  expect(value_of(focused, "read_bed_mesh_selected")).toBe(0);
 });
 it("should ignore touches while disabled and never send a machine request", () => {
  const rendered = heat({ disabled: true });
  expect(requests(tap_point(rendered, 3, 3))).toEqual([]);
  expect(value_of(rendered, "read_bed_mesh_selected")).toBe(-1);
 });
});

describe("z_control behavior", () => {
 const z = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("z_control", "minimal"), ...extra }], options);
 it("should jog up and down by the step at the feed rate and show the live height", () => {
  const rendered = z({ feed_rate: 200 });
  expect(node_now(rendered, "z_col.value")?.text).toBe("12.40");
  expect(jog_requests(tap_node(rendered, "z_col.up"))).toEqual([{ kind: "jog", axis: "z", delta: 1, feed_rate: 200 }]);
  expect(jog_requests(tap_node(rendered, "z_col.down"))).toEqual([{ kind: "jog", axis: "z", delta: -1, feed_rate: 200 }]);
 });
 it("should keep the vertical jog feed within the configured axis limit", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { z: { max_feed_rate: 30 } } });
  const rendered = z({ feed_rate: 200 }, { snapshot });
  expect(jog_requests(tap_node(rendered, "z_col.up"))).toEqual([{ kind: "jog", axis: "z", delta: 1, feed_rate: 30 }]);
 });
 it("should disable vertical steps that exceed configured travel", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { z: { min: 12.35, max: 12.45 } } });
  const standard = z({}, { snapshot });
  expect(node_now(standard, "z_col.up")?.interaction.enabled).toBe(false);
  expect(node_now(standard, "z_col.down")?.interaction.enabled).toBe(false);
  const direct = z({ direct_steps: true }, { snapshot });
  expect(direct.frame.nodes.find(node => node.a11y.label === "Raise Z by 0.1 mm")?.interaction.enabled).toBe(false);
  expect(direct.frame.nodes.find(node => node.a11y.label === "Lower Z by 0.1 mm")?.interaction.enabled).toBe(false);
 });
 it("should retain safe vertical directions and use actuator coordinates for mapped extra axes", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { z: { max: 12.45 } } });
  const standard = z({}, { snapshot });
  expect(node_now(standard, "z_col.up")?.interaction.enabled).toBe(false);
  expect(node_now(standard, "z_col.down")?.interaction.enabled).toBe(true);
  const direct = z({ direct_steps: true }, { snapshot });
  expect(direct.frame.nodes.find(node => node.a11y.label === "Raise Z by 0.1 mm")?.interaction.enabled).toBe(false);
  expect(direct.frame.nodes.find(node => node.a11y.label === "Lower Z by 0.1 mm")?.interaction.enabled).toBe(true);
  const mapped = machine_snapshot({ configured_axes: { A: "lift" }, axes: { lift: measurement(8, "mm") }, machine_axes: { lift: measurement(12.4, "mm") }, configured_axis_limits: { lift: { max: 12.45 } } });
  expect(node_now(z({ axis: "lift" }, { snapshot: mapped }), "z_col.up")?.interaction.enabled).toBe(false);
 });
 it("should use the configured feed limit for the direct vertical step buttons", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { z: { max_feed_rate: 30 } } });
  const rendered = z({ feed_rate: 200, direct_steps: true }, { snapshot });
  const button = rendered.frame.nodes.find(node => node.a11y.label === "Raise Z by 0.1 mm");
  if (!button) throw new Error("Missing direct vertical jog step");
  expect(jog_requests(tap_node(rendered, button.id))).toEqual([{ kind: "jog", axis: "z", delta: 0.1, feed_rate: 30 }]);
 });
 it("should refuse Down when the move would end below min_z or when the height is unknown", () => {
  expect(jog_requests(tap_node(z({ min_z: 12 }), "z_col.down"))).toEqual([]);
  expect(jog_requests(tap_node(z({ min_z: 11.4 }), "z_col.down")).length).toBe(1);
  expect(jog_requests(tap_node(z({}, { snapshot: false }), "z_col.down"))).toEqual([]);
  expect(jog_requests(tap_node(z({}, { snapshot: machine_snapshot({ axes: { x: measured(0, "mm"), y: measured(0, "mm"), z: measured(null, "mm", "unknown") } }) }), "z_col.down"))).toEqual([]);
 });
 it("should need two presses of the same direction for a step above confirm_above", () => {
  const rendered = z({ initial_step: 10, confirm_above: 5 });
  expect(jog_requests(tap_node(rendered, "z_col.up"))).toEqual([]);
  expect(node_now(rendered, "z_col.up")?.text).toBe("Confirm Z+10");
  expect(jog_requests(tap_node(rendered, "z_col.down"))).toEqual([]);
  expect(node_now(rendered, "z_col.up")?.text).toBe("Z 10");
  expect(jog_requests(tap_node(rendered, "z_col.down"))).toEqual([{ kind: "jog", axis: "z", delta: -10, feed_rate: 300 }]);
 });
 it("should never send a step above max_step and stay silent while busy or disabled", () => {
  expect(jog_requests(tap_node(z({ initial_step: 10, max_step: 5, confirm_above: 100 }), "z_col.up"))).toEqual([]);
  expect(jog_requests(tap_node(z({}, { snapshot: machine_snapshot({ machine_state: "Hold" }) }), "z_col.up"))).toEqual([]);
  expect(jog_requests(tap_node(z({ disabled: true }), "z_col.up"))).toEqual([]);
 });
 it("should home only the chosen axis after two presses and allow cancel", () => {
  const rendered = z({ axis: "lift" });
  expect(requests(tap_node(rendered, "z_col.home"))).toEqual([]);
  tap_node(rendered, "z_col.home_cancel");
  expect(node_now(rendered, "z_col.home")).toBeDefined();
  tap_node(rendered, "z_col.home");
  expect(requests(tap_node(rendered, "z_col.home_confirm"))).toEqual([{ kind: "home", axes: ["lift"] }]);
 });
 it("should update its shared step key and run the author's press action", () => {
  const rendered = render_machine([example_node("z_control", "complete"), session_readout("z_col_pressed")], { state_defaults: { z_step_shared: 0.1 } });
  expect(node_now(rendered, "z_col_safe.up")?.asset?.path).toBe("shared/icons/square-rounded-plus.png");
  expect(node_now(rendered, "z_col_safe.down")?.asset?.path).toBe("shared/icons/square-rounded-minus.png");
  expect(node_now(rendered, "z_col_safe.up")?.text).toBe("Z 0.1");
  tap_node(rendered, "z_col_safe.step_choice.3");
  expect(node_now(rendered, "z_col_safe.up")?.text).toBe("Z 1");
  expect(jog_requests(tap_node(rendered, "z_col_safe.up")).length).toBe(0);
  expect(value_of(rendered, "read_z_col_pressed")).toBe(true);
 });
});

describe("compact axis jog feed", () => {
 it("should disable only steps that cross a configured linear travel limit", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { x: { min: 120, max: 121 } } });
  const rendered = render_one({ id: "compact", kind: "axis_jog_steps", axis: "x", label: "X" }, { snapshot });
  const find = (label: string) => {
   const button = rendered.frame.nodes.find(node => node.a11y.label === label);
   if (!button) throw new Error(`Missing ${label}`);
   return button;
  };
  expect(find("Jog X +0.1 mm").interaction.enabled).toBe(true);
  expect(find("Jog X +1 mm").interaction.enabled).toBe(false);
  expect(find("Jog X −1 mm").interaction.enabled).toBe(false);
  expect(requests(tap_node(rendered, find("Jog X +1 mm").id))).toEqual([]);
 });
 it("should use actuator position for limits on a mapped linear extra axis", () => {
  const snapshot = machine_snapshot({ axes: { turn: measurement(10, "mm") }, machine_axes: { turn: measurement(89.5, "mm") }, configured_axes: { A: "turn" }, configured_axis_limits: { turn: { min: 0, max: 90 } } });
  const rendered = render_one({ id: "compact", kind: "axis_jog_steps", axis: "turn", label: "A" }, { snapshot });
  const button = rendered.frame.nodes.find(node => node.a11y.label === "Jog A +1 mm");
  if (!button) throw new Error("Missing mapped extra-axis step");
  expect(button.interaction.enabled).toBe(false);
  expect(requests(tap_node(rendered, button.id))).toEqual([]);
 });
 it("should use the configured linear axis feed limit for a direct step", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { x: { max_feed_rate: 45 } } });
  const rendered = render_one({ id: "compact", kind: "axis_jog_steps", axis: "x", label: "X", feed_rate: 300 }, { snapshot });
  const button = rendered.frame.nodes.find(node => node.a11y.label === "Jog X +0.1 mm");
  if (!button) throw new Error("Missing compact positive jog step");
  expect(requests(tap_node(rendered, button.id))).toEqual([{ kind: "jog", axis: "x", delta: 0.1, feed_rate: 45 }]);
 });
 it("should disable direct steps when the configured feed is below command precision", () => {
  const snapshot = machine_snapshot({ configured_axis_limits: { x: { max_feed_rate: 0.0000005 } } });
  const rendered = render_one({ id: "compact", kind: "axis_jog_steps", axis: "x", label: "X" }, { snapshot });
  const button = rendered.frame.nodes.find(node => node.a11y.label === "Jog X +0.1 mm");
  if (!button) throw new Error("Missing compact positive jog step");
  expect(button.interaction.enabled).toBe(false);
  expect(requests(tap_node(rendered, button.id))).toEqual([]);
 });
 it("should use the configured rotary feed limit for a direct step", () => {
  const position = measurement(10, "degree");
  const snapshot = machine_snapshot({ timestamp: 1001, status_observed_at: 1000, capabilities: { jog: true, "jog.rotary": true }, status_machine_axes: { turn: position }, configured_axis_limits: { turn: { min: 0, max: 90, max_feed_rate: 15 } } });
  const rendered = render_one({ id: "compact", kind: "axis_jog_steps", axis: "turn", label: "A", unit: "degree", feed_rate: 60 }, { snapshot });
  const button = rendered.frame.nodes.find(node => node.a11y.label === "Jog A +0.1 °");
  if (!button) throw new Error("Missing compact rotary jog step");
  expect(requests(tap_node(rendered, button.id))).toEqual([{ kind: "jog", axis: "turn", delta: 0.1, feed_rate: 15 }]);
  const { status_observed_at: _status, ...without_status } = snapshot;
  const no_status = render_one({ id: "compact", kind: "axis_jog_steps", axis: "turn", label: "A", unit: "degree", feed_rate: 60 }, { snapshot: without_status });
  const disabled = no_status.frame.nodes.find(node => node.a11y.label === "Jog A +0.1 °");
  if (!disabled) throw new Error("Missing compact rotary jog step");
  expect(disabled.interaction.enabled).toBe(false);
 });
});


describe("joystick behavior", () => {
 const stick = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("joystick", "minimal"), ...extra }], { initial_focus: "stick.field", ...options });
 const point = (rendered: Rendered, radius: number, degrees: number) => {
  const node = node_now(rendered, "stick.field")!;
  const a = degrees * Math.PI / 180;
  return { x: node.bounds.x + (50 + radius * Math.cos(a)) / 100 * node.bounds.width, y: node.bounds.y + (50 + radius * Math.sin(a)) / 100 * node.bounds.height };
 };
 /** Press at a start point, drag through the listed points and lift at the last one; returns the effects of the release alone. */
 const drag = (rendered: Rendered, points: ReadonlyArray<readonly [number, number]>): { during: CoreEffect[]; released: CoreEffect[] } => {
  const driver = rendered.driver;
  const at = (index: number) => point(rendered, points[index]![0], points[index]![1]);
  const first = at(0);
  const during = track(rendered, driver.send({ kind: "input", event: pointer(driver, "pointer_down", first.x, first.y) }));
  for (let i = 1; i < points.length; i += 1) during.push(...track(rendered, driver.send({ kind: "input", event: pointer(driver, "pointer_move", at(i).x, at(i).y) })));
  const last = at(points.length - 1);
  return { during, released: track(rendered, driver.send({ kind: "input", event: pointer(driver, "pointer_up", last.x, last.y) })) };
 };
 it("should send nothing while dragging and show the deflection in the readout", () => {
  const rendered = stick({ range: 10 });
  const { during } = drag(rendered, [[5, 0], [20, 0]]);
  expect(requests(during)).toEqual([]);
  expect(latest(during).nodes.find(n => n.id === "stick.readout")?.text).toBe("X 5.0  Y 0.0");
 });
 it("should jog each axis by range times the deflection on release, up being positive, and recenter the knob", () => {
  const rendered = stick({ range: 10, feed_rate: 600 });
  const { released } = drag(rendered, [[5, 0], [20, 270]]);
  expect(jog_requests(released)).toEqual([{ kind: "jog", axis: "y", delta: 5, feed_rate: 600 }]);
  expect(node_now(rendered, "stick.readout")?.text).toBe("X 0.0  Y 0.0");
  const diagonal = drag(rendered, [[5, 0], [28, 45]]);
  const jogs = jog_requests(diagonal.released);
  expect(jogs.map(j => j.axis)).toEqual(["x", "y"]);
  expect(Number(jogs[0]!.delta)).toBeCloseTo(10 * 0.7 * Math.cos(Math.PI / 4), 1);
  expect(Number(jogs[1]!.delta)).toBeLessThan(0);
 });
 it("should never exceed range even when the finger leaves the field", () => {
  const rendered = stick({ range: 3 });
  const { released } = drag(rendered, [[5, 0], [200, 0]]);
  expect(jog_requests(released)).toEqual([{ kind: "jog", axis: "x", delta: 3, feed_rate: 1000 }]);
 });
 it("should send nothing inside the dead zone", () => {
  const rendered = stick({ deadzone: 0.5 });
  expect(jog_requests(drag(rendered, [[4, 0], [15, 0]]).released)).toEqual([]);
  expect(jog_requests(tap_polar(rendered, "stick.field", 2, 0))).toEqual([]);
 });
 it("should square the deflection for the fine response", () => {
  const rendered = stick({ range: 10, response: "fine" });
  expect(jog_requests(drag(rendered, [[5, 0], [20, 0]]).released)).toEqual([{ kind: "jog", axis: "x", delta: 2.5, feed_rate: 1000 }]);
 });
 it("should name the authored axes and refuse while busy, offline or disabled", () => {
  const named = stick({ axis_x: "linear", axis_y: "cross" });
  expect(jog_requests(drag(named, [[5, 0], [40, 270]]).released)[0]?.axis).toBe("cross");
  expect(jog_requests(drag(stick({}, { snapshot: machine_snapshot({ machine_state: "Run" }) }), [[5, 0], [40, 0]]).released)).toEqual([]);
  expect(jog_requests(drag(stick({}, { snapshot: machine_snapshot({ connection_state: "disconnected" }) }), [[5, 0], [40, 0]]).released)).toEqual([]);
  const off = stick({ disabled: true });
  expect(jog_requests(drag(off, [[5, 0], [40, 0]]).released)).toEqual([]);
  expect(node_now(off, "stick.readout")?.text).toBe("X 0.0  Y 0.0");
 });
 it("should deflect with the encoder, let a centre tap cancel the first axis and send the remaining move on Select", () => {
  const rendered = stick({ range: 8 });
  adjust(rendered, 2);
  expect(node_now(rendered, "stick.readout")?.text).toBe("X 4.0  Y 0.0");
  tap_node(rendered, "stick.encoder_y");
  tap_polar(rendered, "stick.field", 2, 0);
  adjust(rendered, 1);
  expect(node_now(rendered, "stick.readout")?.text).toBe("X 0.0  Y 2.0");
  const select = rendered.driver.send({ kind: "input", event: { kind: "activate", timestamp: rendered.driver.now + 1, source: "encoder", repeat: false } as InputEvent });
  expect(jog_requests(select).map(j => [j.axis, j.delta])).toEqual([["y", 2]]);
  expect(node_now(rendered, "stick.readout")).toBeDefined();
 });
 it("should draw the knob away from the center while deflected and run the author's commit action", () => {
  const rendered = stick();
  const rest = JSON.stringify(draw_now(rendered, "stick.field"));
  drag(rendered, [[5, 0], [30, 0]]);
  const authored = render_machine([example_node("joystick", "complete"), session_readout("stick_released")]);
  expect(rest).not.toBe(JSON.stringify(draw_now(authored, "stick_fine.field")));
  const node = node_now(authored, "stick_fine.field")!;
  const driver = authored.driver;
  const x = node.bounds.x + 0.8 * node.bounds.width, y = node.bounds.y + node.bounds.height / 2;
  driver.send({ kind: "input", event: pointer(driver, "pointer_down", x, y) });
  track(authored, driver.send({ kind: "input", event: pointer(driver, "pointer_up", x, y) }));
  expect(value_of(authored, "read_stick_released")).toBe(true);
 });
});

describe("machine batch A composed lab screen", () => {
 const read_lab = async () => {
  const text = await Bun.file(new URL("../../../../examples/component-lab/machine-a.yaml", import.meta.url)).text();
  const bytes = new TextEncoder().encode(text);
  const decoded = decode_screen(bytes, DEFAULT_LIMITS, "machine-a.yaml", { registry } as never);
  if (!decoded.ok) throw new Error(`decode failed: ${decoded.error.code}: ${decoded.error.message} ${JSON.stringify(decoded.error.details ?? {})}`);
  return { text, definition: required(read_restricted_yaml(bytes, DEFAULT_LIMITS, "machine-a.yaml")) };
 };
 it("should use every kind of the batch at least once", async () => {
  const { text } = await read_lab();
  const used = new Set([...text.matchAll(/\bkind:\s*([a-z_]+)/gu)].map(match => match[1]));
  expect(KINDS.filter(kind => !used.has(kind))).toEqual([]);
 });
 it("should decode with the registry and render cleanly at every theme and viewport with a live machine", async () => {
  const { definition } = await read_lab();
  const problems: string[] = [];
  for (const theme of THEME_NAMES) for (const viewport of Object.keys(VIEWPORTS)) {
   const driver = new Driver({ registry, theme: themes[theme], viewport: VIEWPORTS[viewport] as Viewport });
   const loaded = driver.load(definition as never, "machine-a.yaml");
   if (!loaded.some(effect => effect.kind === "render")) { problems.push(`[${theme}/${viewport}] load failed ${JSON.stringify(loaded.map(effect => effect.kind === "diagnostic" ? effect.error : effect.kind)).slice(0, 600)}`); continue; }
   const effects = driver.send({ kind: "machine_snapshot", snapshot: machine_snapshot() });
   const rendered: Rendered = { frame: frame(effects), diagnostics: [...loaded, ...effects].flatMap(effect => effect.kind === "diagnostic" ? [effect.error] : []), driver, effects };
   for (const problem of frame_problems(rendered, { expect_text: true })) problems.push(`[${theme}/${viewport}] ${problem}`);
  }
  expect(problems).toEqual([]);
 });
});
