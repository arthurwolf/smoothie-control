// External
import { describe, expect, it } from "bun:test";
// Ours
import type { CoreEffect, InputEvent, MachineSnapshot, NodeDefinition, RenderFrame, RenderNode, Viewport } from "@smoothie-control/contracts";
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { decode_screen } from "../index.ts";
import { Driver, frame, screen } from "./runtime_helpers.ts";
import { THEME_NAMES, VIEWPORTS, entries, example_node, frame_problems, registry, registry_issues, texts_of, themes, type Node, type Rendered } from "./components_helpers.ts";

/** The two kinds of the machine batch part C: the banner for machine alarms and the paged grid of user macro buttons. */
export const KINDS = ["alarm_banner", "macro_grid"] as const;

const measurement = (value: number, unit: string) => ({ value, unit, observed_at: 1000, validity: "known" as const });
/** Synthetic test fixture of a connected machine; never product data. */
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
const ALARM = (): MachineSnapshot => machine_snapshot({ machine_state: "Alarm", alarms: [{ code: "ALARM:1", message: "Hard limit" }] });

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

function machine_matrix_problems(node: Node, snapshot: MachineSnapshot): string[] {
 const out: string[] = [];
 for (const theme of THEME_NAMES) for (const viewport of Object.keys(VIEWPORTS)) {
  try {
   const rendered = render_one(structuredClone(node), { theme, viewport, snapshot });
   for (const problem of frame_problems(rendered, { expect_text: true })) out.push(`[${theme}/${viewport}] ${problem}`);
  } catch (error) { out.push(`[${theme}/${viewport}] ${error instanceof Error ? error.message : String(error)}`); }
 }
 return out;
}

describe("machine batch C registry", () => {
 it("should have both kinds registered without issues", () => {
  expect(KINDS.filter(kind => !entries.has(kind))).toEqual([]);
  expect(registry_issues.filter(issue => (KINDS as readonly string[]).includes(issue.kind ?? "")).map(issue => `${issue.kind} ${issue.code} ${issue.path} ${issue.message}`)).toEqual([]);
 });
 it("should declare machine actuation with a safety note, in the machine category", () => {
  for (const kind of KINDS) {
   const entry = entries.get(kind) as unknown as Record<string, unknown>;
   expect(entry.category).toBe("machine");
   expect(entry.actuates).toBe(true);
   expect(String(entry.safety ?? "").length).toBeGreaterThan(40);
  }
 });
});

/** Ids of the nodes an encoder or keyboard can reach: every enabled canvas and button is a focus stop, so decorative canvases must be disabled. */
const focus_stops = (rendered: Rendered): string[] => current(rendered).nodes.filter(node => (node.kind === "canvas" || node.kind === "button") && node.interaction.enabled && node.bounds.width > 0.5 && node.bounds.height > 0.5).map(node => node.id);

describe("machine batch C focus order", () => {
 it("should make only the buttons of the banner focus stops, not its decoration", () => {
  const rendered = render_machine([example_node("alarm_banner", "minimal")], { snapshot: ALARM() });
  expect(focus_stops(rendered)).toEqual(["alarm.clear", "alarm.toggle"]);
 });
 it("should make only the touch layers and page buttons of the grid focus stops, not the tile drawings", () => {
  const rendered = render_machine([{ id: "g", kind: "macro_grid", columns: "two", rows: "one", items: [{ key: "a", text: "A", value: "G28" }, { key: "b", text: "B", value: "G30", confirm: true }, { key: "c", text: "C" }] }]);
  expect(focus_stops(rendered)).toEqual(["g.tap_console.0", "g.tap_arm.1", "g.next"]);
 });
});

describe("machine batch C matrix", () => {
 for (const kind of KINDS) for (const which of ["minimal", "complete"] as const) {
  it(`should render ${kind} ${which} at four themes and three viewports without problems`, () => {
   expect(machine_matrix_problems(example_node(kind, which), ALARM())).toEqual([]);
  });
 }
 it("should render the macro grid example with every size and variant at the narrow and the round panel", () => {
  const out: string[] = [];
  for (const size of ["small", "medium", "large"]) for (const variant of ["filled", "outlined"]) for (const columns of ["two", "four"]) for (const viewport of ["rect", "round"]) {
   const node = { ...example_node("macro_grid", "complete"), size, variant, columns } as Node;
   for (const problem of frame_problems(render_one(node, { viewport }), { expect_text: true })) out.push(`[${size}/${variant}/${columns}/${viewport}] ${problem}`);
  }
  expect(out).toEqual([]);
 });
 it("should render every alarm severity and variant at both panel shapes", () => {
  const out: string[] = [];
  for (const severity of ["alarm", "error", "limit", "warning", "info"]) for (const variant of ["filled", "outlined"]) for (const viewport of ["rect", "round"]) {
   const node = { ...example_node("alarm_banner", "complete"), severity, variant, size: "medium", always_visible: false, bindings: { active: "true", message: "'Door open'", code: "'E102'" } } as Node;
   for (const problem of frame_problems(render_one(node, { viewport }), { expect_text: true })) out.push(`[${severity}/${variant}/${viewport}] ${problem}`);
  }
  expect(out).toEqual([]);
 });
 it("should look different in the light and the cyberpunk theme for every kind", () => {
  const key = (kind: string, theme: string) => JSON.stringify(render_one(example_node(kind, "complete"), { theme, snapshot: ALARM() }).frame.nodes.map(node => [node.style, node.draw]));
  expect(KINDS.filter(kind => key(kind, "light") === key(kind, "cyberpunk-dark"))).toEqual([]);
  expect(KINDS.filter(kind => key(kind, "material-dark") === key(kind, "blueprint-dark"))).toEqual([]);
 });
});

