// External
import { describe, expect, it } from "bun:test";
// Ours
import type { CoreEffect, InputEvent, MachineSnapshot, NodeDefinition, RenderFrame, RenderNode, Viewport } from "@smoothie-control/contracts";
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { decode_screen, read_restricted_yaml } from "../index.ts";
import { Driver, frame, required, screen } from "./runtime_helpers.ts";
import { THEME_NAMES, VIEWPORTS, decode_nodes, draw_of, entries, example_node, find_node, frame_problems, nodes_under, registry, registry_issues, texts_of, themes, type Node, type Rendered } from "./components_helpers.ts";

/** The 21 kinds of the machine batch part A (motion, thermal and positioning). */
export const KINDS = ["temperature_view", "temperature_control", "temperature_graph", "heater_card", "axis_position", "axis_control", "axis_pad", "xy_pad", "z_control", "jog_pad", "jog_cluster", "joystick", "step_selector", "feed_override", "speed_override", "flow_override", "babystep_control", "z_offset_control", "leveling_heatmap", "bed_view", "home_buttons"] as const;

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
  expect(present.length).toBe(only === undefined ? 21 : present.length);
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

describe("step_selector behavior", () => {
 it("should store the tapped step under the shared key and run the author's change actions", () => {
  const node = { ...example_node("step_selector", "complete"), step_key: "jog_step_mm" };
  const rendered = render_machine([node, readout("jog_step_mm"), session_readout("step_changed")], { state_defaults: { jog_step_mm: 1 } });
  expect(value_of(rendered, "read_jog_step_mm")).toBe(1);
  const effects = tap_node(rendered, "pad_step.step.2");
  const last = latest(effects);
  expect(last.nodes.find(n => n.id === "read_jog_step_mm")?.value).toBe(10);
  expect(last.nodes.find(n => n.id === "read_step_changed")?.value).toBe(true);
  expect(requests(effects)).toEqual([]);
 });
 it("should move the marker to the current step and mark only that cell", () => {
  const rendered = render_machine([{ ...example_node("step_selector", "complete"), step_key: "s" }], { state_defaults: { s: 0.1 } });
  const visible = (r: Rendered) => nodes_under(r, "pad_step").filter(n => n.id.startsWith("pad_step.marker.")).map(n => n.id);
  expect(visible(rendered)).toEqual(["pad_step.marker.0"]);
  const after = latest(tap_node(rendered, "pad_step.step.3"));
  expect(after.nodes.filter(n => n.id.startsWith("pad_step.marker.")).map(n => n.id)).toEqual(["pad_step.marker.3"]);
 });
 it("should change style between the variants", () => {
  const style = (variant: string) => find_node(render_machine([{ ...example_node("step_selector", "minimal"), variant }]), "jog_step")?.style;
  expect(style("outlined")?.border_width).not.toBe(style("filled")?.border_width);
  expect(style("filled")?.background).not.toBe(style("outlined")?.background);
 });
});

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

describe("temperature_control behavior", () => {
 const control = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("temperature_control", "minimal"), ...extra }, readout("t_target")], { state_defaults: { t_target: 0 }, ...options });
 it("should step the target with plus and minus inside the bounds without sending anything", () => {
  const rendered = control({ target_key: "t_target", step: 10, max_target: 25 });
  expect(value_of(rendered, "read_t_target")).toBe(0);
  expect(requests(tap_node(rendered, "hotend_ctl.plus"))).toEqual([]);
  expect(value_of(rendered, "read_t_target")).toBe(10);
  tap_node(rendered, "hotend_ctl.plus");
  tap_node(rendered, "hotend_ctl.plus");
  expect(value_of(rendered, "read_t_target")).toBe(25);
  tap_node(rendered, "hotend_ctl.minus");
  tap_node(rendered, "hotend_ctl.minus");
  tap_node(rendered, "hotend_ctl.minus");
  tap_node(rendered, "hotend_ctl.minus");
  expect(value_of(rendered, "read_t_target")).toBe(0);
  expect(node_now(rendered, "hotend_ctl.target")?.text).toBe("0°C");
 });
 it("should send the shown target to the named output when Set is pressed", () => {
  const rendered = control({ target_key: "t_target", output_id: "hotend0", step: 5 });
  tap_node(rendered, "hotend_ctl.plus");
  tap_node(rendered, "hotend_ctl.plus");
  expect(requests(tap_node(rendered, "hotend_ctl.set"))).toEqual([{ kind: "set_output", output_id: "hotend0", value: 10, unit: "celsius" }]);
 });
 it("should send zero and reset the target when Off is pressed, even while disabled", () => {
  const rendered = control({ target_key: "t_target", disabled: true, initial_target: 50 }, { state_defaults: { t_target: 50 } });
  expect(requests(tap_node(rendered, "hotend_ctl.set"))).toEqual([]);
  expect(requests(tap_node(rendered, "hotend_ctl.off"))).toEqual([{ kind: "set_output", output_id: "hotend", value: 0, unit: "celsius" }]);
  expect(value_of(rendered, "read_t_target")).toBe(0);
 });
 it("should refuse Set while the machine is not connected but still allow Off", () => {
  const rendered = control({ target_key: "t_target" }, { snapshot: machine_snapshot({ connection_state: "disconnected" }) });
  expect(requests(tap_node(rendered, "hotend_ctl.set"))).toEqual([]);
  expect(requests(tap_node(rendered, "hotend_ctl.off")).length).toBe(1);
 });
 it("should apply a preset to the target only and clamp it to max_target", () => {
  const rendered = control({ target_key: "t_target", presets: [200, 300], max_target: 250 });
  expect(requests(tap_node(rendered, "hotend_ctl.preset.1"))).toEqual([]);
  expect(value_of(rendered, "read_t_target")).toBe(250);
  tap_node(rendered, "hotend_ctl.preset.0");
  expect(value_of(rendered, "read_t_target")).toBe(200);
 });
 it("should read the measured value from the chosen standard source and from a bound value", () => {
  expect(node_now(control({ source: "bed" }), "hotend_ctl.value")?.text).toBe("60");
  expect(node_now(control(), "hotend_ctl.value")?.text).toBe("205");
  expect(node_now(control({ source: "chamber" }), "hotend_ctl.value")?.text).toBe("31");
  expect(node_now(control({ bindings: { value: "machine.temperatures.B.value" } }), "hotend_ctl.value")?.text).toBe("60");
 });
 it("should run the author's change, apply and off actions", () => {
  const rendered = render_machine([example_node("temperature_control", "complete"), session_readout("bed_applied")]);
  tap_node(rendered, "bed_ctl.set");
  expect(value_of(rendered, "read_bed_applied")).toBe(true);
 });
 it("should style the Set button by tone", () => {
  const background = (tone: string) => node_now(control({ tone }), "hotend_ctl.set")?.style.background;
  expect(background("success")).not.toBe(background("error"));
 });
});

