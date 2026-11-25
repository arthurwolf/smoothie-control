// External
import { describe, expect, it } from "bun:test";
// Ours
import type { CoreEffect, InputEvent, MachineSnapshot, NodeDefinition, RenderFrame, RenderNode, Viewport } from "@smoothie-control/contracts";
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { decode_screen } from "../index.ts";
import { Driver, frame, screen } from "./runtime_helpers.ts";
import { THEME_NAMES, VIEWPORTS, draw_of, entries, example_node, frame_problems, nodes_under, registry, registry_issues, texts_of, themes, type Node, type Rendered } from "./components_helpers.ts";

/** The 29 kinds of the machine batch part B (spindle, laser, extruder, job, status and tool widgets). alarm_banner and macro_grid are not delivered (see the gaps file). */
export const KINDS = [
 "spindle_control", "spindle_gauge", "laser_control", "laser_test_fire", "fan_control", "extruder_control", "filament_control", "probe_status", "endstop_status", "job_progress",
 "print_status", "layer_progress", "time_remaining", "machine_state_badge", "emergency_stop", "tool_selector", "work_offset_selector", "console_log", "gcode_preview",
 "toolpath_view", "light_control", "coolant_control", "io_status", "door_status", "network_status", "sd_status", "wifi_status", "power_status", "clock",
] as const;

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
  const key = (theme: string) => JSON.stringify(render_one(example_node("spindle_gauge", "complete"), { theme }).frame.nodes.map(node => [node.style, node.draw]));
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
const move = (rendered: Rendered, x: number, y: number) => track(rendered, rendered.driver.send({ kind: "input", event: pointer(rendered.driver, "pointer_move", x, y) }));
function tap_at(rendered: Rendered, x: number, y: number): CoreEffect[] { return [...down(rendered, x, y), ...up(rendered, x, y)]; }
const tap_node = (rendered: Rendered, id: string): CoreEffect[] => { const c = center_of(rendered, id); return tap_at(rendered, c.x, c.y); };
/** Touch a canvas at a fraction of its width and height. */
function tap_fraction(rendered: Rendered, id: string, u: number, v = 0.5): CoreEffect[] {
 const node = node_now(rendered, id);
 if (!node) throw new Error(`no node ${id}`);
 return tap_at(rendered, node.bounds.x + node.bounds.width * u, node.bounds.y + node.bounds.height * v);
}
const adjust = (rendered: Rendered, delta: number): CoreEffect[] => track(rendered, rendered.driver.send({ kind: "input", event: { kind: "adjust", timestamp: rendered.driver.now + 1, source: "encoder", repeat: false, delta } as InputEvent }));
const readout = (scope: "screen" | "session", key: string) => ({ id: `read_${key}`, kind: "value", bindings: { value: `${scope}.${key}` } });
const value_of = (rendered: Rendered, id: string): unknown => node_now(rendered, id)?.value;
/** A button that sets a session value, so a test can make a bound property known after the load. */
const session_setter = (key: string, value: unknown) => ({ id: `set_${key}`, kind: "button", text: `set ${key}`, events: { activate: [{ kind: "set_state", scope: "session", key, value }] } });
const all_texts = (rendered: Rendered, id: string): string[] => { const frame_now = current(rendered); return frame_now.nodes.filter(n => n.id === id || n.id.startsWith(`${id}.`)).flatMap(n => [...(n.text ? [n.text] : []), ...(n.draw ?? []).flatMap(p => p.kind === "text" ? [p.text] : [])]); };
const draw_now = (rendered: Rendered, id: string) => current(rendered).nodes.filter(n => n.id === id || n.id.startsWith(`${id}.`)).flatMap(n => n.draw ?? []);
const draw_key = (rendered: Rendered, id: string): string => JSON.stringify(draw_now(rendered, id));