// ---- behavior helpers ----------------------------------------------------------------------------------------------------
type Intent = Record<string, unknown>;
const pointer = (driver: Driver, kind: "pointer_down" | "pointer_move" | "pointer_up", x: number, y: number): InputEvent => ({ kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x, y }) as InputEvent;
const requests = (effects: readonly CoreEffect[]): Intent[] => effects.flatMap(effect => effect.kind === "machine_request" ? [effect.intent as unknown as Intent] : []);
const plugin_requests = (effects: readonly CoreEffect[]): unknown[] => effects.flatMap(effect => effect.kind === "plugin_request" ? [effect.request] : []);
const newest = new WeakMap<Driver, RenderFrame>();
const track = (rendered: Rendered, effects: readonly CoreEffect[]): CoreEffect[] => {
 const renders = effects.filter(effect => effect.kind === "render");
 const last = renders[renders.length - 1];
 if (last && last.kind === "render") newest.set(rendered.driver, last.frame);
 return [...effects];
};
const current = (rendered: Rendered): RenderFrame => newest.get(rendered.driver) ?? rendered.frame;
const node_now = (rendered: Rendered, id: string): RenderNode | undefined => current(rendered).nodes.find(node => node.id === id);
/** Whether the node is in the frame with a visible size (hidden nodes take no space). */
const shown = (rendered: Rendered, id: string): boolean => { const node = node_now(rendered, id); return node !== undefined && node.bounds.width > 0.5 && node.bounds.height > 0.5; };
const center_of = (rendered: Rendered, id: string): { x: number; y: number } => {
 const node = node_now(rendered, id);
 if (!node) throw new Error(`no node ${id}`);
 return { x: node.bounds.x + node.bounds.width / 2, y: node.bounds.y + node.bounds.height / 2 };
};
const down = (rendered: Rendered, x: number, y: number) => track(rendered, rendered.driver.send({ kind: "input", event: pointer(rendered.driver, "pointer_down", x, y) }));
const up = (rendered: Rendered, x: number, y: number) => track(rendered, rendered.driver.send({ kind: "input", event: pointer(rendered.driver, "pointer_up", x, y) }));
const tap_node = (rendered: Rendered, id: string): CoreEffect[] => { const c = center_of(rendered, id); return [...down(rendered, c.x, c.y), ...up(rendered, c.x, c.y)]; };
/** The button or encoder press that activates the focused node. */
const activate_focused = (rendered: Rendered): CoreEffect[] => track(rendered, rendered.driver.send({ kind: "input", event: { kind: "activate", timestamp: rendered.driver.now + 1, source: "button", repeat: false } as InputEvent }));
const value_of = (rendered: Rendered, id: string): unknown => node_now(rendered, id)?.value;
const readout = (scope: "screen" | "session", key: string) => ({ id: `read_${key}`, kind: "value", bindings: { value: `${scope}.${key}` } });
const text_of = (rendered: Rendered, id: string): string[] => { const frame_now = current(rendered); return frame_now.nodes.filter(n => n.id === id || n.id.startsWith(`${id}.`)).flatMap(n => [...(n.text ? [n.text] : []), ...(n.draw ?? []).flatMap(p => p.kind === "text" ? [p.text] : [])]); };
const draw_key = (rendered: Rendered, id: string): string => JSON.stringify(current(rendered).nodes.filter(n => n.id === id || n.id.startsWith(`${id}.`)).flatMap(n => n.draw ?? []));
/** A button that sets a session value, so a test can make a bound property known after the load. */
const session_setter = (key: string, value: unknown) => ({ id: `set_${key}`, kind: "button", text: `set ${key}`, events: { activate: [{ kind: "set_state", scope: "session", key, value }] } });