describe("axis_control behavior", () => {
 const axis = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("axis_control", "minimal"), ...extra }], options);
 it("should jog the axis by plus and minus one step at the feed rate", () => {
  const rendered = axis({ axis: "y", feed_rate: 500, initial_step: 1 });
  expect(jog_requests(tap_node(rendered, "x_axis.plus"))).toEqual([{ kind: "jog", axis: "y", delta: 1, feed_rate: 500 }]);
  expect(jog_requests(tap_node(rendered, "x_axis.minus"))).toEqual([{ kind: "jog", axis: "y", delta: -1, feed_rate: 500 }]);
 });
 it("should show the live position of the chosen axis", () => {
  expect(node_now(axis({ decimals: 1 }), "x_axis.value")?.text).toBe("120.5");
  expect(node_now(axis({ axis: "z", decimals: 1 }), "x_axis.value")?.text).toBe("12.4");
 });
 it("should need a second press of a large step and show Confirm on the armed button", () => {
  const rendered = axis({ initial_step: 10, confirm_above: 5 });
  expect(jog_requests(tap_node(rendered, "x_axis.plus"))).toEqual([]);
  expect(node_now(rendered, "x_axis.plus")?.text).toBe("Confirm +10");
  expect(node_now(rendered, "x_axis.minus")?.text).toBe("-10");
  expect(jog_requests(tap_node(rendered, "x_axis.minus"))).toEqual([]);
  expect(jog_requests(tap_node(rendered, "x_axis.minus"))).toEqual([{ kind: "jog", axis: "x", delta: -10, feed_rate: 1000 }]);
  expect(jog_requests(tap_node(rendered, "x_axis.minus"))).toEqual([]);
 });
 it("should disarm a large step when the step selector changes", () => {
  const rendered = axis({ initial_step: 10, confirm_above: 5, show_steps: true });
  tap_node(rendered, "x_axis.plus");
  expect(node_now(rendered, "x_axis.plus")?.text).toBe("Confirm +10");
  tap_node(rendered, "x_axis.steps.step.0");
  tap_node(rendered, "x_axis.steps.step.2");
  expect(node_now(rendered, "x_axis.plus")?.text).toBe("+10");
 });
 it("should refuse every jog above max_step, while not idle and while disabled", () => {
  expect(jog_requests(tap_node(axis({ initial_step: 10, confirm_above: 100, max_step: 5 }), "x_axis.plus"))).toEqual([]);
  expect(jog_requests(tap_node(axis({}, { snapshot: machine_snapshot({ machine_state: "Run" }) }), "x_axis.plus"))).toEqual([]);
  expect(jog_requests(tap_node(axis({ disabled: true }), "x_axis.plus"))).toEqual([]);
 });
 it("should home the axis only after Home and Confirm home, and cancel", () => {
  const rendered = axis({ axis: "z" });
  expect(requests(tap_node(rendered, "x_axis.home"))).toEqual([]);
  expect(node_now(rendered, "x_axis.home_cancel")).toBeDefined();
  tap_node(rendered, "x_axis.home_cancel");
  expect(node_now(rendered, "x_axis.home")).toBeDefined();
  tap_node(rendered, "x_axis.home");
  expect(requests(tap_node(rendered, "x_axis.home_confirm"))).toEqual([{ kind: "home", axes: ["z"] }]);
  expect(node_now(rendered, "x_axis.home")).toBeDefined();
 });
 it("should follow a step written by a shared step selector and run the author's actions", () => {
  const rendered = render_machine([{ ...example_node("axis_control", "complete"), show_steps: false }, { ...example_node("step_selector", "minimal"), step_key: "z_step" }, session_readout("z_pressed")], { state_defaults: { z_step: 0.1 } });
  expect(node_now(rendered, "z_axis.plus")?.text).toBe("+0.1");
  tap_node(rendered, "jog_step.step.1");
  expect(node_now(rendered, "z_axis.plus")?.text).toBe("+1");
  expect(jog_requests(tap_node(rendered, "z_axis.plus"))).toEqual([{ kind: "jog", axis: "z", delta: 1, feed_rate: 300 }]);
  expect(value_of(rendered, "read_z_pressed")).toBe(true);
 });
});


const texts_now = (rendered: Rendered, prefix: string): Record<string, string> => Object.fromEntries(current(rendered).nodes.filter(n => n.id.startsWith(prefix) && typeof n.text === "string" && n.text !== "").map(n => [n.id, n.text as string]));
const draw_now = (rendered: Rendered, id: string) => node_now(rendered, id)?.draw ?? [];
const measured = (value: number | null, unit: string, validity: "known" | "unknown" | "stale" = "known") => ({ value, unit, observed_at: 1000, validity }) as never;