describe("emergency_stop behavior", () => {
 const stop = (extra: Record<string, unknown> = {}) => render_machine([{ ...example_node("emergency_stop", "minimal"), ...extra }, readout("session", "estop_state")]);
 it("should send the stop intent and nothing else when the button is touched", () => {
  const rendered = stop();
  const sent = requests(tap_node(rendered, "estop.button"));
  expect(sent.length).toBeGreaterThan(0);
  expect(sent.every(intent => intent.kind === "stop")).toBe(true);
 });
 it("should latch after a stop, show STOPPED and offer Reset which clears the latch without sending anything", () => {
  const rendered = render_machine([{ ...example_node("emergency_stop", "complete") }, readout("session", "estop_triggered"), readout("session", "estop_reset")]);
  expect(node_now(rendered, "panel_estop.reset")).toBeUndefined();
  expect(all_texts(rendered, "panel_estop.button")).toContain("E-STOP");
  const sent = requests(tap_node(rendered, "panel_estop.button"));
  expect(sent.every(intent => intent.kind === "stop")).toBe(true);
  expect(all_texts(rendered, "panel_estop.button")).toContain("STOPPED");
  expect(value_of(rendered, "read_estop_triggered")).toBe(true);
  expect(node_now(rendered, "panel_estop.reset")).toBeDefined();
  const reset = tap_node(rendered, "panel_estop.reset");
  expect(requests(reset)).toEqual([]);
  expect(all_texts(rendered, "panel_estop.button")).toContain("E-STOP");
  expect(value_of(rendered, "read_estop_reset")).toBe(true);
 });
 it("should stop from the keyboard activate of the focused button", () => {
  const rendered = render_machine([example_node("emergency_stop", "minimal")], { initial_focus: "estop.button" });
  const effects = track(rendered, rendered.driver.send({ kind: "input", event: { kind: "activate", timestamp: rendered.driver.now + 1, source: "button", repeat: false } as InputEvent }));
  expect(requests(effects).some(intent => intent.kind === "stop")).toBe(true);
 });
 it("should draw a ring for an alarm only when alarm_aware and the machine is in Alarm", () => {
  const aware = render_machine([example_node("emergency_stop", "complete")]);
  const before = draw_key(aware, "panel_estop.button");
  aware.send_snapshot(machine_snapshot({ machine_state: "Alarm" }));
  track(aware, aware.driver.send({ kind: "machine_snapshot", snapshot: machine_snapshot({ machine_state: "Alarm" }) }));
  expect(draw_key(aware, "panel_estop.button")).not.toBe(before);
 });
});

describe("spindle_control behavior", () => {
 const set_outputs = (effects: readonly CoreEffect[]) => requests(effects).filter(intent => intent.kind === "set_output");
 it("should send nothing on Start and the speed set point only after Confirm", () => {
  const rendered = render_machine([example_node("spindle_control", "complete")]);
  expect(set_outputs(tap_node(rendered, "router_spindle.start"))).toEqual([]);
  const confirm = set_outputs(tap_node(rendered, "router_spindle.confirm"));
  expect(confirm).toEqual([{ kind: "set_output", output_id: "spindle", value: 12000, unit: "rpm" }]);
 });
 it("should send the reverse output on a reverse start and zero on both outputs at Stop", () => {
  const rendered = render_machine([example_node("spindle_control", "complete")]);
  tap_node(rendered, "router_spindle.start_reverse");
  expect(set_outputs(tap_node(rendered, "router_spindle.confirm_reverse"))).toEqual([{ kind: "set_output", output_id: "spindle_reverse", value: 12000, unit: "rpm" }]);
  expect(set_outputs(tap_node(rendered, "router_spindle.stop_both"))).toEqual([
   { kind: "set_output", output_id: "spindle", value: 0, unit: "rpm" },
   { kind: "set_output", output_id: "spindle_reverse", value: 0, unit: "rpm" },
  ]);
 });
 it("should change the set point by the step, keep it inside the limits and cancel a pending start", () => {
  const rendered = render_machine([{ ...example_node("spindle_control", "complete"), speed_key: "rpm_now" }, readout("screen", "rpm_now")]);
  tap_node(rendered, "router_spindle.plus");
  expect(value_of(rendered, "read_rpm_now")).toBe(13000);
  tap_node(rendered, "router_spindle.start");
  tap_node(rendered, "router_spindle.minus");
  expect(node_now(rendered, "router_spindle.confirm")).toBeUndefined();
  for (let i = 0; i < 40; i += 1) tap_node(rendered, "router_spindle.minus");
  expect(value_of(rendered, "read_rpm_now")).toBe(0);
 });
 it("should send zero when Stop is pressed on a one-way spindle", () => {
  const rendered = render_machine([example_node("spindle_control", "minimal")]);
  expect(set_outputs(tap_node(rendered, "spindle.stop"))).toEqual([{ kind: "set_output", output_id: "spindle", value: 0, unit: "rpm" }]);
 });
});