// ---- alarm_banner ------------------------------------------------------------------------------------------------------------
describe("alarm_banner behavior", () => {
 const banner = (extra: Record<string, unknown> = {}) => ({ ...example_node("alarm_banner", "minimal"), ...extra });

 it("should stay out of the layout while the machine is fine and appear when it reports an alarm", () => {
  const rendered = render_machine([banner()], { snapshot: machine_snapshot() });
  expect(shown(rendered, "alarm.message")).toBe(false);
  expect(shown(rendered, "alarm.clear")).toBe(false);
  const raised = rendered.send_snapshot(ALARM());
  track(rendered, raised.effects);
  expect(shown(rendered, "alarm.message")).toBe(true);
  expect(text_of(rendered, "alarm.title")).toEqual(["ALARM"]);
  expect(text_of(rendered, "alarm.message")).toEqual(["Hard limit"]);
  expect(text_of(rendered, "alarm.code")).toEqual(["ALARM:1"]);
  track(rendered, rendered.send_snapshot(machine_snapshot()).effects);
  expect(shown(rendered, "alarm.message")).toBe(false);
 });
 it("should stay hidden and show no unknown value before the first machine snapshot arrives", () => {
  for (const which of ["minimal", "complete"] as const) {
   const node = structuredClone(example_node("alarm_banner", which)) as Node;
   if (which === "complete") (node as { bindings: unknown }).bindings = {};
   for (const viewport of Object.keys(VIEWPORTS)) {
    const rendered = render_one(node, { viewport, snapshot: false });
    expect(frame_problems(rendered, { expect_text: false })).toEqual([]);
    expect(shown(rendered, `${node.id}.clear`)).toBe(false);
    expect(shown(rendered, `${node.id}.message`)).toBe(false);
   }
  }
 });
 it("should show on the Alarm state alone and say so when there are no alarm entries", () => {
  const rendered = render_machine([banner()], { snapshot: machine_snapshot({ machine_state: "Alarm" }) });
  expect(text_of(rendered, "alarm.message")).toEqual(["Machine is in alarm"]);
 });
 it("should show on an alarm entry even when the state word is something else", () => {
  const rendered = render_machine([banner()], { snapshot: machine_snapshot({ machine_state: "Hold", alarms: [{ code: "X", message: "y" }, { code: "Z", message: "w" }] }) });
  expect(text_of(rendered, "alarm.message")).toEqual(["y"]);
  const empty_text = render_machine([banner()], { snapshot: machine_snapshot({ machine_state: "Hold", alarms: [{ code: "X", message: "" }, { code: "Z", message: "w" }] }) });
  expect(text_of(empty_text, "alarm.message")).toEqual(["2 active alarm(s)"]);
 });
 it("should follow a bound active flag over the machine state", () => {
  const rendered = render_machine([banner({ bindings: { active: "session.latched" } }), session_setter("latched", true)], { snapshot: ALARM() });
  track(rendered, rendered.send_snapshot(machine_snapshot()).effects);
  expect(shown(rendered, "alarm.message")).toBe(false);
  tap_node(rendered, "set_latched");
  expect(shown(rendered, "alarm.message")).toBe(true);
 });
 it("should show the quiet line instead of disappearing when always_visible is on", () => {
  const rendered = render_machine([banner({ always_visible: true })], { snapshot: machine_snapshot() });
  expect(text_of(rendered, "alarm.quiet")).toEqual(["No active alarms"]);
  expect(shown(rendered, "alarm.message")).toBe(false);
  track(rendered, rendered.send_snapshot(ALARM()).effects);
  expect(shown(rendered, "alarm.quiet")).toBe(false);
  expect(shown(rendered, "alarm.message")).toBe(true);
 });
 it("should show bound title, code and message", () => {
  const rendered = render_machine([banner({ bindings: { active: "true", title: "session.t", code: "session.c", message: "session.m" } }), session_setter("t", "PROBE FAIL"), session_setter("c", "E7"), session_setter("m", "Probe did not trigger")], { snapshot: machine_snapshot() });
  for (const key of ["t", "c", "m"]) tap_node(rendered, `set_${key}`);
  expect(text_of(rendered, "alarm.title")).toEqual(["PROBE FAIL"]);
  expect(text_of(rendered, "alarm.code")).toEqual(["E7"]);
  expect(text_of(rendered, "alarm.message")).toEqual(["Probe did not trigger"]);
 });
 it("should use a literal title word per severity", () => {
  const words: Record<string, string> = { alarm: "ALARM", error: "ERROR", limit: "LIMIT", warning: "WARNING", info: "INFO" };
  for (const [severity, word] of Object.entries(words)) {
   const rendered = render_machine([banner({ severity })], { snapshot: ALARM() });
   expect(text_of(rendered, "alarm.title")).toEqual([word]);
  }
 });
 it("should change the drawing with a bound severity and fall back to alarm for an unknown word", () => {
  const set_sev = (id: string, value: string) => ({ ...session_setter("sev", value), id });
  const rendered = render_machine([banner({ bindings: { severity: "session.sev" } }), set_sev("set_info", "info"), set_sev("set_odd", "nonsense"), set_sev("set_lim", "limit")], { snapshot: ALARM() });
  const base_back = draw_key(rendered, "alarm.backdrop"), base_glyph = draw_key(rendered, "alarm.glyph");
  tap_node(rendered, "set_info");
  expect(draw_key(rendered, "alarm.backdrop")).not.toBe(base_back);
  expect(draw_key(rendered, "alarm.glyph")).not.toBe(base_glyph);
  expect(text_of(rendered, "alarm.title")).toEqual(["INFO"]);
  tap_node(rendered, "set_lim");
  expect(text_of(rendered, "alarm.title")).toEqual(["LIMIT"]);
  expect(draw_key(rendered, "alarm.backdrop")).not.toBe(base_back);
  tap_node(rendered, "set_odd");
  expect(draw_key(rendered, "alarm.backdrop")).toBe(base_back);
  expect(draw_key(rendered, "alarm.glyph")).toBe(base_glyph);
 });
 it("should draw the severities in different colors and the outlined variant differently from the filled one", () => {
  const key = (extra: Record<string, unknown>) => draw_key(render_machine([banner(extra)], { snapshot: ALARM() }), "alarm.backdrop");
  expect(key({ severity: "alarm" })).not.toBe(key({ severity: "warning" }));
  expect(key({ severity: "warning" })).not.toBe(key({ severity: "info" }));
  expect(key({ severity: "alarm" })).not.toBe(key({ severity: "alarm", variant: "outlined" }));
  const filled = render_machine([banner()], { snapshot: ALARM() }), outlined = render_machine([banner({ variant: "outlined" })], { snapshot: ALARM() });
  expect(node_now(filled, "alarm.message")?.style.foreground).not.toBe(node_now(outlined, "alarm.message")?.style.foreground);
 });
 it("should size the buttons and text with the size", () => {
  const height = (size: string) => node_now(render_machine([banner({ size })], { snapshot: ALARM() }), "alarm.clear")?.bounds.height ?? 0;
  expect(height("small")).toBeLessThan(height("medium"));
  expect(height("medium")).toBeLessThan(height("large"));
 });
 it("should need a second tap on Confirm before it sends the unlock command", () => {
  const rendered = render_machine([banner()], { snapshot: ALARM() });
  expect(shown(rendered, "alarm.confirm")).toBe(false);
  const first = tap_node(rendered, "alarm.clear");
  expect(requests(first)).toEqual([]);
  expect(shown(rendered, "alarm.confirm")).toBe(true);
  expect(shown(rendered, "alarm.cancel")).toBe(true);
  expect(shown(rendered, "alarm.clear")).toBe(false);
  const second = tap_node(rendered, "alarm.confirm");
  expect(requests(second)).toEqual([{ kind: "console_command", text: "M999" }]);
  expect(shown(rendered, "alarm.clear")).toBe(true);
  expect(shown(rendered, "alarm.confirm")).toBe(false);
 });
 it("should drop a pending Confirm back to Clear after confirm_timeout_ms without sending anything", () => {
  const rendered = render_machine([banner()], { snapshot: ALARM() });
  tap_node(rendered, "alarm.clear");
  expect(shown(rendered, "alarm.confirm")).toBe(true);
  rendered.driver.now += 3000;
  track(rendered, rendered.driver.send({ kind: "tick" }));
  expect(shown(rendered, "alarm.confirm")).toBe(true);
  rendered.driver.now += 6000;
  const fired = rendered.driver.send({ kind: "tick" });
  track(rendered, fired);
  expect(requests(fired)).toEqual([]);
  expect(shown(rendered, "alarm.confirm")).toBe(false);
  expect(shown(rendered, "alarm.clear")).toBe(true);
  const kept = render_machine([banner({ confirm_timeout_ms: 0 })], { snapshot: ALARM() });
  tap_node(kept, "alarm.clear");
  kept.driver.now += 600000;
  track(kept, kept.driver.send({ kind: "tick" }));
  expect(shown(kept, "alarm.confirm")).toBe(true);
 });
 it("should drop the pending confirmation on Cancel and send nothing", () => {
  const rendered = render_machine([banner()], { snapshot: ALARM() });
  tap_node(rendered, "alarm.clear");
  const sent = requests(tap_node(rendered, "alarm.cancel"));
  expect(sent).toEqual([]);
  expect(shown(rendered, "alarm.clear")).toBe(true);
  expect(shown(rendered, "alarm.confirm")).toBe(false);
 });
 it("should send the custom unlock command and raise cleared", () => {
  const rendered = render_machine([banner({ clear_command: "$X", events: { cleared: [{ kind: "set_state", scope: "session", key: "was_cleared", value: true }] } }), readout("session", "was_cleared")], { snapshot: ALARM() });
  tap_node(rendered, "alarm.clear");
  expect(value_of(rendered, "read_was_cleared")).not.toBe(true);
  const sent = requests(tap_node(rendered, "alarm.confirm"));
  expect(sent).toEqual([{ kind: "console_command", text: "$X" }]);
  expect(value_of(rendered, "read_was_cleared")).toBe(true);
 });
 it("should send nothing for an empty clear command but still raise cleared", () => {
  const rendered = render_machine([banner({ clear_command: "", events: { cleared: [{ kind: "set_state", scope: "session", key: "was_cleared", value: true }] } }), readout("session", "was_cleared")], { snapshot: ALARM() });
  expect(shown(rendered, "alarm.confirm")).toBe(false);
  tap_node(rendered, "alarm.clear");
  expect(shown(rendered, "alarm.confirm_local")).toBe(true);
  const sent = requests(tap_node(rendered, "alarm.confirm_local"));
  expect(sent).toEqual([]);
  expect(value_of(rendered, "read_was_cleared")).toBe(true);
 });
 it("should be operable from the keyboard", () => {
  const rendered = render_machine([banner()], { snapshot: ALARM() });
  track(rendered, rendered.driver.send({ kind: "input", event: { kind: "focus_next", timestamp: rendered.driver.now + 1, source: "button", repeat: false } as InputEvent }));
  expect(requests(activate_focused(rendered))).toEqual([]);
  expect(shown(rendered, "alarm.confirm")).toBe(true);
  expect(shown(rendered, "alarm.clear")).toBe(false);
 });
 it("should open and close the details panel and raise details_toggled", () => {
  const rendered = render_machine([banner({ events: { details_toggled: [{ kind: "set_state", scope: "session", key: "toggled", value: true }] }, bindings: { details: "session.d", hint: "session.h" } }), session_setter("d", "Hit jogging X+"), session_setter("h", "Move away first"), readout("session", "toggled")], { snapshot: ALARM() });
  tap_node(rendered, "set_d"); tap_node(rendered, "set_h");
  expect(shown(rendered, "alarm.detail")).toBe(false);
  expect(text_of(rendered, "alarm.toggle")).toEqual(["Details"]);
  expect(requests(tap_node(rendered, "alarm.toggle"))).toEqual([]);
  expect(shown(rendered, "alarm.detail")).toBe(true);
  expect(text_of(rendered, "alarm.detail")).toEqual(["Hit jogging X+"]);
  expect(text_of(rendered, "alarm.hint")).toEqual(["Move away first"]);
  expect(text_of(rendered, "alarm.toggle")).toEqual(["Hide"]);
  expect(value_of(rendered, "read_toggled")).toBe(true);
  tap_node(rendered, "alarm.toggle");
  expect(shown(rendered, "alarm.detail")).toBe(false);
 });
 it("should derive the details line from the machine when none is bound", () => {
  const rendered = render_machine([banner()], { snapshot: ALARM() });
  tap_node(rendered, "alarm.toggle");
  expect(text_of(rendered, "alarm.detail")[0]).toBe("State: Alarm, alarms: 1");
 });
 it("should publish the open state under expanded_key", () => {
  const rendered = render_machine([banner({ expanded_key: "details_open" }), readout("screen", "details_open")], { snapshot: ALARM() });
  tap_node(rendered, "alarm.toggle");
  expect(value_of(rendered, "read_details_open")).toBe(true);
 });
 it("should leave out the buttons when show_clear and show_details are off", () => {
  const rendered = render_machine([banner({ show_clear: false, show_details: false })], { snapshot: ALARM() });
  expect(node_now(rendered, "alarm.clear")).toBeUndefined();
  expect(node_now(rendered, "alarm.toggle")).toBeUndefined();
 });
 it("should name itself as an alert", () => {
  const rendered = render_machine([banner({ label: "Spindle alarm" })], { snapshot: ALARM() });
  const root = node_now(rendered, "alarm");
  expect(root?.a11y?.role).toBe("alert");
  expect(root?.a11y?.label).toBe("Spindle alarm");
 });
});