describe("temperature_view and heater_card behavior", () => {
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
 const card = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("heater_card", "minimal"), ...extra }, session_readout("bed_opened")], options);
 it("should say Off, Heating, Ready, Cooling and No data from the reading and the bound target", () => {
  const status = (rendered: Rendered) => node_now(rendered, "hotend_card.status")?.text;
  expect(status(card())).toBe("Off");
  expect(status(card({ bindings: { target: "250" } }))).toBe("Heating");
  expect(status(card({ bindings: { target: "206" } }))).toBe("Ready");
  expect(status(card({ bindings: { target: "150" } }))).toBe("Cooling");
  expect(status(card({}, { snapshot: false }))).toBe("No data");
  expect(status(card({ bindings: { target: "250" } }, { snapshot: machine_snapshot({ temperatures: { T: measured(null, "celsius", "unknown") } }) }))).toBe("No data");
 });
 it("should show the HOT badge only while the heater is off and above hot_at", () => {
  expect(node_now(card(), "hotend_card.hot_badge")).toBeDefined();
  expect(node_now(card({ hot_at: 300 }), "hotend_card.hot_badge")).toBeUndefined();
  expect(node_now(card({ bindings: { target: "250" } }), "hotend_card.hot_badge")).toBeUndefined();
 });
 it("should raise select with the author's actions when tapped and draw a bar that follows the target", () => {
  const rendered = render_machine([example_node("heater_card", "complete"), session_readout("bed_opened")]);
  tap_node(rendered, "bed_card.tap");
  expect(value_of(rendered, "read_bed_opened")).toBe(true);
  const bar = (target: string) => JSON.stringify(draw_now(card({ bindings: { target } }), "hotend_card.bar"));
  expect(bar("250")).not.toBe(bar("400"));
 });
});