describe("fan_control and light_control behavior", () => {
 const set_outputs = (effects: readonly CoreEffect[]) => requests(effects).filter(intent => intent.kind === "set_output");
 it("should send the preset value and update the readout when a preset is touched", () => {
  const rendered = render_machine([example_node("fan_control", "complete")]);
  expect(set_outputs(tap_node(rendered, "part_fan.preset.1"))).toEqual([{ kind: "set_output", output_id: "fan", value: 50, unit: "percent" }]);
  expect(all_texts(rendered, "part_fan.readout")).toContain("50%");
 });
 it("should show the drag live but send the speed only when the slider is released", () => {
  const rendered = render_machine([{ ...example_node("fan_control", "minimal") }]);
  const node = node_now(rendered, "fan.slider") as RenderNode;
  const x = (u: number) => node.bounds.x + node.bounds.width * u, y = node.bounds.y + node.bounds.height / 2;
  expect(set_outputs(down(rendered, x(0.5), y))).toEqual([]);
  expect(set_outputs(move(rendered, x(1), y))).toEqual([]);
  expect(set_outputs(up(rendered, x(1), y)).length).toBe(1);
  expect((set_outputs(up(rendered, x(1), y)))).toEqual([]);
 });
 it("should step the speed from the encoder and clamp it", () => {
  const rendered = render_machine([example_node("fan_control", "complete")], { initial_focus: "part_fan.slider" });
  expect(set_outputs(adjust(rendered, 2))).toEqual([{ kind: "set_output", output_id: "fan", value: 50, unit: "percent" }]);
  expect(set_outputs(adjust(rendered, 100))).toEqual([{ kind: "set_output", output_id: "fan", value: 100, unit: "percent" }]);
 });
 it("should draw the measured speed marker only when actual is known", () => {
  const rendered = render_machine([example_node("fan_control", "complete")], { snapshot: false });
  const without = draw_key(rendered, "part_fan.slider");
  const withit = render_machine([example_node("fan_control", "complete")], { snapshot: machine_snapshot({ outputs: { fan: measurement(80, "percent") } as never }) });
  expect(draw_key(withit, "part_fan.slider")).not.toBe(without);
 });
 it("should switch the light on at the remembered level and off at zero", () => {
  const rendered = render_machine([{ ...example_node("light_control", "complete"), bindings: {} }], { snapshot: false });
  expect(set_outputs(tap_node(rendered, "chamber_light.switch_off"))).toEqual([{ kind: "set_output", output_id: "chamber_light", value: 60, unit: "percent" }]);
  expect(node_now(rendered, "chamber_light.switch_on")).toBeDefined();
  expect(set_outputs(tap_node(rendered, "chamber_light.switch_on"))).toEqual([{ kind: "set_output", output_id: "chamber_light", value: 0, unit: "percent" }]);
 });
 it("should follow the measured output over the local on flag when actual is bound", () => {
  const rendered = render_machine([example_node("light_control", "complete")], { snapshot: machine_snapshot({ outputs: { chamber_light: measurement(40, "percent") } as never }) });
  expect(node_now(rendered, "chamber_light.switch_on")).toBeDefined();
  expect(node_now(rendered, "chamber_light.switch_off")).toBeUndefined();
  tap_node(rendered, "chamber_light.switch_on");
  expect(node_now(rendered, "chamber_light.switch_on")).toBeDefined();
 });
});