// ---- macro_grid --------------------------------------------------------------------------------------------------------------
describe("macro_grid behavior", () => {
 const item = (key: string, extra: Record<string, unknown> = {}) => ({ key, text: key.toUpperCase().slice(0, 8), ...extra });
 const grid = (items: readonly unknown[], extra: Record<string, unknown> = {}) => ({ id: "g", kind: "macro_grid", last_key: "g_last", items, ...extra });
 const base = (items: readonly unknown[], extra: Record<string, unknown> = {}, more: readonly unknown[] = []) => render_machine([grid(items, extra), readout("screen", "g_last"), ...more]);

 it("should lay the first page out in columns and rows", () => {
  const items = Array.from({ length: 6 }, (_, index) => item(`m${index}`, { value: "G28" }));
  const rendered = base(items, { columns: "three", rows: "two" });
  const cells = [0, 1, 2, 3, 4, 5].map(index => node_now(rendered, `g.cell.${index}`));
  expect(cells.every(cell => cell !== undefined && cell.bounds.height === 56)).toBe(true);
  const xs = cells.map(cell => cell!.bounds.x), ys = cells.map(cell => cell!.bounds.y);
  expect(new Set(xs).size).toBe(3);
  expect(new Set(ys).size).toBe(2);
  expect(cells[3]!.bounds.x).toBe(cells[0]!.bounds.x);
  expect(cells[3]!.bounds.y).toBe(cells[0]!.bounds.y + 56);
  expect(Math.abs(cells[0]!.bounds.width * 3 - (cells[2]!.bounds.x + cells[2]!.bounds.width - cells[0]!.bounds.x))).toBeLessThan(1);
 });
 it("should support one to six columns", () => {
  for (const [name, count] of [["one", 1], ["two", 2], ["three", 3], ["four", 4], ["five", 5], ["six", 6]] as const) {
   const items = Array.from({ length: 6 }, (_, index) => item(`m${index}`, { value: "G28" }));
   const rendered = base(items, { columns: name, rows: "four" });
   const first_row_y = node_now(rendered, "g.cell.0")!.bounds.y;
   const in_first_row = [0, 1, 2, 3, 4, 5].filter(index => shown(rendered, `g.cell.${index}`) && node_now(rendered, `g.cell.${index}`)!.bounds.y === first_row_y).length;
   expect(in_first_row).toBe(count);
   expect(frame_problems(rendered, { expect_text: true }).filter(problem => !problem.startsWith("read_g_last"))).toEqual([]);
  }
 });
 it("should show only the macros of the first page and page with Next and Previous", () => {
  const items = Array.from({ length: 5 }, (_, index) => item(`m${index}`, { value: `G${index}` }));
  const rendered = base(items, { columns: "two", rows: "one" });
  expect([0, 1, 2, 3, 4].map(index => shown(rendered, `g.cell.${index}`))).toEqual([true, true, false, false, false]);
  expect(shown(rendered, "g.prev")).toBe(false);
  expect(shown(rendered, "g.next")).toBe(true);
  expect(text_of(rendered, "g.next")).toEqual(["Page 2 >"]);
  tap_node(rendered, "g.next");
  expect([0, 1, 2, 3, 4].map(index => shown(rendered, `g.cell.${index}`))).toEqual([false, false, true, true, false]);
  expect(shown(rendered, "g.prev")).toBe(true);
  expect(text_of(rendered, "g.prev")).toEqual(["< Page 1"]);
  expect(shown(rendered, "g.next")).toBe(true);
  tap_node(rendered, "g.next");
  expect([0, 1, 2, 3, 4].map(index => shown(rendered, `g.cell.${index}`))).toEqual([false, false, false, false, true]);
  expect(shown(rendered, "g.next")).toBe(false);
  tap_node(rendered, "g.prev");
  expect(shown(rendered, "g.cell.3")).toBe(true);
  tap_node(rendered, "g.prev");
  expect(shown(rendered, "g.cell.0")).toBe(true);
 });
 it("should have no pager when everything fits on one page", () => {
  const rendered = base([item("a", { value: "G28" }), item("b", { value: "G30" })], { columns: "three", rows: "two" });
  expect(shown(rendered, "g.prev")).toBe(false);
  expect(current(rendered).nodes.some(node => node.id === "g.next" && node.bounds.width > 0.5)).toBe(false);
 });
 it("should send the macro's G-code line as a console command and remember its key", () => {
  const rendered = base([item("home", { value: "G28" }), item("probe", { value: "G30" })]);
  expect(requests(tap_node(rendered, "g.tap_console.0"))).toEqual([{ kind: "console_command", text: "G28" }]);
  expect(value_of(rendered, "read_g_last")).toBe("home");
  expect(requests(tap_node(rendered, "g.tap_console.1"))).toEqual([{ kind: "console_command", text: "G30" }]);
  expect(value_of(rendered, "read_g_last")).toBe("probe");
 });
 it("should start a plugin with its entry for a plugin macro", () => {
  const rendered = base([item("level", { plugin: "bed_level", entry: "start" }), item("plain", { plugin: "tools" })]);
  const first = tap_node(rendered, "g.tap_plugin.0");
  expect(requests(first)).toEqual([]);
  expect(plugin_requests(first)).toHaveLength(1);
  expect(JSON.stringify(plugin_requests(first)[0])).toContain("bed_level");
  expect(JSON.stringify(plugin_requests(first)[0])).toContain("start");
  expect(JSON.stringify(plugin_requests(tap_node(rendered, "g.tap_plugin.1"))[0])).toContain("main");
  expect(value_of(rendered, "read_g_last")).toBe("plain");
 });
 it("should only raise pressed for a macro without value or plugin", () => {
  const rendered = base([item("mark")], { events: { pressed: [{ kind: "set_state", scope: "session", key: "was_pressed", value: true }] } }, [readout("session", "was_pressed")]);
  const effects = tap_node(rendered, "g.tap_event.0");
  expect(requests(effects)).toEqual([]);
  expect(plugin_requests(effects)).toEqual([]);
  expect(value_of(rendered, "read_g_last")).toBe("mark");
  expect(value_of(rendered, "read_was_pressed")).toBe(true);
 });
 it("should raise pressed for console macros too", () => {
  const rendered = base([item("a", { value: "M84" })], { events: { pressed: [{ kind: "set_state", scope: "session", key: "was_pressed", value: true }] } }, [readout("session", "was_pressed")]);
  tap_node(rendered, "g.tap_console.0");
  expect(value_of(rendered, "read_was_pressed")).toBe(true);
 });
 it("should disarm an armed macro after arm_timeout_ms without running it", () => {
  const rendered = base([item("park", { value: "G0 X0 Y0", confirm: true })]);
  tap_node(rendered, "g.tap_arm.0");
  expect(shown(rendered, "g.tap_console.0")).toBe(true);
  rendered.driver.now += 3000;
  track(rendered, rendered.driver.send({ kind: "tick" }));
  expect(shown(rendered, "g.tap_console.0")).toBe(true);
  rendered.driver.now += 6000;
  const fired = rendered.driver.send({ kind: "tick" });
  track(rendered, fired);
  expect(requests(fired)).toEqual([]);
  expect(shown(rendered, "g.tap_console.0")).toBe(false);
  expect(shown(rendered, "g.tap_arm.0")).toBe(true);
 });
 it("should arm a confirm macro with the first tap and run it with the second", () => {
  const rendered = base([item("park", { value: "G0 X0 Y0", confirm: true }), item("other", { value: "M84" })], { events: { armed: [{ kind: "set_state", scope: "session", key: "was_armed", value: true }] } }, [readout("session", "was_armed")]);
  expect(shown(rendered, "g.tap_arm.0")).toBe(true);
  expect(shown(rendered, "g.tap_console.0")).toBe(false);
  const before = draw_key(rendered, "g.tile.0");
  const first = tap_node(rendered, "g.tap_arm.0");
  expect(requests(first)).toEqual([]);
  expect(value_of(rendered, "read_was_armed")).toBe(true);
  expect(value_of(rendered, "read_g_last")).not.toBe("park");
  expect(text_of(rendered, "g.tile.0")).toContain("Run?");
  expect(draw_key(rendered, "g.tile.0")).not.toBe(before);
  expect(shown(rendered, "g.tap_console.0")).toBe(true);
  expect(shown(rendered, "g.tap_arm.0")).toBe(false);
  expect(shown(rendered, "g.cancel")).toBe(true);
  const second = tap_node(rendered, "g.tap_console.0");
  expect(requests(second)).toEqual([{ kind: "console_command", text: "G0 X0 Y0" }]);
  expect(value_of(rendered, "read_g_last")).toBe("park");
  expect(shown(rendered, "g.tap_arm.0")).toBe(true);
  expect(text_of(rendered, "g.tile.0")).not.toContain("Run?");
  expect(shown(rendered, "g.cancel")).toBe(false);
 });
 it("should disarm when Cancel, another macro or a page button is used", () => {
  const items = [item("a", { value: "M104 S0", confirm: true }), item("b", { value: "M84", confirm: true }), item("c", { value: "M107" })];
  const rendered = base(items, { columns: "two", rows: "one" });
  tap_node(rendered, "g.tap_arm.0");
  expect(shown(rendered, "g.tap_console.0")).toBe(true);
  tap_node(rendered, "g.cancel");
  expect(shown(rendered, "g.tap_arm.0")).toBe(true);
  expect(shown(rendered, "g.tap_console.0")).toBe(false);
  tap_node(rendered, "g.tap_arm.0");
  const other = tap_node(rendered, "g.tap_arm.1");
  expect(requests(other)).toEqual([]);
  expect(shown(rendered, "g.tap_console.0")).toBe(false);
  expect(shown(rendered, "g.tap_console.1")).toBe(true);
  tap_node(rendered, "g.next");
  tap_node(rendered, "g.prev");
  expect(shown(rendered, "g.tap_console.1")).toBe(false);
  expect(shown(rendered, "g.tap_arm.1")).toBe(true);
 });
 it("should not send anything for a disabled macro", () => {
  const rendered = base([item("off", { value: "G28", enabled: false }), item("on", { value: "G30" })]);
  expect(node_now(rendered, "g.tap_console.0")?.interaction.enabled).toBe(false);
  expect(requests(tap_node(rendered, "g.tap_console.0"))).toEqual([]);
  expect(value_of(rendered, "read_g_last")).not.toBe("off");
  expect(requests(tap_node(rendered, "g.tap_console.1"))).toEqual([{ kind: "console_command", text: "G30" }]);
 });
 it("should activate a focused tile from the keyboard", () => {
  const rendered = render_machine([grid([item("home", { value: "G28" })]), readout("screen", "g_last")], { initial_focus: "g.tap_console.0" });
  const effects = activate_focused(rendered);
  expect(requests(effects)).toEqual([{ kind: "console_command", text: "G28" }]);
 });
 it("should name every tile and the group for assistive technology", () => {
  const rendered = base([item("home", { value: "G28", text: "Home" }), item("park", { value: "G0 X0", text: "Park", confirm: true })], { label: "Shop macros" });
  expect(node_now(rendered, "g")?.a11y?.label).toBe("Shop macros");
  expect(node_now(rendered, "g.tap_console.0")?.a11y?.label).toBe("Home");
  expect(node_now(rendered, "g.tap_arm.1")?.a11y?.label).toBe("Park, tap twice to run");
 });
 it("should change the drawing with the color, the variant and the icon", () => {
  const key = (item_extra: Record<string, unknown>, extra: Record<string, unknown> = {}) => draw_key(base([item("a", { value: "G28", ...item_extra })], extra), "g.tile.0");
  const colors = ["neutral", "accent", "success", "warning", "error"].map(color => key({ color }));
  expect(new Set(colors).size).toBe(5);
  expect(key({ color: "accent" })).not.toBe(key({ color: "accent" }, { variant: "outlined" }));
  expect(key({})).not.toBe(key({ icon: "icons/home.png" }));
  expect(key({ confirm: true })).not.toBe(key({}));
 });
 it("should change the text size with the size", () => {
  const role = (size: string) => JSON.stringify(current(base([item("a", { value: "G28" })], { size })).nodes.filter(n => n.id === "g.tile.0").flatMap(n => (n.draw ?? []).filter(p => p.kind === "text").map(p => (p as { text_role?: string }).text_role)));
  expect(role("small")).not.toBe(role("large"));
 });
 it("should hide the title when show_title is off and show the label otherwise", () => {
  expect(text_of(base([item("a", { value: "G28" })], { label: "Shop" }), "g.title")).toEqual(["Shop"]);
  expect(node_now(base([item("a", { value: "G28" })], { show_title: false }), "g.title")).toBeUndefined();
 });
 it("should keep a full page of six columns and four rows inside the node budget", () => {
  const items = Array.from({ length: 48 }, (_, index) => item(`m${index}`, { value: "G28", confirm: index % 2 === 0, icon: index % 3 === 0 ? "icons/home.png" : undefined }));
  const rendered = base(items, { columns: "six", rows: "four" });
  expect(rendered.diagnostics).toEqual([]);
  expect(shown(rendered, "g.cell.23")).toBe(true);
  expect(shown(rendered, "g.cell.24")).toBe(false);
 });
 it("should show text in every shown tile", () => {
  const items = [item("a", { value: "G28", text: "Home" }), item("b", { value: "G30", text: "Probe", icon: "icons/probe.png" }), item("c", { text: "Mark", color: "error" })];
  const rendered = base(items);
  expect(["Home", "Probe", "Mark"].every(word => texts_of(rendered).includes(word))).toBe(true);
 });
});