describe("axis_position behavior", () => {
 it("should show the live work and machine positions with the authored decimals", () => {
  const values = (rendered: Rendered, id: string) => [0, 1, 2].map(i => node_now(rendered, `${id}.value.${i}`)?.text);
  expect(values(render_machine([example_node("axis_position", "minimal")]), "dro")).toEqual(["120.50", "80.25", "12.40"]);
  const machine = render_machine([example_node("axis_position", "complete")]);
  expect(values(machine, "dro_machine")).toEqual(["120.500", "80.250", "12.400"]);
  expect(node_now(machine, "dro_machine.value.3")?.text).toBe("--");
 });
 it("should use the machine coordinate map for space machine and the work map for space work", () => {
  const work = { x: measured(1, "mm"), y: measured(2, "mm"), z: measured(3, "mm") };
  const machine_map = { x: measured(11, "mm"), y: measured(22, "mm"), z: measured(33, "mm") };
  const snapshot = machine_snapshot({ axes: work, work_axes: work, machine_axes: machine_map });
  const first = (space: string) => node_now(render_machine([{ ...example_node("axis_position", "minimal"), space }], { snapshot }), "dro.value.0")?.text;
  expect(first("work")).toBe("1.00");
  expect(first("machine")).toBe("11.00");
 });
 it("should mark homed, unhomed and unknown axes with different dots and update on a new snapshot", () => {
  const rendered = render_machine([example_node("axis_position", "minimal")], { snapshot: machine_snapshot({ homed: { x: "known_unhomed", y: "known_homed", z: "unknown" } }) });
  const dots = (r: Rendered) => current(r).nodes.filter(n => /^dro\.(homed|unhomed|unknown)\.\d$/.test(n.id)).map(n => n.id).sort();
  expect(dots(rendered)).toEqual(["dro.homed.1", "dro.unhomed.0", "dro.unhomed.2"]);
  const later = rendered.send_snapshot(machine_snapshot());
  expect(later.frame.nodes.filter(n => /^dro\.homed\.\d$/.test(n.id)).length).toBe(3);
 });
 it("should lay the axes out in a row when horizontal and hide the dots when show_homed is off", () => {
  const rendered = render_machine([{ ...example_node("axis_position", "minimal"), orientation: "horizontal", show_homed: false }]);
  const xs = [0, 1, 2].map(i => node_now(rendered, `dro.axis.${i}`)?.bounds.x ?? 0);
  expect(xs[1]).toBeGreaterThan(xs[0] ?? 0);
  expect(xs[2]).toBeGreaterThan(xs[1] ?? 0);
  expect(current(rendered).nodes.some(n => /^dro\.(un)?homed\./.test(n.id))).toBe(false);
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

describe("bed_view behavior", () => {
 it("should draw the head only when its position is known and move it with the snapshot", () => {
  const node = example_node("bed_view", "minimal");
  const without = draw_now(render_machine([node], { snapshot: false }), "bed");
  const rendered = render_machine([node]);
  const with_head = draw_now(rendered, "bed");
  expect(with_head.length).toBeGreaterThan(without.length);
  const moved = rendered.send_snapshot(machine_snapshot({ axes: { x: measured(10, "mm"), y: measured(10, "mm"), z: measured(0, "mm") }, work_axes: { x: measured(10, "mm"), y: measured(10, "mm"), z: measured(0, "mm") } }));
  expect(JSON.stringify(moved.frame.nodes.find(n => n.id === "bed")?.draw)).not.toBe(JSON.stringify(with_head));
 });
 it("should flip the head with the origin corner", () => {
  const head = (origin: string) => JSON.stringify(draw_now(render_machine([{ ...example_node("bed_view", "minimal"), origin }]), "bed"));
  expect(head("front_left")).not.toBe(head("front_right"));
  expect(head("front_left")).not.toBe(head("back_left"));
 });
 it("should draw the work area rectangle and the probed mesh from state", () => {
  const complete = example_node("bed_view", "complete");
  const no_mesh = draw_now(render_machine([complete]), "bed_wide").length;
  const mesh = Array.from({ length: 25 }, (_, i) => (i % 5 - 2) * 0.05);
  const with_mesh = draw_now(render_machine([complete], { state_defaults: { bed_mesh: mesh } }), "bed_wide").length;
  expect(with_mesh).toBeGreaterThan(no_mesh);
  const minimal_count = draw_now(render_machine([{ ...complete, area_x: undefined, area_y: undefined, area_width: undefined, area_height: undefined }]), "bed_wide").length;
  expect(minimal_count).toBeLessThan(no_mesh);
 });
 it("should print no machine requests and be focusable with an accessible name", () => {
  const rendered = render_machine([example_node("bed_view", "minimal")]);
  expect(requests(tap_node(rendered, "bed"))).toEqual([]);
  expect(node_now(rendered, "bed")?.a11y?.label).toBe("Bed with head position");
 });
});


describe("home_buttons behavior", () => {
 const homing = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("home_buttons", "minimal"), ...extra }], options);
 it("should send nothing on the first press and offer Confirm and Cancel", () => {
  const rendered = homing();
  expect(requests(tap_node(rendered, "homing.axis_y"))).toEqual([]);
  expect(node_now(rendered, "homing.confirm_y")?.text).toBe("Confirm Y");
  expect(node_now(rendered, "homing.cancel")).toBeDefined();
 });
 it("should home exactly the confirmed axis after the second step", () => {
  const rendered = homing({ axis_x: "linear", axis_y: "cross", axis_z: "lift" });
  tap_node(rendered, "homing.axis_z");
  expect(requests(tap_node(rendered, "homing.confirm_z"))).toEqual([{ kind: "home", axes: ["lift"] }]);
  expect(node_now(rendered, "homing.confirm_z")).toBeUndefined();
  tap_node(rendered, "homing.axis");
  expect(requests(tap_node(rendered, "homing.confirm_x"))).toEqual([{ kind: "home", axes: ["linear"] }]);
 });
 it("should home all three axes in one request only after confirmation", () => {
  const rendered = homing();
  tap_node(rendered, "homing.all");
  expect(requests(tap_node(rendered, "homing.confirm"))).toEqual([{ kind: "home", axes: ["x", "y", "z"] }]);
 });
 it("should cancel without sending and let another button replace the armed one", () => {
  const rendered = homing();
  tap_node(rendered, "homing.axis");
  expect(requests(tap_node(rendered, "homing.cancel"))).toEqual([]);
  expect(node_now(rendered, "homing.confirm_x")).toBeUndefined();
  tap_node(rendered, "homing.axis");
  tap_node(rendered, "homing.axis_y");
  expect(node_now(rendered, "homing.confirm_x")).toBeUndefined();
  expect(requests(tap_node(rendered, "homing.confirm_y"))).toEqual([{ kind: "home", axes: ["y"] }]);
 });
 it("should refuse to arm while the machine is not connected and Idle", () => {
  const rendered = homing({}, { snapshot: machine_snapshot({ machine_state: "Run" }) });
  tap_node(rendered, "homing.axis");
  expect(node_now(rendered, "homing.confirm_x")).toBeUndefined();
  const offline = homing({}, { snapshot: machine_snapshot({ connection_state: "disconnected" }) });
  tap_node(offline, "homing.all");
  expect(node_now(offline, "homing.confirm")).toBeUndefined();
 });
 it("should show only the chosen buttons and run the author's home action", () => {
  const rendered = render_machine([example_node("home_buttons", "complete"), session_readout("homing_sent")]);
  const ids = current(rendered).nodes.filter(n => n.id.startsWith("homing_named.") && n.text).map(n => n.id);
  expect(ids.some(id => id.endsWith(".axis") || id.endsWith(".axis_y"))).toBe(false);
  tap_node(rendered, "homing_named.axis_z");
  tap_node(rendered, "homing_named.confirm_z");
  expect(value_of(rendered, "read_homing_sent")).toBe(true);
 });
 it("should mark each axis from the homed state of the snapshot", () => {
  const marked = (homed: Record<string, "known_homed" | "known_unhomed" | "unknown">) => node_now(homing({}, { snapshot: machine_snapshot({ homed }) }), "homing.axis_z")?.text;
  expect(marked({ x: "known_homed", y: "known_homed", z: "known_homed" })).not.toBe(marked({ x: "known_homed", y: "known_homed", z: "known_unhomed" }));
 });
});

describe("override widgets behavior", () => {
 const feed = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("feed_override", "complete"), ...extra }, readout("feed_override_percent"), session_readout("feed_override_committed")], { state_defaults: { feed_override_percent: 100 }, ...options });
 const bar_tap = (rendered: Rendered, fraction: number) => {
  const bar = node_now(rendered, "feed_ovr_fine.bar")!;
  return tap_at(rendered, bar.bounds.x + fraction * bar.bounds.width, bar.bounds.y + bar.bounds.height / 2);
 };
 it("should set the percentage from the touched position, snapped to the step and clamped to the range", () => {
  const rendered = feed();
  bar_tap(rendered, 0.5);
  expect(value_of(rendered, "read_feed_override_percent")).toBe(110);
  bar_tap(rendered, 0);
  expect(value_of(rendered, "read_feed_override_percent")).toBe(20);
  bar_tap(rendered, 0.995);
  expect(value_of(rendered, "read_feed_override_percent")).toBe(200);
  expect(node_now(rendered, "feed_ovr_fine.value")?.text).toBe("200%");
 });
 it("should follow a drag and raise commit with the author's actions when the finger lifts", () => {
  const rendered = feed();
  const bar = node_now(rendered, "feed_ovr_fine.bar")!;
  const driver = rendered.driver;
  const y = bar.bounds.y + bar.bounds.height / 2;
  driver.send({ kind: "input", event: pointer(driver, "pointer_down", bar.bounds.x + 0.3 * bar.bounds.width, y) });
  const moved = track(rendered, driver.send({ kind: "input", event: pointer(driver, "pointer_move", bar.bounds.x + 0.8 * bar.bounds.width, y) }));
  expect(latest(moved).nodes.find(n => n.id === "read_feed_override_percent")?.value).toBeGreaterThan(130);
  expect(value_of(rendered, "read_feed_override_committed")).not.toBe(true);
  track(rendered, driver.send({ kind: "input", event: pointer(driver, "pointer_up", bar.bounds.x + 0.8 * bar.bounds.width, y) }));
  expect(value_of(rendered, "read_feed_override_committed")).toBe(true);
 });
 it("should step with minus and plus, reset to the reference, and never leave the range", () => {
  const rendered = feed({ initial: 100 });
  tap_node(rendered, "feed_ovr_fine.plus");
  expect(value_of(rendered, "read_feed_override_percent")).toBe(110);
  tap_node(rendered, "feed_ovr_fine.minus");
  tap_node(rendered, "feed_ovr_fine.minus");
  expect(value_of(rendered, "read_feed_override_percent")).toBe(90);
  tap_node(rendered, "feed_ovr_fine.reset");
  expect(value_of(rendered, "read_feed_override_percent")).toBe(100);
  for (let i = 0; i < 12; i += 1) tap_node(rendered, "feed_ovr_fine.minus");
  expect(value_of(rendered, "read_feed_override_percent")).toBe(20);
 });
 it("should move by detents with the encoder and send one feed override request per detent step", () => {
  const rendered = feed({}, { initial_focus: "feed_ovr_fine.bar" });
  const effects = adjust(rendered, 3);
  expect(requests(effects)).toEqual([{ kind: "set_override", target: "feed", percent: 130 }]);
  expect(value_of(rendered, "read_feed_override_percent")).toBe(130);
  adjust(rendered, -50);
  expect(value_of(rendered, "read_feed_override_percent")).toBe(80);
  expect(requests(tap_node(rendered, "feed_ovr_fine.plus"))).toEqual([{ kind: "set_override", target: "feed", percent: 90 }]);
 });
 it("should send the override only at the commit of a drag, never while the finger moves, and never with send off or disabled", () => {
  const rendered = feed();
  const bar = node_now(rendered, "feed_ovr_fine.bar")!;
  const driver = rendered.driver;
  const y = bar.bounds.y + bar.bounds.height / 2;
  const down = driver.send({ kind: "input", event: pointer(driver, "pointer_down", bar.bounds.x + 0.3 * bar.bounds.width, y) });
  const moved = driver.send({ kind: "input", event: pointer(driver, "pointer_move", bar.bounds.x + 0.8 * bar.bounds.width, y) });
  expect(requests([...down, ...moved])).toEqual([]);
  const lifted = requests(driver.send({ kind: "input", event: pointer(driver, "pointer_up", bar.bounds.x + 0.8 * bar.bounds.width, y) }));
  expect(lifted.length).toBe(1);
  expect(lifted[0]).toMatchObject({ kind: "set_override", target: "feed" });
  expect(requests(tap_node(feed({ send: false }), "feed_ovr_fine.plus"))).toEqual([]);
  expect(requests(tap_node(feed({ disabled: true }), "feed_ovr_fine.plus"))).toEqual([]);
  const stepped = feed();
  tap_node(stepped, "feed_ovr_fine.minus");
  expect(requests(tap_node(stepped, "feed_ovr_fine.reset"))).toEqual([{ kind: "set_override", target: "feed", percent: 100 }]);
 });
 it("should ignore the bar and the buttons while disabled", () => {
  const rendered = feed({ disabled: true });
  bar_tap(rendered, 0.995);
  tap_node(rendered, "feed_ovr_fine.plus");
  expect(value_of(rendered, "read_feed_override_percent")).toBe(100);
 });
 it("should offer the same behavior in speed_override and flow_override with their own labels and defaults", () => {
  for (const kind of ["speed_override", "flow_override"] as const) {
   const node = example_node(kind, "minimal");
   const rendered = render_machine([node]);
   const id = String(node.id);
   const before = node_now(rendered, `${id}.value`)?.text;
   tap_node(rendered, `${id}.plus`);
   expect(node_now(rendered, `${id}.value`)?.text).not.toBe(before);
   tap_node(rendered, `${id}.reset`);
   expect(node_now(rendered, `${id}.value`)?.text).toBe(before);
   const sent = requests(tap_node(rendered, `${id}.plus`));
   expect(sent.length).toBe(1);
   expect(sent[0]).toMatchObject({ kind: "set_override", target: kind === "speed_override" ? "speed" : "flow" });
  }
  expect(node_now(render_machine([example_node("speed_override", "minimal")]), `${example_node("speed_override", "minimal").id}.name`)?.text).not.toBe(node_now(render_machine([example_node("flow_override", "minimal")]), `${example_node("flow_override", "minimal").id}.name`)?.text);
 });
});