describe("laser behavior", () => {
 const set_outputs = (effects: readonly CoreEffect[]) => requests(effects).filter(intent => intent.kind === "set_output");
 it("should keep the test fire locked until armed with a closed interlock", () => {
  const rendered = render_machine([example_node("laser_test_fire", "complete"), session_setter("door_closed", true)], { snapshot: false });
  // not armed, interlock open: the press sends only an explicit zero
  expect(set_outputs(down(rendered, ...Object.values(center_of(rendered, "bench_test_fire.pad")) as [number, number]))).toEqual([{ kind: "set_output", output_id: "laser", value: 0, unit: "percent" }]);
  up(rendered, 0, 0);
  tap_node(rendered, "bench_test_fire.arm");
  const armed_open = set_outputs(down(rendered, ...Object.values(center_of(rendered, "bench_test_fire.pad")) as [number, number]));
  expect(armed_open).toEqual([{ kind: "set_output", output_id: "laser", value: 0, unit: "percent" }]);
  up(rendered, 0, 0);
  tap_node(rendered, "set_door_closed");
  const c = center_of(rendered, "bench_test_fire.pad");
  expect(set_outputs(down(rendered, c.x, c.y))).toEqual([{ kind: "set_output", output_id: "laser", value: 2, unit: "percent" }]);
  expect(all_texts(rendered, "bench_test_fire.pad")).toContain("FIRING");
  expect(set_outputs(up(rendered, c.x, c.y))).toEqual([{ kind: "set_output", output_id: "laser", value: 0, unit: "percent" }]);
 });
 it("should never exceed max_power and should cut the beam when the touch is cancelled", () => {
  const rendered = render_machine([{ ...example_node("laser_test_fire", "complete"), initial: 50, bindings: { interlock_ok: "true" } }], { snapshot: false });
  tap_node(rendered, "bench_test_fire.arm");
  const c = center_of(rendered, "bench_test_fire.pad");
  expect(set_outputs(down(rendered, c.x, c.y))).toEqual([{ kind: "set_output", output_id: "laser", value: 8, unit: "percent" }]);
  const cancelled = track(rendered, rendered.driver.send({ kind: "input", event: { kind: "pointer_cancel", timestamp: rendered.driver.now + 1, source: "pointer", repeat: false, id: 1, x: c.x, y: c.y } as InputEvent }));
  expect(set_outputs(cancelled)).toEqual([{ kind: "set_output", output_id: "laser", value: 0, unit: "percent" }]);
 });
 it("should cut the beam by a timer after max_pulse_ms of one touch and spend the arming", () => {
  const rendered = render_machine([{ ...example_node("laser_test_fire", "minimal"), max_pulse_ms: 2000, bindings: { interlock_ok: "true" } }], { snapshot: false });
  tap_node(rendered, "test_fire.arm");
  const c = center_of(rendered, "test_fire.pad");
  expect(set_outputs(down(rendered, c.x, c.y))).toHaveLength(1);
  rendered.driver.now += 1500;
  expect(set_outputs(track(rendered, rendered.driver.send({ kind: "tick" })))).toEqual([]);
  expect(all_texts(rendered, "test_fire.pad")).toContain("FIRING");
  rendered.driver.now += 800;
  expect(set_outputs(track(rendered, rendered.driver.send({ kind: "tick" })))).toEqual([{ kind: "set_output", output_id: "laser", value: 0, unit: "percent" }]);
  expect(all_texts(rendered, "test_fire.pad")).toContain("ARM FIRST");
  up(rendered, c.x, c.y);
  const again = { ...example_node("laser_test_fire", "minimal"), max_pulse_ms: 2000, bindings: { interlock_ok: "true" } } as Node;
  const quick = render_machine([again], { snapshot: false });
  tap_node(quick, "test_fire.arm");
  down(quick, c.x, c.y);
  up(quick, c.x, c.y);
  quick.driver.now += 5000;
  expect(set_outputs(track(quick, quick.driver.send({ kind: "tick" })))).toEqual([]);
 });
 it("should require rearming after a fire when rearm is on", () => {
  const rendered = render_machine([{ ...example_node("laser_test_fire", "minimal"), bindings: { interlock_ok: "true" } }], { snapshot: false });
  tap_node(rendered, "test_fire.arm");
  const c = center_of(rendered, "test_fire.pad");
  down(rendered, c.x, c.y);
  up(rendered, c.x, c.y);
  expect(all_texts(rendered, "test_fire.pad")).toContain("ARM FIRST");
 });
 it("should not send a beam command from the power slider of laser_control, and frame and air only run the author's actions", () => {
  const rendered = render_machine([example_node("laser_control", "complete"), readout("session", "air_toggled"), readout("session", "frame_asked")], { snapshot: false });
  expect(requests(tap_fraction(rendered, "engraver.slider", 0.9))).toEqual([]);
  expect(requests(tap_node(rendered, "engraver.air"))).toEqual([]);
  expect(value_of(rendered, "read_air_toggled")).toBe(true);
  expect(requests(tap_node(rendered, "engraver.frame"))).toEqual([]);
  expect(value_of(rendered, "read_frame_asked")).toBe(true);
  expect(all_texts(rendered, "engraver.power_text").join(" ")).toMatch(/%/u);
 });
});