describe("component lab screen", () => {
 const load_lab = async () => {
  const path = new URL("../../../../examples/component-lab/machine-c.yaml", import.meta.url);
  const bytes = new Uint8Array(await Bun.file(path).arrayBuffer());
  return { bytes, result: decode_screen(bytes, DEFAULT_LIMITS, "examples/component-lab/machine-c.yaml", { registry } as never) };
 };
 it("should decode the composed machine-c lab screen with both kinds", async () => {
  const { bytes, result } = await load_lab();
  expect(result.ok).toBe(true);
  const text = new TextDecoder().decode(bytes);
  for (const kind of KINDS) expect(text).toMatch(new RegExp(`kind: "?${kind}"?$`, "mu"));
 });
 it("should render the lab screen at the three viewports with the machine in alarm", async () => {
  const { bytes } = await load_lab();
  const raw = Bun.YAML.parse(new TextDecoder().decode(bytes)) as never;
  for (const viewport of Object.keys(VIEWPORTS)) {
   const driver = new Driver({ registry, theme: themes.light, viewport: VIEWPORTS[viewport] as Viewport });
   const loaded = driver.load(raw);
   expect(loaded.flatMap(effect => effect.kind === "diagnostic" ? [effect.error.message] : [])).toEqual([]);
   expect(loaded.some(effect => effect.kind === "render")).toBe(true);
   const rendered: Rendered = { frame: frame(driver.send({ kind: "machine_snapshot", snapshot: ALARM() })), diagnostics: [], driver, effects: [] };
   expect(frame_problems(rendered, { expect_text: true })).toEqual([]);
  }
 });
});