describe("offset widgets behavior", () => {
 const baby = (extra: Record<string, unknown> = {}) => render_machine([{ ...example_node("babystep_control", "complete"), ...extra }, readout("babystep_total"), readout("babystep_last"), session_readout("babystep_changed")], { state_defaults: { babystep_total: 0, babystep_last: 0 } });
 it("should add the small and large steps to the total, remember the last change and run the author's change action", () => {
  const rendered = baby();
  tap_node(rendered, "babystep_fine.up_small");
  expect(value_of(rendered, "read_babystep_total")).toBeCloseTo(0.005, 6);
  expect(value_of(rendered, "read_babystep_last")).toBeCloseTo(0.005, 6);
  tap_node(rendered, "babystep_fine.down_large");
  expect(value_of(rendered, "read_babystep_total")).toBeCloseTo(-0.015, 6);
  expect(value_of(rendered, "read_babystep_last")).toBeCloseTo(-0.02, 6);
  expect(value_of(rendered, "read_babystep_changed")).toBe(true);
  expect((node_now(rendered, "babystep_fine.value_active") ?? node_now(rendered, "babystep_fine.value"))?.text).toBe("-0.015mm");
 });
 it("should never pass max_offset and record the clamped change", () => {
  const rendered = baby({ max_offset: 0.03, step_large: 0.02 });
  tap_node(rendered, "babystep_fine.up_large");
  tap_node(rendered, "babystep_fine.up_large");
  expect(value_of(rendered, "read_babystep_total")).toBeCloseTo(0.03, 6);
  expect(value_of(rendered, "read_babystep_last")).toBeCloseTo(0.01, 6);
 });
 it("should reset the total to zero, report the undone amount and send the undoing babystep request", () => {
  const rendered = baby();
  const pressed = requests(tap_node(rendered, "babystep_fine.up_large"));
  expect(pressed.length).toBe(1);
  expect(pressed[0]).toMatchObject({ kind: "set_babystep", axis: "z" });
  expect(pressed[0]?.delta as number).toBeCloseTo(0.02, 6);
  const effects = tap_node(rendered, "babystep_fine.reset");
  expect(value_of(rendered, "read_babystep_total")).toBe(0);
  expect(value_of(rendered, "read_babystep_last")).toBeCloseTo(-0.02, 6);
  const undone = requests(effects);
  expect(undone.length).toBe(1);
  expect(undone[0]).toMatchObject({ kind: "set_babystep", axis: "z" });
  expect(undone[0]?.delta as number).toBeCloseTo(-0.02, 6);
 });
 it("should send no babystep request at the limit, with send off, or on another axis name when authored", () => {
  const limited = baby({ max_offset: 0.02, step_large: 0.02 });
  tap_node(limited, "babystep_fine.up_large");
  expect(requests(tap_node(limited, "babystep_fine.up_large"))).toEqual([]);
  expect(requests(tap_node(baby({ send: false }), "babystep_fine.up_small"))).toEqual([]);
  expect(requests(tap_node(baby({ axis: "a" }), "babystep_fine.up_small"))[0]).toMatchObject({ kind: "set_babystep", axis: "a" });
 });
 const zoff = (extra: Record<string, unknown> = {}) => render_machine([{ ...example_node("z_offset_control", "complete"), ...extra }, readout("probe_z_offset"), readout("probe_z_offset_saved"), session_readout("probe_offset_saved")], { state_defaults: { probe_z_offset: -1.25, probe_z_offset_saved: -1.25 } });
 it("should edit the offset within min and max and show it with the authored decimals", () => {
  const rendered = zoff();
  expect(node_now(rendered, "zoff_probe.value")?.text).toContain("-1.250");
  tap_node(rendered, "zoff_probe.up_coarse");
  expect(value_of(rendered, "read_probe_z_offset")).toBeCloseTo(-1.2, 6);
  for (let i = 0; i < 60; i += 1) tap_node(rendered, "zoff_probe.up_coarse");
  expect(value_of(rendered, "read_probe_z_offset")).toBe(1);
  for (let i = 0; i < 120; i += 1) tap_node(rendered, "zoff_probe.down_coarse");
  expect(value_of(rendered, "read_probe_z_offset")).toBe(-3);
 });
 it("should save the edited value, run the author's save action and revert to the saved value", () => {
  const rendered = zoff();
  tap_node(rendered, "zoff_probe.up_fine");
  tap_node(rendered, "zoff_probe.up_fine");
  expect(value_of(rendered, "read_probe_z_offset_saved")).toBe(-1.25);
  expect(value_of(rendered, "read_probe_offset_saved")).not.toBe(true);
  tap_node(rendered, "zoff_probe.save");
  expect(value_of(rendered, "read_probe_z_offset_saved")).toBeCloseTo(-1.24, 6);
  expect(value_of(rendered, "read_probe_offset_saved")).toBe(true);
  tap_node(rendered, "zoff_probe.down_coarse");
  tap_node(rendered, "zoff_probe.revert");
  expect(value_of(rendered, "read_probe_z_offset")).toBeCloseTo(-1.24, 6);
 });
 it("should send the edited value as a Z offset request only at Save, and nothing with send off", () => {
  const rendered = zoff();
  expect(requests(tap_node(rendered, "zoff_probe.up_fine"))).toEqual([]);
  const saved = requests(tap_node(rendered, "zoff_probe.save"));
  expect(saved.length).toBe(1);
  expect(saved[0]).toMatchObject({ kind: "set_z_offset" });
  expect(saved[0]?.value as number).toBeCloseTo(-1.245, 6);
  const quiet = zoff({ send: false });
  tap_node(quiet, "zoff_probe.up_fine");
  expect(requests(tap_node(quiet, "zoff_probe.save"))).toEqual([]);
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

describe("xy_pad behavior", () => {
 const pad = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("xy_pad", "minimal"), ...extra }], options);
 const tap_map = (rendered: Rendered, u: number, v: number, id = "goto.map") => {
  const node = node_now(rendered, id)!;
  return tap_at(rendered, node.bounds.x + u * node.bounds.width, node.bounds.y + v * node.bounds.height);
 };
 it("should print the chosen target and the distance, and send nothing by choosing it", () => {
  const rendered = pad();
  expect(node_now(rendered, "goto.readout")?.text).toBe("Tap the map to choose a target");
  expect(requests(tap_map(rendered, 0.5, 0.5))).toEqual([]);
  expect(node_now(rendered, "goto.readout")?.text).toBe("X 100.0  Y 100.0  move 28.5");
 });
 it("should map the upper left corner to the minimum x and the maximum y and clamp outside touches", () => {
  const rendered = pad();
  tap_map(rendered, 0.04, 0.04);
  expect(node_now(rendered, "goto.readout")?.text).toMatch(/^X 0\.0  Y 200\.0 /);
  tap_map(rendered, 0.999, 0.999);
  expect(node_now(rendered, "goto.readout")?.text).toMatch(/^X 200\.0  Y 0\.0 /);
 });
 it("should jog the difference between the target and the head when Go is pressed, then forget the target", () => {
  const rendered = pad({ feed_rate: 400 });
  tap_map(rendered, 0.5, 0.5);
  expect(jog_requests(tap_node(rendered, "goto.go"))).toEqual([{ kind: "jog", axis: "x", delta: -20.5, feed_rate: 400 }, { kind: "jog", axis: "y", delta: 19.75, feed_rate: 400 }]);
  expect(node_now(rendered, "goto.readout")?.text).toBe("Tap the map to choose a target");
 });
 it("should name the authored axes in the requests", () => {
  const rendered = pad({ axis_x: "linear", axis_y: "cross" });
  tap_map(rendered, 0.5, 0.5);
  expect(jog_requests(tap_node(rendered, "goto.go")).map(i => i.axis)).toEqual(["linear", "cross"]);
 });
 it("should refuse a move longer than max_move, while not idle, unknown head and disabled", () => {
  const long = pad({ max_move: 20 });
  tap_map(long, 0.5, 0.5);
  expect(jog_requests(tap_node(long, "goto.go"))).toEqual([]);
  const busy = pad({}, { snapshot: machine_snapshot({ machine_state: "Run" }) });
  tap_map(busy, 0.5, 0.5);
  expect(jog_requests(tap_node(busy, "goto.go"))).toEqual([]);
  const blind = pad({}, { snapshot: false });
  tap_map(blind, 0.5, 0.5);
  expect(jog_requests(tap_node(blind, "goto.go"))).toEqual([]);
  const off = pad({ disabled: true });
  tap_map(off, 0.5, 0.5);
  expect(jog_requests(tap_node(off, "goto.go"))).toEqual([]);
 });
 it("should clear the target without sending and run the author's go action", () => {
  const rendered = pad();
  tap_map(rendered, 0.3, 0.3);
  expect(requests(tap_node(rendered, "goto.clear"))).toEqual([]);
  expect(node_now(rendered, "goto.readout")?.text).toBe("Tap the map to choose a target");
  const authored = render_machine([example_node("xy_pad", "complete"), session_readout("pad_go_sent")]);
  tap_map(authored, 0.5, 0.5, "goto_wide.map");
  tap_node(authored, "goto_wide.go");
  expect(value_of(authored, "read_pad_go_sent")).toBe(true);
 });
 it("should draw a head marker that moves with the snapshot", () => {
  const rendered = pad();
  const before = JSON.stringify(draw_now(rendered, "goto.map"));
  const later = rendered.send_snapshot(machine_snapshot({ axes: { x: measured(10, "mm"), y: measured(10, "mm"), z: measured(0, "mm") } }));
  expect(JSON.stringify(later.frame.nodes.find(n => n.id === "goto.map")?.draw)).not.toBe(before);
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
  expect(node_now(rendered, "z_col.up")?.text).toBe("Z+10");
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
 it("should follow a shared step selector and run the author's press action", () => {
  const rendered = render_machine([{ ...example_node("z_control", "complete"), show_steps: false }, { ...example_node("step_selector", "minimal"), step_key: "z_step_shared" }, session_readout("z_col_pressed")], { state_defaults: { z_step_shared: 0.1 } });
  expect(node_now(rendered, "z_col_safe.up")?.text).toBe("Z+0.1");
  tap_node(rendered, "jog_step.step.1");
  expect(node_now(rendered, "z_col_safe.up")?.text).toBe("Z+1");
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
  const snapshot = machine_snapshot({ capabilities: { jog: true, "jog.rotary": true }, status_machine_axes: { turn: position }, configured_axis_limits: { turn: { min: 0, max: 90, max_feed_rate: 15 } } });
  const rendered = render_one({ id: "compact", kind: "axis_jog_steps", axis: "turn", label: "A", unit: "degree", feed_rate: 60 }, { snapshot });
  const button = rendered.frame.nodes.find(node => node.a11y.label === "Jog A +0.1 °");
  if (!button) throw new Error("Missing compact rotary jog step");
  expect(requests(tap_node(rendered, button.id))).toEqual([{ kind: "jog", axis: "turn", delta: 0.1, feed_rate: 15 }]);
 });
});


describe("jog_pad behavior", () => {
 const pad = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("jog_pad", "minimal"), ...extra }], options);
 it("should jog X and Y from the embedded pad and Z from the column, each at its own feed rate", () => {
  const rendered = pad({ feed_rate: 800, z_feed_rate: 90 });
  expect(jog_requests(tap_polar(rendered, "jog.pad.pad", 23, 0))).toEqual([{ kind: "jog", axis: "x", delta: 0.1, feed_rate: 800 }]);
  expect(jog_requests(tap_polar(rendered, "jog.pad.pad", 33, 270))).toEqual([{ kind: "jog", axis: "y", delta: 1, feed_rate: 800 }]);
  expect(jog_requests(tap_node(rendered, "jog.z_up_small"))).toEqual([{ kind: "jog", axis: "z", delta: 0.1, feed_rate: 90 }]);
  expect(jog_requests(tap_node(rendered, "jog.z_up_large"))).toEqual([{ kind: "jog", axis: "z", delta: 1, feed_rate: 90 }]);
  expect(jog_requests(tap_node(rendered, "jog.z_down_small"))).toEqual([{ kind: "jog", axis: "z", delta: -0.1, feed_rate: 90 }]);
  expect(jog_requests(tap_node(rendered, "jog.z_down_large"))).toEqual([{ kind: "jog", axis: "z", delta: -1, feed_rate: 90 }]);
 });
 it("should name the authored axes", () => {
  const rendered = pad({ axis_x: "a", axis_y: "b", axis_z: "c" });
  expect(jog_requests(tap_polar(rendered, "jog.pad.pad", 23, 0))[0]?.axis).toBe("a");
  expect(jog_requests(tap_polar(rendered, "jog.pad.pad", 23, 90))[0]?.axis).toBe("b");
  expect(jog_requests(tap_node(rendered, "jog.z_up_small"))[0]?.axis).toBe("c");
 });
 it("should need two presses for a large Z step and show Sure on the armed button", () => {
  const rendered = pad({ z_step_large: 20, confirm_above: 10 });
  expect(jog_requests(tap_node(rendered, "jog.z_up_large"))).toEqual([]);
  expect(node_now(rendered, "jog.z_up_large")?.text).toBe("Sure Z+20");
  expect(jog_requests(tap_node(rendered, "jog.z_down_large"))).toEqual([]);
  expect(node_now(rendered, "jog.z_up_large")?.text).toBe("Z+20");
  expect(jog_requests(tap_node(rendered, "jog.z_down_large"))).toEqual([{ kind: "jog", axis: "z", delta: -20, feed_rate: 300 }]);
 });
 it("should refuse Z down below min_z, steps above max_step, and every jog while busy or disabled", () => {
  expect(jog_requests(tap_node(pad({ min_z: 12.35 }), "jog.z_down_small"))).toEqual([]);
  expect(jog_requests(tap_node(pad({ min_z: 12.35 }), "jog.z_down_large"))).toEqual([]);
  expect(jog_requests(tap_node(pad({ min_z: 11 }), "jog.z_down_large")).length).toBe(1);
  expect(jog_requests(tap_node(pad({ z_step_large: 20, confirm_above: 100, max_step: 5 }), "jog.z_up_large"))).toEqual([]);
  expect(jog_requests(tap_node(pad({}, { snapshot: machine_snapshot({ machine_state: "Alarm" }) }), "jog.z_up_small"))).toEqual([]);
  expect(jog_requests(tap_node(pad({ disabled: true }), "jog.z_up_small"))).toEqual([]);
  expect(jog_requests(tap_node(pad({}, { snapshot: false }), "jog.z_down_small"))).toEqual([]);
 });
 it("should home Z and XY only after Sure and run the author's home action", () => {
  const rendered = pad({ axis_x: "linear", axis_y: "cross", axis_z: "lift" });
  expect(requests(tap_node(rendered, "jog.z_home"))).toEqual([]);
  expect(requests(tap_node(rendered, "jog.z_home_confirm"))).toEqual([{ kind: "home", axes: ["lift"] }]);
  tap_node(rendered, "jog.pad.hub");
  expect(requests(tap_node(rendered, "jog.pad.hub_confirm"))).toEqual([{ kind: "home", axes: ["linear", "cross"] }]);
  const authored = render_machine([example_node("jog_pad", "complete"), session_readout("jog_homed")]);
  tap_node(authored, "jog_slow.z_home");
  tap_node(authored, "jog_slow.z_home_confirm");
  expect(value_of(authored, "read_jog_homed")).toBe(true);
  const via_pad = render_machine([example_node("jog_pad", "complete"), session_readout("jog_homed")]);
  tap_node(via_pad, "jog_slow.pad.hub");
  tap_node(via_pad, "jog_slow.pad.hub_confirm");
  expect(value_of(via_pad, "read_jog_homed")).toBe(true);
 });
});