describe("extruder_control behavior", () => {
 const jogs = (effects: readonly CoreEffect[]) => requests(effects).filter(intent => intent.kind === "jog");
 it("should send nothing while no temperature is bound or the hotend is cold", () => {
  const rendered = render_machine([example_node("extruder_control", "minimal")], { snapshot: false });
  expect(jogs(tap_node(rendered, "extruder.extrude"))).toEqual([]);
  const cold = render_machine([{ ...example_node("extruder_control", "complete"), bindings: { temperature: "machine.temperatures.T.value ?? 0" } }], { snapshot: machine_snapshot({ temperatures: { T: measurement(40, "celsius") } as never }) });
  expect(jogs(tap_node(cold, "hotend_extruder.extrude"))).toEqual([]);
  expect(all_texts(cold, "hotend_extruder.hint").join(" ")).not.toBe("");
 });
 it("should extrude and retract by the chosen distance at the authored feed when hot enough", () => {
  const rendered = render_machine([example_node("extruder_control", "complete")]);
  expect(jogs(tap_node(rendered, "hotend_extruder.extrude"))).toEqual([{ kind: "jog", axis: "E", delta: 1, feed_rate: 120 }]);
  expect(jogs(tap_node(rendered, "hotend_extruder.retract"))).toEqual([{ kind: "jog", axis: "E", delta: -1, feed_rate: 120 }]);
  tap_node(rendered, "hotend_extruder.distance.2");
  expect(jogs(tap_node(rendered, "hotend_extruder.extrude"))).toEqual([{ kind: "jog", axis: "E", delta: 20, feed_rate: 120 }]);
 });
});

describe("coolant_control behavior", () => {
 const set_outputs = (effects: readonly CoreEffect[]) => requests(effects).filter(intent => intent.kind === "set_output");
 it("should turn flood and mist on and off with their own outputs and switch everything off together", () => {
  const rendered = render_machine([{ ...example_node("coolant_control", "complete"), bindings: {} }], { snapshot: false });
  const buttons = () => nodes_under({ ...rendered, frame: current(rendered) } as Rendered, "mill_coolant").filter(n => n.kind === "button").map(n => n.id);
  expect(buttons().length).toBeGreaterThanOrEqual(3);
  const sent: Intent[] = [];
  for (const id of [...buttons()]) sent.push(...set_outputs(tap_node(rendered, id)));
  const outputs = new Set(sent.map(intent => intent.output_id));
  expect(outputs.has("coolant_flood")).toBe(true);
  expect(outputs.has("coolant_mist")).toBe(true);
  expect(sent.every(intent => intent.value === 0 || intent.value === 1)).toBe(true);
 });
});