describe("jog_cluster behavior", () => {
 const cluster = (extra: Record<string, unknown> = {}, options: Options = {}) => render_machine([{ ...example_node("jog_cluster", "minimal"), ...extra }], options);
 it("should jog the four directions and Z by the current step", () => {
  const rendered = cluster({ feed_rate: 700, z_feed_rate: 80 });
  expect(jog_requests(tap_node(rendered, "cluster.x_plus"))).toEqual([{ kind: "jog", axis: "x", delta: 1, feed_rate: 700 }]);
  expect(jog_requests(tap_node(rendered, "cluster.x_minus"))).toEqual([{ kind: "jog", axis: "x", delta: -1, feed_rate: 700 }]);
  expect(jog_requests(tap_node(rendered, "cluster.y_plus"))).toEqual([{ kind: "jog", axis: "y", delta: 1, feed_rate: 700 }]);
  expect(jog_requests(tap_node(rendered, "cluster.y_minus"))).toEqual([{ kind: "jog", axis: "y", delta: -1, feed_rate: 700 }]);
  expect(jog_requests(tap_node(rendered, "cluster.z_plus"))).toEqual([{ kind: "jog", axis: "z", delta: 1, feed_rate: 80 }]);
  expect(jog_requests(tap_node(rendered, "cluster.z_minus"))).toEqual([{ kind: "jog", axis: "z", delta: -1, feed_rate: 80 }]);
 });
 it("should use the step chosen in the embedded selector and keep it in the shared key", () => {
  const rendered = render_machine([{ ...example_node("jog_cluster", "minimal"), step_key: "cluster_step_now" }, readout("cluster_step_now")], { state_defaults: { cluster_step_now: 1 } });
  tap_node(rendered, "cluster.steps.step.0");
  expect(value_of(rendered, "read_cluster_step_now")).toBe(0.1);
  expect(jog_requests(tap_node(rendered, "cluster.x_plus"))).toEqual([{ kind: "jog", axis: "x", delta: 0.1, feed_rate: 1000 }]);
 });
 it("should arm a large step on the first press, read Sure on that button and disarm when the step changes", () => {
  const rendered = cluster({ confirm_above: 5 });
  tap_node(rendered, "cluster.steps.step.2");
  expect(jog_requests(tap_node(rendered, "cluster.y_minus"))).toEqual([]);
  expect(node_now(rendered, "cluster.y_minus")?.text).toBe("Sure?");
  expect(node_now(rendered, "cluster.y_plus")?.text).toBe("Y+");
  tap_node(rendered, "cluster.steps.step.1");
  tap_node(rendered, "cluster.steps.step.2");
  expect(node_now(rendered, "cluster.y_minus")?.text).toBe("Y-");
  tap_node(rendered, "cluster.y_minus");
  expect(jog_requests(tap_node(rendered, "cluster.y_minus"))).toEqual([{ kind: "jog", axis: "y", delta: -10, feed_rate: 1000 }]);
 });
 it("should refuse Z minus below min_z, steps above max_step, and every jog while busy, offline or disabled", () => {
  expect(jog_requests(tap_node(cluster({ min_z: 12 }), "cluster.z_minus"))).toEqual([]);
  expect(jog_requests(tap_node(cluster({ min_z: 11 }), "cluster.z_minus")).length).toBe(1);
  expect(jog_requests(tap_node(cluster({ max_step: 0.5 }), "cluster.x_plus"))).toEqual([]);
  expect(jog_requests(tap_node(cluster({}, { snapshot: machine_snapshot({ machine_state: "Run" }) }), "cluster.x_plus"))).toEqual([]);
  expect(jog_requests(tap_node(cluster({}, { snapshot: machine_snapshot({ connection_state: "disconnected" }) }), "cluster.x_plus"))).toEqual([]);
  expect(jog_requests(tap_node(cluster({ disabled: true }), "cluster.x_plus"))).toEqual([]);
 });
 it("should home X and Y only after Home and Sure and run the author's actions", () => {
  const rendered = cluster({ axis_x: "linear", axis_y: "cross" });
  expect(requests(tap_node(rendered, "cluster.hub"))).toEqual([]);
  expect(requests(tap_node(rendered, "cluster.hub_confirm"))).toEqual([{ kind: "home", axes: ["linear", "cross"] }]);
  expect(node_now(rendered, "cluster.hub")).toBeDefined();
  const authored = render_machine([example_node("jog_cluster", "complete"), session_readout("cluster_pressed")]);
  tap_node(authored, "cluster_slow.x_plus");
  expect(value_of(authored, "read_cluster_pressed")).toBe(true);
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