describe("filament, tool and offset console commands", () => {
 const commands = (effects: readonly CoreEffect[]) => requests(effects).filter(intent => intent.kind === "console_command");
 it("should send a filament command only after its confirm step", () => {
  const rendered = render_machine([example_node("filament_control", "complete")], { snapshot: false });
  const first = nodes_under(rendered, "spool_one").filter(n => n.kind === "button").map(n => n.id);
  const load = first.find(id => /load/.test(id) && !/unload|confirm/.test(id)) as string;
  expect(commands(tap_node(rendered, load))).toEqual([]);
  const confirm = nodes_under({ ...rendered, frame: current(rendered) } as Rendered, "spool_one").filter(n => n.kind === "button").map(n => n.id).find(id => /confirm_load/.test(id)) as string;
  expect(commands(tap_node(rendered, confirm))).toEqual([{ kind: "console_command", text: "M701" }]);
 });
 it("should confirm a tool change before sending the item's line and drop the choice with Cancel", () => {
  const rendered = render_machine([example_node("tool_selector", "complete")], { snapshot: false });
  expect(commands(tap_node(rendered, "head.tool.1"))).toEqual([]);
  expect(node_now(rendered, "head.change.1")).toBeDefined();
  expect(commands(tap_node(rendered, "head.change.1"))).toEqual([{ kind: "console_command", text: "T1" }]);
  expect(node_now(rendered, "head.change.1")).toBeUndefined();
  tap_node(rendered, "head.tool.2");
  tap_node(rendered, "head.cancel");
  expect(node_now(rendered, "head.change.2")).toBeUndefined();
 });
 it("should send a tool change request for the item's number in mode number", () => {
  const items = [{ key: "t0", text: "Left", value: 0 }, { key: "t1", text: "Right", value: 1 }];
  const rendered = render_machine([{ ...example_node("tool_selector", "complete"), mode: "number", items }], { snapshot: false });
  expect(requests(tap_node(rendered, "head.tool.1"))).toEqual([]);
  expect(requests(tap_node(rendered, "head.change.1"))).toEqual([{ kind: "set_tool", tool: 1 }]);
 });
 it("should not let a disabled tool be chosen", () => {
  const rendered = render_machine([example_node("tool_selector", "complete")], { snapshot: false });
  tap_node(rendered, "head.tool.3");
  expect(node_now(rendered, "head.change.3")).toBeUndefined();
 });
 it("should send a work offset request for the item's number in mode number", () => {
  const items = [{ key: "a", text: "Vise", value: 1 }, { key: "b", text: "Plate", value: 2 }];
  const rendered = render_machine([{ ...example_node("work_offset_selector", "complete"), bindings: {}, mode: "number", items }], { snapshot: false });
  expect(requests(tap_node(rendered, "wcs.offset.1"))).toEqual([{ kind: "set_work_offset", index: 2 }]);
 });
 it("should send the work offset line with one tap and mark the request", () => {
  const rendered = render_machine([{ ...example_node("work_offset_selector", "complete"), bindings: {} }], { snapshot: false });
  expect(commands(tap_node(rendered, "wcs.offset.1"))).toEqual([{ kind: "console_command", text: "G55" }]);
  expect(nodes_under({ ...rendered, frame: current(rendered) } as Rendered, "wcs").filter(n => n.id.startsWith("wcs.marker.")).map(n => n.id)).toEqual(["wcs.marker.1"]);
 });
});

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

describe("gcode_preview and toolpath_view behavior", () => {
 it("should zoom and fit the preview, changing only the drawing", () => {
  const rendered = render_machine([example_node("gcode_preview", "complete")], { snapshot: false });
  const base = draw_key(rendered, "job_view.view");
  tap_node(rendered, "job_view.zoom_in");
  const zoomed = draw_key(rendered, "job_view.view");
  expect(zoomed).not.toBe(base);
  tap_node(rendered, "job_view.fit");
  expect(draw_key(rendered, "job_view.view")).toBe(base);
 });
 it("should pan the preview by dragging and zoom it from the encoder", () => {
  const rendered = render_machine([example_node("gcode_preview", "complete")], { snapshot: false, initial_focus: "job_view.view" });
  const base = draw_key(rendered, "job_view.view");
  const node = node_now(rendered, "job_view.view") as RenderNode;
  const x = node.bounds.x + 40, y = node.bounds.y + 40;
  down(rendered, x, y);
  move(rendered, x + 20, y + 10);
  up(rendered, x + 20, y + 10);
  expect(draw_key(rendered, "job_view.view")).not.toBe(base);
  const panned = draw_key(rendered, "job_view.view");
  adjust(rendered, 2);
  expect(draw_key(rendered, "job_view.view")).not.toBe(panned);
 });
 it("should show the layer line only when a layer is known", () => {
  expect(all_texts(render_machine([example_node("gcode_preview", "complete")], { snapshot: false }), "job_view")).toContain("Layer 12 / 140");
  expect(all_texts(render_machine([example_node("gcode_preview", "minimal")], { snapshot: false }), "preview").some(text => text.startsWith("Layer"))).toBe(false);
 });
 it("should draw the tool dot only when both coordinates are known", () => {
  const dots = (node: Record<string, unknown>) => draw_now(render_machine([node], { snapshot: false }), "job_view.view").length;
  const base = example_node("gcode_preview", "complete") as Record<string, unknown>;
  const unknown_tool = { ...base, bindings: { ...(base.bindings as Record<string, string>), tool_y: "session.never_set" } };
  expect(dots(unknown_tool)).toBeLessThan(dots(base));
 });
 it("should switch the toolpath view with the tabs and mark the shown one", () => {
  const rendered = render_machine([example_node("toolpath_view", "complete")], { snapshot: false });
  const top = draw_key(rendered, "pocket.view");
  tap_node(rendered, "pocket.tab.1");
  const front = draw_key(rendered, "pocket.view");
  expect(front).not.toBe(top);
  expect(nodes_under({ ...rendered, frame: current(rendered) } as Rendered, "pocket").filter(n => n.id.startsWith("pocket.marker.")).map(n => n.id)).toEqual(["pocket.marker.1"]);
  tap_node(rendered, "pocket.tab.2");
  expect(draw_key(rendered, "pocket.view")).not.toBe(front);
 });
});

describe("bound status widgets", () => {
 const text_now = (rendered: Rendered, id: string): string => all_texts(rendered, id).join(" | ");
 it("should show the machine state words and follow the snapshot", () => {
  const rendered = render_machine([example_node("machine_state_badge", "minimal")], { snapshot: machine_snapshot({ machine_state: "Idle" }) });
  const idle = text_now(rendered, "state");
  track(rendered, rendered.driver.send({ kind: "machine_snapshot", snapshot: machine_snapshot({ machine_state: "Alarm" }) }));
  const alarm = text_now(rendered, "state");
  expect(alarm).not.toBe(idle);
  expect(alarm.toLowerCase()).toContain("alarm");
 });
 it("should draw the job progress bar from the machine snapshot job progress", () => {
  const rendered = render_machine([{ ...example_node("job_progress", "minimal"), total_bytes: 1000 }], { snapshot: machine_snapshot({ job: { state: "running", path: "gcode/a.gcode", progress: measurement(250, "bytes") } as never }) });
  const quarter = draw_key(rendered, "job") + JSON.stringify(nodes_under(rendered, "job").map(n => n.bounds));
  track(rendered, rendered.driver.send({ kind: "machine_snapshot", snapshot: machine_snapshot({ job: { state: "running", path: "gcode/a.gcode", progress: measurement(750, "bytes") } as never }) }));
  const later = draw_key(rendered, "job") + JSON.stringify(current(rendered).nodes.filter(n => n.id === "job" || n.id.startsWith("job.")).map(n => n.bounds));
  expect(later).not.toBe(quarter);
 });
 it("should show the endstop states from the snapshot and a bound override", () => {
  const rendered = render_machine([example_node("endstop_status", "minimal")], { snapshot: machine_snapshot({ endstops: { X_min: "triggered", Y_min: "open", Z_min: "open" } as never }) });
  const before = draw_key(rendered, "endstops") + texts_of(rendered, "endstops").join();
  track(rendered, rendered.driver.send({ kind: "machine_snapshot", snapshot: machine_snapshot() }));
  expect(draw_key(rendered, "endstops") + all_texts(rendered, "endstops").join()).not.toBe(before);
 });
 it("should keep a bound x_min visible even while the other machine endstops are missing", () => {
  const rendered = render_machine([example_node("endstop_status", "complete"), session_setter("x_limit", "triggered")], { snapshot: false });
  const before = draw_key(rendered, "limits") + all_texts(rendered, "limits").join();
  tap_node(rendered, "set_x_limit");
  expect(draw_key(rendered, "limits") + all_texts(rendered, "limits").join()).not.toBe(before);
 });
 it("should show formatted time, layer and file texts of the print widgets", () => {
  const rendered = render_machine([example_node("print_status", "complete"), example_node("time_remaining", "complete"), example_node("layer_progress", "complete")], { snapshot: false });
  expect(text_now(rendered, "benchy")).toContain("Benchy");
  expect(text_now(rendered, "job_left")).toMatch(/1\s*h|1:05|65|1 h/u);
  expect(text_now(rendered, "print_layer")).toContain("12");
 });
 it("should change the lamp widgets with their bound values", () => {
  const rendered = render_machine([example_node("door_status", "complete"), session_setter("door", "open")], { snapshot: false });
  const closed = draw_key(rendered, "lid") + all_texts(rendered, "lid").join();
  tap_node(rendered, "set_door");
  expect(draw_key(rendered, "lid") + all_texts(rendered, "lid").join()).not.toBe(closed);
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
 it("should take the job, probe, door, card, power and network readings from the machine snapshot when nothing is bound", () => {
  const snapshot = machine_snapshot({
   job: { state: "running", path: "gcode/a.gcode", percent: measurement(42, "percent"), layer: measurement(12, "layer"), layer_count: measurement(140, "layer"), remaining_s: measurement(3909, "s"), elapsed_s: measurement(1800, "s") } as never,
   probe: "triggered", door: "open", sd_present: false, power: { state: "on", voltage: measurement(23.4, "volt"), current: measurement(1.5, "amp") }, network: { connected: true, ssid: "shopnet", rssi: measurement(-58, "dbm") },
  } as never);
  const ids = ["job_progress", "layer_progress", "time_remaining", "probe_status", "door_status", "sd_status", "power_status", "wifi_status"];
  const nodes = ids.map(kind => ({ id: `m_${kind}`, kind, ...(kind === "wifi_status" ? { label: "WiFi" } : {}), ...(kind === "layer_progress" || kind === "time_remaining" ? {} : {}) }));
  const rendered = render_machine(nodes as never, { snapshot });
  const text = (kind: string) => all_texts(rendered, `m_${kind}`).join(" ");
  expect(text("job_progress")).toContain("42%");
  expect(text("layer_progress")).toContain("12 / 140");
  expect(text("time_remaining")).toContain("1:05:09");
  expect(text("probe_status")).toContain("Triggered");
  expect(text("door_status")).toContain("Open");
  expect(text("sd_status")).toContain("Missing");
  expect(text("power_status")).toContain("23.4 V");
  expect(text("wifi_status")).toContain("shopnet");
 });
 it("should show the bound clock and wifi values", () => {
  const rendered = render_machine([example_node("clock", "complete"), example_node("wifi_status", "complete")], { snapshot: false });
  expect(all_texts(rendered, "wall_clock").join(" ")).toContain("14:35");
  expect(all_texts(rendered, "shop_wifi").join(" ")).toContain("workshop");
 });
 it("should show the io labels and the gauge value", () => {
  const rendered = render_machine([example_node("io_status", "complete"), example_node("spindle_gauge", "complete")], { snapshot: false });
  expect(all_texts(rendered, "shop_io").join(" ")).toContain("Vacuum");
  expect(all_texts(rendered, "router_tach").length).toBeGreaterThan(0);
 });
});

describe("variants and tones", () => {
 it("should restyle a variant of the interactive kinds", () => {
  for (const kind of ["spindle_control", "tool_selector", "work_offset_selector", "extruder_control"]) {
   const entry = entries.get(kind) as unknown as { variants?: Record<string, unknown> };
   const names = Object.keys(entry.variants ?? {});
   if (names.length < 2) continue;
   const style = (variant: string) => JSON.stringify(render_one({ ...example_node(kind, "minimal"), variant }, { snapshot: false }).frame.nodes.map(n => n.style));
   expect(style(names[0] as string)).not.toBe(style(names[1] as string));
  }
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
