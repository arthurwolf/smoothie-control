// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { decode_screen, read_restricted_yaml } from "../index.ts";
import type { CoreEffect, MachineSnapshot, NodeDefinition, RenderFrame, Viewport } from "@smoothie-control/contracts";
import { entries, example_node, find_node, matrix_problems, registry, registry_issues, render_node, render_nodes, texts_of, draw_of, frame_problems, themes, THEME_NAMES, VIEWPORTS, type Node } from "./components_helpers.ts";
import { Driver, frame, required, screen } from "./runtime_helpers.ts";

const KINDS = ["icon_button", "toggle_button", "button_group", "segmented_control", "fab", "checkbox", "radio", "radio_group", "switch", "slider", "range_slider", "knob", "stepper_input", "select", "combobox", "listbox", "menu", "dropdown_button", "password_input", "search_input", "textarea", "color_picker", "pin_input", "numeric_keypad", "keyboard", "time_picker", "hold_button", "slide_to_confirm", "tag_input"] as const;

/** Kinds whose examples draw no readable text on purpose (icon-only faces). */
const TEXTLESS = new Map<string, readonly ("minimal" | "complete")[]>([["icon_button", ["minimal", "complete"]], ["fab", ["minimal"]], ["menu", ["minimal", "complete"]], ["search_input", ["minimal"]], ["textarea", ["minimal"]]]);

describe("input batch: registry", () => {
 it("should define every kind of the batch in the input category without registry issues", () => {
  expect(KINDS.length).toBe(29);
  expect(new Set(KINDS).size).toBe(29);
  const mine = registry_issues.filter(issue => KINDS.includes(issue.kind as never));
  expect(mine.map(i => `${i.kind} ${i.code} ${i.path} ${i.message}`)).toEqual([]);
  for (const kind of KINDS) expect(entries.get(kind)?.category).toBe("input");
 });
});

describe("input batch: render matrix", () => {
 for (const kind of KINDS.filter(k => entries.has(k))) for (const which of ["minimal", "complete"] as const) {
  it(`should render the ${which} example of ${kind} cleanly everywhere`, () => {
   expect(matrix_problems(example_node(kind, which), { expect_text: !TEXTLESS.get(kind)?.includes(which) })).toEqual([]);
  });
 }
});

// ---------------------------------------------------------------------------------------------------------------------
// Behavior helpers (file-local copies of the pilot helpers so the shared harness stays untouched).
// ---------------------------------------------------------------------------------------------------------------------
type Input = Parameters<Driver["send"]>[0];
const activate = (driver: Driver): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } }));
const pointer = (driver: Driver, kind: "pointer_down" | "pointer_up" | "pointer_move", x: number, y: number): RenderFrame => frame(driver.send({ kind: "input", event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x, y } as never } as Input));
const adjust = (driver: Driver, delta: number): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "adjust", source: "encoder", timestamp: driver.now + 1, repeat: false, delta } as never } as Input));
const has = (f: RenderFrame, id: string): boolean => f.nodes.some(node => node.id === id);
const text_of = (f: RenderFrame, id: string): string | undefined => f.nodes.find(node => node.id === id)?.text;
/** A text node that only shows while the session flag is set: proves an author event ran its action. */
const seen = (key: string): Node => ({ id: `seen_${key}`, kind: "text", text: `fired ${key}`, bindings: { visible: `session.${key} ?? false` } }) as unknown as Node;
const flag = (key: string): unknown => ({ kind: "set_state", scope: "session", key, value: true });
/** A text node that prints a screen state value, so a test reads state through the frame. */
const probe = (key: string): Node => ({ id: `probe_${key}`, kind: "text", text: "", bindings: { text: `concat(screen.${key} ?? 'unset')` } }) as unknown as Node;
const value_of = (f: RenderFrame, key: string): string | undefined => text_of(f, `probe_${key}`);
/** Press at a fraction of a node's box (0..1 on both axes) and release there; returns the frame after the release. */
const tap_at = (driver: Driver, f: RenderFrame, id: string, u: number, v = 0.5): RenderFrame => {
 const box = f.nodes.find(node => node.id === id)?.bounds;
 if (!box) throw new Error(`no node ${id}`);
 const x = box.x + box.width * u, y = box.y + box.height * v;
 pointer(driver, "pointer_down", x, y);
 return pointer(driver, "pointer_up", x, y);
};

describe("input batch: tap controls", () => {
 it("should flip a toggle_button, store the state under its key and raise change", () => {
  const toggle = { id: "tg", kind: "toggle_button", label: "Mist", bind: "tg_on", events: { change: [flag("tg_changed")] } } as unknown as Node;
  const rendered = render_nodes([toggle, probe("tg_on"), seen("tg_changed")], { initial_focus: "tg.face" });
  expect(has(rendered.frame, "tg.on_layer")).toBe(false);
  const on = activate(rendered.driver);
  expect(value_of(on, "tg_on")).toBe("true");
  expect(has(on, "tg.on_layer")).toBe(true);
  expect(has(on, "seen_tg_changed")).toBe(true);
  expect(has(activate(rendered.driver), "tg.on_layer")).toBe(false);
 });
 it("should show a controlled toggle_button value and not accept a disabled tap", () => {
  const bound = { id: "tg", kind: "toggle_button", label: "Mist", bindings: { value: "screen.mist ?? false" } } as unknown as Node;
  expect(has(render_node(bound, { state_defaults: { mist: false } }).frame, "tg.on_layer")).toBe(false);
  expect(has(render_node(bound, { state_defaults: { mist: true } }).frame, "tg.on_layer")).toBe(true);
  const disabled = { id: "tg", kind: "toggle_button", label: "Mist", disabled: true } as unknown as Node;
  expect(find_node(render_node(disabled), "tg.face")?.interaction.enabled).toBe(false);
 });
 it("should raise press from an icon_button and refuse it while loading", () => {
  const button = { id: "ib", kind: "icon_button", icon: "icons/refresh.png", label: "Refresh", events: { press: [flag("ib_pressed")] } } as unknown as Node;
  const rendered = render_nodes([button, seen("ib_pressed")], { initial_focus: "ib" });
  expect(has(activate(rendered.driver), "seen_ib_pressed")).toBe(true);
  const loading = { ...button, loading: true } as unknown as Node;
  expect(find_node(render_node(loading), "ib")?.interaction.enabled).toBe(false);
  expect(find_node(render_node(loading), "ib")?.text).toBe("...");
 });
 it("should change the icon_button look with its variant and shape", () => {
  const style = (extra: Record<string, unknown>): string => JSON.stringify(find_node(render_node({ id: "ib", kind: "icon_button", icon: "icons/refresh.png", label: "Refresh", ...extra } as unknown as Node), "ib")?.style);
  expect(style({ variant: "filled" })).not.toBe(style({ variant: "outlined" }));
  expect(style({ shape: "circle" })).not.toBe(style({ shape: "rounded" }));
 });
 it("should raise press from a fab in either shape and keep it in its corner", () => {
  const plain = { id: "fb", kind: "fab", icon: "icons/refresh.png", label: "Add", events: { press: [flag("fb_pressed")] } } as unknown as Node;
  const rendered = render_nodes([plain, seen("fb_pressed")], { initial_focus: "fb.button" });
  const button = rendered.frame.nodes.find(n => n.id === "fb.button")!;
  expect(button.bounds.x + button.bounds.width).toBeGreaterThan(300);
  expect(has(activate(rendered.driver), "seen_fb_pressed")).toBe(true);
  const wide = { ...plain, extended: true, corner: "bottom_start" } as unknown as Node;
  const pill = render_node(wide).frame.nodes.find(n => n.id === "fb.pill")!;
  expect(pill.text).toBe("Add");
  expect(pill.bounds.x).toBeLessThan(40);
 });
 it("should tick a checkbox, show the dash for indeterminate and let a tap resolve it", () => {
  const box = { id: "cb", kind: "checkbox", label: "Park", bind: "cb_on", events: { change: [flag("cb_changed")] } } as unknown as Node;
  const rendered = render_nodes([box, probe("cb_on"), seen("cb_changed")], { initial_focus: "cb.hit" });
  expect(has(rendered.frame, "cb.fill")).toBe(false);
  const ticked = activate(rendered.driver);
  expect(value_of(ticked, "cb_on")).toBe("true");
  expect(has(ticked, "cb.fill")).toBe(true);
  expect(has(ticked, "seen_cb_changed")).toBe(true);
  expect(has(activate(rendered.driver), "cb.fill")).toBe(false);
  const partly = { ...box, bindings: { indeterminate: "true" } } as unknown as Node;
  const dash = render_nodes([partly, probe("cb_on")], { initial_focus: "cb.hit" });
  expect(has(dash.frame, "cb.dash")).toBe(true);
  expect(has(dash.frame, "cb.fill")).toBe(false);
  expect(value_of(activate(dash.driver), "cb_on")).toBe("true");
 });
 it("should ignore a read-only checkbox and show the invalid ring", () => {
  const readonly = { id: "cb", kind: "checkbox", label: "Park", readonly: true } as unknown as Node;
  expect(has(render_node(readonly).frame, "cb.hit")).toBe(false);
  const invalid = { id: "cb", kind: "checkbox", label: "Park", bindings: { invalid: "true" } } as unknown as Node;
  expect(has(render_node(invalid).frame, "cb.invalid_ring")).toBe(true);
  expect(has(render_node({ id: "cb", kind: "checkbox", label: "Park" } as unknown as Node).frame, "cb.invalid_ring")).toBe(false);
 });
 it("should move a switch thumb between its ends and raise change", () => {
  const sw = { id: "sw", kind: "switch", label: "Fan", bind: "sw_on", events: { change: [flag("sw_changed")] } } as unknown as Node;
  const rendered = render_nodes([sw, probe("sw_on"), seen("sw_changed")], { initial_focus: "sw.hit" });
  const left = rendered.frame.nodes.find(n => n.id === "sw.thumb")!.bounds.x;
  expect(has(rendered.frame, "sw.thumb_on")).toBe(false);
  const on = activate(rendered.driver);
  expect(value_of(on, "sw_on")).toBe("true");
  expect(has(on, "sw.thumb")).toBe(false);
  expect(on.nodes.find(n => n.id === "sw.thumb_on")!.bounds.x).toBeGreaterThan(left + 10);
  expect(has(on, "seen_sw_changed")).toBe(true);
 });
 it("should select one radio at a time through the shared key", () => {
  const radios = [{ id: "r1", kind: "radio", label: "mm", option: "mm", bind: "unit_key", initial: "mm", events: { select: [flag("r_selected")] } }, { id: "r2", kind: "radio", label: "inch", option: "inch", bind: "unit_key", initial: "mm" }] as unknown as Node[];
  const rendered = render_nodes([...radios, probe("unit_key"), seen("r_selected")], { initial_focus: "r2.hit" });
  expect(has(rendered.frame, "r1.dot")).toBe(true);
  expect(has(rendered.frame, "r2.dot")).toBe(false);
  const after = activate(rendered.driver);
  expect(value_of(after, "unit_key")).toBe("inch");
  expect(has(after, "r1.dot")).toBe(false);
  expect(has(after, "r2.dot")).toBe(true);
  expect(has(after, "seen_r_selected")).toBe(false);
 });
 it("should select a radio_group option, skip a disabled one and raise select", () => {
  const group = { ...example_node("radio_group", "complete"), events: { select: [flag("rg_selected")] } } as Node;
  const rendered = render_nodes([group, probe("speed_profile_key"), seen("rg_selected")], { initial_focus: "speed_profile.hit.0" });
  expect(has(rendered.frame, "speed_profile.dot.1")).toBe(true);
  expect(find_node(rendered, "speed_profile.hit.2")?.interaction.enabled).toBe(false);
  const after = activate(rendered.driver);
  expect(value_of(after, "speed_profile_key")).toBe("slow");
  expect(has(after, "speed_profile.dot.0")).toBe(true);
  expect(has(after, "speed_profile.dot.1")).toBe(false);
  expect(has(after, "seen_rg_selected")).toBe(true);
 });
 it("should highlight the last tapped button_group button only when selectable", () => {
  const group = { ...example_node("button_group", "complete"), bindings: {}, events: { select: [flag("bg_selected")] } } as Node;
  const rendered = render_nodes([group, probe("jog_step_choice"), seen("bg_selected")], { initial_focus: "step_picker.button.0" });
  expect(has(rendered.frame, "step_picker.highlight.1")).toBe(true);
  const after = activate(rendered.driver);
  expect(value_of(after, "jog_step_choice")).toBe("tenth");
  expect(has(after, "step_picker.highlight.0")).toBe(true);
  expect(has(after, "step_picker.highlight.1")).toBe(false);
  expect(has(after, "seen_bg_selected")).toBe(true);
  const plain = render_node(example_node("button_group", "minimal"));
  expect(plain.frame.nodes.some(n => n.id.includes(".highlight."))).toBe(false);
 });
 it("should keep one segment selected, defaulting to the first, and raise change", () => {
  const control = { ...example_node("segmented_control", "minimal"), events: { change: [flag("sc_changed")] } } as Node;
  const rendered = render_nodes([control, probe("coordinate_mode.current"), seen("sc_changed")], { initial_focus: "coordinate_mode.button.1" });
  expect(has(rendered.frame, "coordinate_mode.highlight.0")).toBe(true);
  expect(has(rendered.frame, "coordinate_mode.highlight.1")).toBe(false);
  const after = activate(rendered.driver);
  expect(has(after, "coordinate_mode.highlight.1")).toBe(true);
  expect(has(after, "coordinate_mode.highlight.0")).toBe(false);
  expect(has(after, "seen_sc_changed")).toBe(true);
 });
});

describe("input batch: slider", () => {
 it("should set the value from a tap, snap it to the step and raise change and commit", () => {
  const slider = { id: "sl", kind: "slider", label: "Level", bind: "sl_v", step: 5, events: { change: [flag("sl_changed")], commit: [flag("sl_committed")] } } as unknown as Node;
  const rendered = render_nodes([slider, probe("sl_v"), seen("sl_changed"), seen("sl_committed")], {});
  const after = tap_at(rendered.driver, rendered.frame, "sl", 0.5);
  expect(Number(value_of(after, "sl_v"))).toBe(50);
  expect(has(after, "seen_sl_changed")).toBe(true);
  expect(has(after, "seen_sl_committed")).toBe(true);
  const low = tap_at(rendered.driver, after, "sl", 0);
  expect(Number(value_of(low, "sl_v"))).toBe(0);
  const high = tap_at(rendered.driver, low, "sl", 0.99);
  expect(Number(value_of(high, "sl_v"))).toBe(100);
 });
 it("should follow a drag and step with the encoder", () => {
  const slider = { id: "sl", kind: "slider", label: "Level", bind: "sl_v", step: 2, initial: 10 } as unknown as Node;
  const rendered = render_nodes([slider, probe("sl_v")], { initial_focus: "sl" });
  expect(Number(value_of(adjust(rendered.driver, 3), "sl_v"))).toBe(16);
  expect(Number(value_of(adjust(rendered.driver, -20), "sl_v"))).toBe(0);
  const box = rendered.frame.nodes.find(n => n.id === "sl")!.bounds;
  pointer(rendered.driver, "pointer_down", box.x + box.width * 0.25, box.y + box.height - 8);
  const moved = pointer(rendered.driver, "pointer_move", box.x + box.width * 0.75, box.y + box.height - 8);
  expect(Number(value_of(moved, "sl_v"))).toBeGreaterThan(60);
  pointer(rendered.driver, "pointer_up", box.x + box.width * 0.75, box.y + box.height - 8);
 });
 it("should draw the handle where a bound value says and print it with its unit", () => {
  const draw = (v: number): string => JSON.stringify(draw_of(render_node({ id: "sl", kind: "slider", label: "Level", unit: "%", bindings: { value: `session.v ?? ${v}` } } as unknown as Node), "sl"));
  expect(draw(20)).not.toBe(draw(80));
  expect(draw(20)).toContain("20%");
  expect(draw(80)).toContain("80%");
  const texts = texts_of(render_node({ id: "sl", kind: "slider", label: "Level", show_label: false } as unknown as Node), "sl");
  expect(texts).not.toContain("Level");
 });
 it("should change its look with variant and orientation and respect disabled", () => {
  const draw = (extra: Record<string, unknown>): string => JSON.stringify(draw_of(render_node({ id: "sl", kind: "slider", label: "Level", ...extra } as unknown as Node), "sl"));
  expect(draw({ variant: "tonal" })).not.toBe(draw({ variant: "filled" }));
  expect(draw({ variant: "outlined" })).not.toBe(draw({ variant: "filled" }));
  expect(draw({ orientation: "vertical" })).not.toBe(draw({}));
  expect(draw({ ticks: 4 })).not.toBe(draw({}));
  expect(find_node(render_node({ id: "sl", kind: "slider", label: "Level", disabled: true } as unknown as Node), "sl")?.interaction.enabled).toBe(false);
 });
});

describe("input batch: range_slider", () => {
 const range = { id: "rs", kind: "range_slider", label: "Window", bind_low: "rs_lo", bind_high: "rs_hi", step: 5, min_gap: 10, initial_low: 20, initial_high: 80, events: { change: [flag("rs_changed")], commit: [flag("rs_committed")] } } as unknown as Node;
 const read = (f: RenderFrame): [number, number] => [Number(value_of(f, "rs_lo")), Number(value_of(f, "rs_hi"))];
 it("should move the nearest handle on a tap and fire change and commit", () => {
  const rendered = render_nodes([range, probe("rs_lo"), probe("rs_hi"), seen("rs_changed"), seen("rs_committed")], { state_defaults: { rs_lo: 20, rs_hi: 80 } });
  const low = tap_at(rendered.driver, rendered.frame, "rs", 0.1);
  expect(read(low)).toEqual([5, 80]);
  expect(has(low, "seen_rs_changed")).toBe(true);
  expect(has(low, "seen_rs_committed")).toBe(true);
  const high = tap_at(rendered.driver, low, "rs", 0.9);
  expect(read(high)).toEqual([5, 95]);
  // The activation that follows a tap must not hand control to the other handle: the encoder keeps moving the tapped one.
  expect(read(adjust(rendered.driver, -1))).toEqual([5, 90]);
 });
 it("should never let the handles cross and keep min_gap", () => {
  const rendered = render_nodes([range, probe("rs_lo"), probe("rs_hi")], { state_defaults: { rs_lo: 20, rs_hi: 80 } });
  const box = rendered.frame.nodes.find(n => n.id === "rs")!.bounds;
  const y = box.y + box.height - 8;
  pointer(rendered.driver, "pointer_down", box.x + box.width * 0.22, y);
  const dragged = pointer(rendered.driver, "pointer_move", box.x + box.width * 0.95, y);
  expect(read(dragged)[0]).toBe(70);
  expect(read(dragged)[1]).toBe(80);
  pointer(rendered.driver, "pointer_up", box.x + box.width * 0.95, y);
 });
 it("should move the active handle with the encoder and switch handles with Enter", () => {
  const rendered = render_nodes([range, probe("rs_lo"), probe("rs_hi")], { state_defaults: { rs_lo: 20, rs_hi: 80 }, initial_focus: "rs" });
  expect(read(adjust(rendered.driver, 2))).toEqual([30, 80]);
  expect(read(activate(rendered.driver))).toEqual([30, 80]);
  expect(read(adjust(rendered.driver, -3))).toEqual([30, 65]);
  expect(read(adjust(rendered.driver, -30))).toEqual([30, 40]);
 });
 it("should draw both handles at bound values", () => {
  const draw = (lo: number, hi: number): string => JSON.stringify(draw_of(render_node({ id: "rs", kind: "range_slider", label: "Window", bindings: { value_low: `session.a ?? ${lo}`, value_high: `session.b ?? ${hi}` } } as unknown as Node), "rs"));
  expect(draw(10, 90)).not.toBe(draw(40, 60));
  expect(draw(10, 90)).toContain("10 - 90");
 });
});

describe("input batch: knob", () => {
 const knob = { id: "kn", kind: "knob", label: "Spindle", bind: "kn_v", events: { change: [flag("kn_changed")], commit: [flag("kn_committed")] } } as unknown as Node;
 /** Tap the dial at `angle` degrees (clockwise from the +x axis, like the draw vocabulary) a fixed distance from its center. */
 const tap_angle = (driver: Driver, f: RenderFrame, angle: number): RenderFrame => {
  const box = f.nodes.find(n => n.id === "kn")!.bounds;
  const cx = box.x + box.width / 2, cy = box.y + (box.height - 18) / 2, r = 22;
  const x = cx + r * Math.cos((angle * Math.PI) / 180), y = cy + r * Math.sin((angle * Math.PI) / 180);
  pointer(driver, "pointer_down", x, y);
  return pointer(driver, "pointer_up", x, y);
 };
 it("should read the value from the angle of a tap and fire change and commit", () => {
  const rendered = render_nodes([knob, probe("kn_v"), seen("kn_changed"), seen("kn_committed")], {});
  const top = tap_angle(rendered.driver, rendered.frame, 270);
  expect(Number(value_of(top, "kn_v"))).toBe(50);
  expect(has(top, "seen_kn_changed")).toBe(true);
  expect(has(top, "seen_kn_committed")).toBe(true);
  expect(Number(value_of(tap_angle(rendered.driver, top, 135), "kn_v"))).toBe(0);
  expect(Number(value_of(tap_angle(rendered.driver, top, 45), "kn_v"))).toBe(100);
  expect(Number(value_of(tap_angle(rendered.driver, top, 0), "kn_v"))).toBe(83);
 });
 it("should send a tap in the dead zone to the nearer end of the sweep", () => {
  const rendered = render_nodes([knob, probe("kn_v")], {});
  expect(Number(value_of(tap_angle(rendered.driver, rendered.frame, 75), "kn_v"))).toBe(100);
  expect(Number(value_of(tap_angle(rendered.driver, rendered.frame, 105), "kn_v"))).toBe(0);
 });
 it("should turn by one step per encoder detent and stay inside the range", () => {
  const rendered = render_nodes([{ ...knob, step: 5, initial: 50 }, probe("kn_v")], { initial_focus: "kn" });
  expect(Number(value_of(adjust(rendered.driver, 2), "kn_v"))).toBe(60);
  expect(Number(value_of(adjust(rendered.driver, 100), "kn_v"))).toBe(100);
  expect(Number(value_of(adjust(rendered.driver, -300), "kn_v"))).toBe(0);
 });
 it("should move the pointer with a bound value and change its look with the variant", () => {
  const draw = (extra: Record<string, unknown>): string => JSON.stringify(draw_of(render_node({ id: "kn", kind: "knob", label: "Spindle", ...extra } as unknown as Node), "kn"));
  expect(draw({ bindings: { value: "screen.k ?? 10" } })).not.toBe(draw({ bindings: { value: "screen.k ?? 90" } }));
  expect(draw({ variant: "outlined" })).not.toBe(draw({ variant: "filled" }));
  expect(draw({ variant: "tonal" })).not.toBe(draw({ variant: "filled" }));
  expect(draw({ ticks: 4 })).not.toBe(draw({}));
  expect(draw({ unit: "%", initial: 42 })).toContain("42%");
  expect(find_node(render_node({ id: "kn", kind: "knob", label: "Spindle", disabled: true } as unknown as Node), "kn")?.interaction.enabled).toBe(false);
 });
});

describe("input batch: stepper_input", () => {
 const stepper = { id: "sp", kind: "stepper_input", label: "Copies", bind: "sp_v", min: 0, max: 3, initial: 1, events: { change: [flag("sp_changed")] } } as unknown as Node;
 it("should step the value with the buttons, stop at the ends and raise change", () => {
  const rendered = render_nodes([stepper, probe("sp_v"), seen("sp_changed")], { initial_focus: "sp.plus" });
  expect(text_of(rendered.frame, "sp.value_text")).toBe("1");
  const two = activate(rendered.driver);
  expect(value_of(two, "sp_v")).toBe("2");
  expect(text_of(two, "sp.value_text")).toBe("2");
  expect(has(two, "seen_sp_changed")).toBe(true);
  expect(value_of(activate(rendered.driver), "sp_v")).toBe("3");
  expect(find_node({ ...rendered, frame: frame(rendered.driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: rendered.driver.now + 1, repeat: false } })) }, "sp.plus")?.interaction.enabled).toBe(false);
 });
 it("should wrap around at the ends when asked to", () => {
  const wrapping = { ...stepper, wrap: true, initial: 3 } as unknown as Node;
  const rendered = render_nodes([wrapping, probe("sp_v")], { initial_focus: "sp.plus" });
  expect(find_node(rendered, "sp.plus")?.interaction.enabled).toBe(true);
  expect(value_of(activate(rendered.driver), "sp_v")).toBe("0");
 });
 it("should keep fractional steps exact, print decimals and a unit", () => {
  const fine = { id: "sp", kind: "stepper_input", label: "Distance", bind: "sp_v", step: 0.1, decimals: 1, unit: " mm", initial: 0.2, max: 1 } as unknown as Node;
  const rendered = render_nodes([fine, probe("sp_v")], { initial_focus: "sp.plus" });
  expect(text_of(rendered.frame, "sp.value_text")).toBe("0.2 mm");
  expect(value_of(activate(rendered.driver), "sp_v")).toBe("0.3");
 });
 it("should show a controlled value, hide the buttons when read-only and disable them when disabled", () => {
  const bound = { id: "sp", kind: "stepper_input", label: "Copies", bindings: { value: "screen.sp_ext ?? 0" } } as unknown as Node;
  expect(text_of(render_node(bound, { state_defaults: { sp_ext: 7 } }).frame, "sp.value_text")).toBe("7");
  const readonly = { id: "sp", kind: "stepper_input", label: "Copies", readonly: true } as unknown as Node;
  expect(has(render_node(readonly).frame, "sp.plus")).toBe(false);
  const disabled = { id: "sp", kind: "stepper_input", label: "Copies", disabled: true } as unknown as Node;
  expect(find_node(render_node(disabled), "sp.minus")?.interaction.enabled).toBe(false);
 });
});

describe("input batch: option list controls", () => {
 const items = [{ key: "a", text: "Alpha" }, { key: "b", text: "Beta" }, { key: "c", text: "Gamma", enabled: false }];
 for (const kind of ["select", "menu", "dropdown_button"] as const) for (const which of ["minimal", "complete"] as const) {
  it(`should lay out the open list of the ${which} ${kind} on every theme and viewport`, () => {
   expect(matrix_problems({ ...example_node(kind, which), open: true } as Node, { expect_text: true })).toEqual([]);
  });
 }
 it("should lay out the many-option open list of a select without overflow", () => {
  const many = Array.from({ length: 12 }, (_, i) => ({ key: `k${i}`, text: `Option number ${i + 1}` }));
  expect(matrix_problems({ id: "sx", kind: "select", label: "Many", items: many, open: true } as unknown as Node, { expect_text: true })).toEqual([]);
 });
 it("should open a select, show the chosen text, pick an option, close and raise change", () => {
  const select = { id: "sl", kind: "select", label: "Letter", items, bind: "sl_v", placeholder: "Pick one", events: { change: [flag("sl_changed")], open: [flag("sl_opened")] } } as unknown as Node;
  const rendered = render_nodes([select, probe("sl_v"), seen("sl_changed"), seen("sl_opened")], {});
  expect(has(rendered.frame, "sl.popup")).toBe(false);
  expect(find_node(rendered, "sl.placeholder")?.text).toBe("Pick one");
  const opened = tap_at(rendered.driver, rendered.frame, "sl.trigger", 0.5);
  expect(has(opened, "sl.popup")).toBe(true);
  expect(has(opened, "seen_sl_opened")).toBe(true);
  const picked = tap_at(rendered.driver, opened, "sl.hit.1", 0.5);
  expect(value_of(picked, "sl_v")).toBe("b");
  expect(has(picked, "sl.popup")).toBe(false);
  expect(has(picked, "seen_sl_changed")).toBe(true);
  expect(has(picked, "sl.placeholder")).toBe(false);
  expect(text_of(picked, "sl.value_text.1")).toBe("Beta");
 });
 it("should not pick a disabled option and should close on the scrim without a change", () => {
  const select = { id: "sl", kind: "select", label: "Letter", items, bind: "sl_v", events: { change: [flag("sl_changed")] } } as unknown as Node;
  const rendered = render_nodes([select, probe("sl_v"), seen("sl_changed")], {});
  const opened = tap_at(rendered.driver, rendered.frame, "sl.trigger", 0.5);
  expect(find_node({ ...rendered, frame: opened }, "sl.hit.2")?.interaction.enabled).toBe(false);
  const dismissed = tap_at(rendered.driver, opened, "sl.scrim", 0.02, 0.02);
  expect(has(dismissed, "sl.popup")).toBe(false);
  expect(has(dismissed, "seen_sl_changed")).toBe(false);
  expect(value_of(dismissed, "sl_v")).not.toBe("c");
 });
 it("should show a controlled select value, a readonly select without trigger and a disabled one greyed", () => {
  const bound = { id: "sl", kind: "select", label: "Letter", items, bindings: { value: "screen.sel_ext ?? 'a'" } } as unknown as Node;
  expect(has(render_node(bound, { state_defaults: { sel_ext: "b" } }).frame, "sl.value_text.1")).toBe(true);
  expect(has(render_node(bound, { state_defaults: { sel_ext: "b" } }).frame, "sl.value_text.0")).toBe(false);
  expect(has(render_node({ ...bound, bindings: {}, readonly: true } as Node).frame, "sl.trigger")).toBe(false);
  expect(find_node(render_node({ id: "sl", kind: "select", label: "Letter", items, disabled: true } as unknown as Node), "sl.trigger")?.interaction.enabled).toBe(false);
 });
 it("should change the field look with the variant and pin the list with the placement", () => {
  const style = (extra: Record<string, unknown>): string => JSON.stringify(find_node(render_node({ id: "sl", kind: "select", label: "Letter", items, ...extra } as unknown as Node), "sl.field")?.style);
  expect(style({ variant: "outlined" })).not.toBe(style({ variant: "filled" }));
  expect(style({ variant: "plain" })).not.toBe(style({ variant: "filled" }));
  const panel_y = (placement: string): number => find_node(render_node({ id: "sl", kind: "select", label: "Letter", items, open: true, placement } as unknown as Node), "sl.panel")!.bounds.y;
  expect(panel_y("top")).toBeLessThan(panel_y("center"));
  expect(panel_y("center")).toBeLessThan(panel_y("bottom"));
 });
 it("should choose in a listbox, highlight the choice and raise change", () => {
  const list = { id: "lb", kind: "listbox", label: "Letter", items, bind: "lb_v", initial: "a", events: { change: [flag("lb_changed")] } } as unknown as Node;
  const rendered = render_nodes([list, probe("lb_v"), seen("lb_changed")], {});
  expect(has(rendered.frame, "lb.highlight.0")).toBe(true);
  expect(has(rendered.frame, "lb.highlight.1")).toBe(false);
  const picked = tap_at(rendered.driver, rendered.frame, "lb.hit.1", 0.5);
  expect(value_of(picked, "lb_v")).toBe("b");
  expect(has(picked, "lb.highlight.1")).toBe(true);
  expect(has(picked, "lb.highlight.0")).toBe(false);
  expect(has(picked, "seen_lb_changed")).toBe(true);
  expect(find_node({ ...rendered, frame: picked }, "lb.hit.2")?.interaction.enabled).toBe(false);
 });
 it("should cap the height of a long listbox so it scrolls instead of pushing content away", () => {
  const many = Array.from({ length: 16 }, (_, i) => ({ key: `k${i}`, text: `Option ${i + 1}` }));
  const small = find_node(render_node({ id: "lb", kind: "listbox", label: "L", items: many, list_height: "small" } as unknown as Node, { viewport: "desktop" }), "lb.list")!.bounds.height;
  const large = find_node(render_node({ id: "lb", kind: "listbox", label: "L", items: many, list_height: "large" } as unknown as Node, { viewport: "desktop" }), "lb.list")!.bounds.height;
  expect(small).toBeLessThanOrEqual(120);
  expect(large).toBeLessThanOrEqual(280);
  expect(large).toBeGreaterThan(small);
 });
 for (const kind of ["menu", "dropdown_button"] as const) {
  it(`should run a ${kind} command through the single select event and store its key`, () => {
   const node = { id: "mn", kind, [kind === "menu" ? "title" : "label"]: "Actions", items, bind: "mn_v", events: { select: [flag("mn_selected")] } } as unknown as Node;
   const rendered = render_nodes([node, probe("mn_v"), seen("mn_selected")], {});
   const opened = tap_at(rendered.driver, rendered.frame, "mn.trigger", 0.5);
   expect(has(opened, "mn.popup")).toBe(true);
   const picked = tap_at(rendered.driver, opened, "mn.hit.1", 0.5);
   expect(value_of(picked, "mn_v")).toBe("b");
   expect(has(picked, "mn.popup")).toBe(false);
   expect(has(picked, "seen_mn_selected")).toBe(true);
  });
  it(`should keep the ${kind} trigger inert while loading or disabled`, () => {
   for (const extra of [{ loading: true }, { disabled: true }]) {
    const node = { id: "mn", kind, [kind === "menu" ? "title" : "label"]: "Actions", items, ...extra } as unknown as Node;
    expect(find_node(render_node(node), "mn.trigger")?.interaction.enabled).toBe(false);
   }
  });
 }
 it("should change the dropdown_button look with the variant and show a caret in its label", () => {
  const trigger = (extra: Record<string, unknown>) => find_node(render_node({ id: "db", kind: "dropdown_button", label: "Export", items, ...extra } as unknown as Node), "db.trigger")!;
  expect(trigger({}).text).toContain("Export");
  expect(trigger({ variant: "outlined" }).style.background).not.toBe(trigger({ variant: "filled" }).style.background);
  expect(trigger({ width: "fill" }).bounds.width).toBeGreaterThan(trigger({ width: "auto" }).bounds.width);
 });
});

/** Press the Enter key as a host keyboard would. */
const press_enter = (driver: Driver): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "key", source: "keyboard", key: "Enter", modifiers: [], pressed: true, timestamp: driver.now + 1, repeat: false } as never } as Input));
/** Type text into the focused text input as a host keyboard would, then press Enter. */
const type_text = (driver: Driver, text: string): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "text", source: "keyboard", timestamp: driver.now + 1, repeat: false, text, edit_mode: "replace" } as never } as Input));

describe("input batch: combobox", () => {
 const items = [{ key: "a", text: "Alpha" }, { key: "b", text: "Beta" }];
 it("should lay out the open panel with entry and suggestions everywhere", () => {
  for (const which of ["minimal", "complete"] as const) expect(matrix_problems({ ...example_node("combobox", which), open: true } as Node, { expect_text: true })).toEqual([]);
 });
 it("should copy a picked suggestion into the field and raise change", () => {
  const box = { id: "cb", kind: "combobox", label: "Name", items, bind: "cb_v", placeholder: "Empty", events: { change: [flag("cb_changed")] } } as unknown as Node;
  const rendered = render_nodes([box, probe("cb_v"), seen("cb_changed")], {});
  expect(find_node(rendered, "cb.placeholder")?.text).toBe("Empty");
  const opened = tap_at(rendered.driver, rendered.frame, "cb.trigger", 0.5);
  expect(has(opened, "cb.popup")).toBe(true);
  const picked = tap_at(rendered.driver, opened, "cb.hit.1", 0.5);
  expect(value_of(picked, "cb_v")).toBe("Beta");
  expect(text_of(picked, "cb.value_text")).toBe("Beta");
  expect(has(picked, "cb.popup")).toBe(false);
  expect(has(picked, "cb.placeholder")).toBe(false);
  expect(has(picked, "seen_cb_changed")).toBe(true);
 });
 it("should take typed text on Enter in the entry and close the panel", () => {
  const box = { id: "cb", kind: "combobox", label: "Name", items, bind: "cb_v", events: { change: [flag("cb_changed")] } } as unknown as Node;
  const rendered = render_nodes([box, probe("cb_v"), seen("cb_changed")], {});
  const opened = tap_at(rendered.driver, rendered.frame, "cb.trigger", 0.5);
  tap_at(rendered.driver, opened, "cb.entry", 0.5);
  type_text(rendered.driver, "Custom value");
  const done = activate(rendered.driver);
  expect(value_of(done, "cb_v")).toBe("Custom value");
  expect(text_of(done, "cb.value_text")).toBe("Custom value");
  expect(has(done, "cb.popup")).toBe(false);
  expect(has(done, "seen_cb_changed")).toBe(true);
 });
 it("should start with the initial text and show a controlled value", () => {
  expect(text_of(render_node({ id: "cb", kind: "combobox", label: "Name", items, initial: "Seed" } as unknown as Node).frame, "cb.value_text")).toBe("Seed");
  const bound = { id: "cb", kind: "combobox", label: "Name", items, bindings: { value: "screen.cb_ext ?? 'x'" } } as unknown as Node;
  expect(text_of(render_node(bound, { state_defaults: { cb_ext: "From outside" } }).frame, "cb.value_text")).toBe("From outside");
  expect(has(render_node({ id: "cb", kind: "combobox", label: "Name", items, readonly: true } as unknown as Node).frame, "cb.trigger")).toBe(false);
 });
});

describe("input batch: text fields", () => {
 it("should commit typed text of a search_input on Enter and raise submit", () => {
  const node = { id: "se", kind: "search_input", label: "Search", placeholder: "Find", bind: "se_v", events: { submit: [flag("se_submitted")] } } as unknown as Node;
  const rendered = render_nodes([node, probe("se_v"), seen("se_submitted")], {});
  expect(find_node(rendered, "se.entry")?.placeholder).toBe("Find");
  tap_at(rendered.driver, rendered.frame, "se.entry", 0.5);
  type_text(rendered.driver, "bracket");
  const done = press_enter(rendered.driver);
  expect(value_of(done, "se_v")).toBe("bracket");
  expect(has(done, "seen_se_submitted")).toBe(true);
 });
 it("should show initial and controlled text and refuse edits when readonly or disabled", () => {
  expect(find_node(render_node({ id: "se", kind: "search_input", label: "Search", initial: "seed" } as unknown as Node), "se.entry")?.value).toBe("seed");
  const bound = { id: "se", kind: "search_input", label: "Search", bindings: { value: "screen.q ?? ''" } } as unknown as Node;
  expect(find_node(render_node(bound, { state_defaults: { q: "outside" } }), "se.entry")?.value).toBe("outside");
  expect(find_node(render_node({ id: "se", kind: "search_input", label: "Search", readonly: true } as unknown as Node), "se.entry")?.interaction.enabled).toBe(false);
  expect(find_node(render_node({ id: "se", kind: "search_input", label: "Search", disabled: true } as unknown as Node), "se.entry")?.interaction.enabled).toBe(false);
  expect(has(render_node({ id: "se", kind: "search_input", label: "Search", icon: "icons/scan.png" } as unknown as Node).frame, "se.icon")).toBe(true);
 });
 it("should change the search_input frame with the variant", () => {
  const style = (variant: string): string => JSON.stringify(find_node(render_node({ id: "se", kind: "search_input", label: "Search", variant } as unknown as Node), "se.field")?.style);
  expect(style("outlined")).not.toBe(style("filled"));
  expect(style("plain")).not.toBe(style("filled"));
 });
 it("should commit textarea text, count characters and grow with rows", () => {
  const node = { id: "ta", kind: "textarea", label: "Note", bind: "ta_v", max_length: 50, show_counter: true, events: { change: [flag("ta_changed")] } } as unknown as Node;
  const rendered = render_nodes([node, probe("ta_v"), seen("ta_changed")], {});
  expect(text_of(rendered.frame, "ta.counter")).toBe("0 / 50");
  tap_at(rendered.driver, rendered.frame, "ta.entry", 0.5);
  type_text(rendered.driver, "Fixture at X20");
  const done = activate(rendered.driver);
  expect(value_of(done, "ta_v")).toBe("Fixture at X20");
  expect(text_of(done, "ta.counter")).toBe("14 / 50");
  expect(has(done, "seen_ta_changed")).toBe(true);
  const height = (rows: string): number => find_node(render_node({ id: "ta", kind: "textarea", label: "Note", rows } as unknown as Node), "ta.field")!.bounds.height;
  expect(height("tall")).toBeGreaterThan(height("medium"));
  expect(height("medium")).toBeGreaterThan(height("short"));
  expect(has(render_node({ id: "ta", kind: "textarea", label: "Note" } as unknown as Node).frame, "ta.counter")).toBe(false);
 });
});

describe("input batch: keyboard", () => {
 const kb = { id: "kb", kind: "keyboard", label: "Name", bind: "kb_v", events: { key: [flag("kb_key")], submit: [flag("kb_sent")] } } as unknown as Node;
 const press = (driver: Driver, f: RenderFrame, id: string): RenderFrame => tap_at(driver, f, id, 0.5);
 it("should append typed characters, honor Shift once and rebuild the text on backspace", () => {
  const rendered = render_nodes([kb, probe("kb_v"), seen("kb_key")], { viewport: "desktop" });
  let f = press(rendered.driver, rendered.frame, "kb.key2.0");
  expect(value_of(f, "kb_v")).toBe("q");
  f = press(rendered.driver, f, "kb.key2.1");
  expect(value_of(f, "kb_v")).toBe("qw");
  expect(has(f, "seen_kb_key")).toBe(true);
  f = press(rendered.driver, f, "kb.shift_key");
  expect(text_of(f, "kb.shift_key")).toBe("ABC");
  expect(text_of(f, "kb.key2.2")).toBe("E");
  f = press(rendered.driver, f, "kb.key2.2");
  expect(value_of(f, "kb_v")).toBe("qwE");
  expect(text_of(f, "kb.shift_key")).toBe("abc");
  f = press(rendered.driver, f, "kb.space_key");
  expect(value_of(f, "kb_v")).toBe("qwE ");
  f = press(rendered.driver, f, "kb.back_key");
  expect(value_of(f, "kb_v")).toBe("qwE");
  f = press(rendered.driver, f, "kb.back_key");
  f = press(rendered.driver, f, "kb.back_key");
  f = press(rendered.driver, f, "kb.back_key");
  expect(value_of(f, "kb_v")).toBe("");
  expect(text_of(f, "kb.display_text")).toBe("");
 });
 it("should stop at max_length and raise submit from the OK key", () => {
  const short = { ...kb, max_length: 2 } as unknown as Node;
  const rendered = render_nodes([short, probe("kb_v"), seen("kb_sent")], { viewport: "desktop" });
  let f = rendered.frame;
  for (const key of ["kb.key2.0", "kb.key2.1", "kb.key2.2"]) f = press(rendered.driver, f, key);
  expect(value_of(f, "kb_v")).toBe("qw");
  f = press(rendered.driver, f, "kb.ok_key");
  expect(has(f, "seen_kb_sent")).toBe(true);
 });
 it("should show digits with their symbols on Shift, accept replaced rows and a start text", () => {
  const rendered = render_nodes([{ ...kb, initial: "ab" } as unknown as Node, probe("kb_v")], { viewport: "desktop" });
  expect(text_of(rendered.frame, "kb.display_text")).toBe("ab");
  let f = press(rendered.driver, rendered.frame, "kb.shift_key");
  f = press(rendered.driver, f, "kb.key1.0");
  expect(value_of(f, "kb_v")).toBe("ab!");
  const custom = render_node({ id: "kb", kind: "keyboard", label: "Hex", row1: [{ key: "A", text: "A" }, { key: "B", text: "B" }], row2: [], row3: [], row4: [], show_display: false } as unknown as Node, { viewport: "desktop" });
  expect(has(custom.frame, "kb.key1.1")).toBe(true);
  expect(has(custom.frame, "kb.key2.0")).toBe(false);
  expect(has(custom.frame, "kb.display_text")).toBe(false);
 });
 it("should follow a controlled value and refuse input while disabled", () => {
  const bound = { id: "kb", kind: "keyboard", label: "Name", bindings: { value: "screen.kb_ext ?? ''" } } as unknown as Node;
  expect(text_of(render_node(bound, { state_defaults: { kb_ext: "hello" } }).frame, "kb.display_text")).toBe("hello");
  expect(find_node(render_node({ ...kb, disabled: true } as unknown as Node), "kb.key2.0")?.interaction.enabled).toBe(false);
 });
});

describe("input batch: numeric_keypad and pin_input", () => {
 const press = (driver: Driver, f: RenderFrame, id: string): RenderFrame => tap_at(driver, f, id, 0.5);
 const keys = (driver: Driver, f: RenderFrame, base: string, ids: readonly string[]): RenderFrame => ids.reduce((current, id) => press(driver, current, `${base}.${id}`), f);
 const pad = (extra: Record<string, unknown> = {}): Node => ({ id: "np", kind: "numeric_keypad", label: "Feed", bind: "np_v", events: { change: [flag("np_changed")], submit: [flag("np_sent")] }, ...extra }) as unknown as Node;
 it("should build a whole number digit by digit and let Delete and Clear take digits away", () => {
  const r = render_nodes([pad(), probe("np_v"), seen("np_changed")], { viewport: "desktop" });
  let f = keys(r.driver, r.frame, "np", ["key1.0", "key2.1", "zero_key"]);
  expect(value_of(f, "np_v")).toBe("750");
  expect(text_of(f, "np.display_text")).toBe("750");
  expect(has(f, "seen_np_changed")).toBe(true);
  f = press(r.driver, f, "np.back_key");
  expect(value_of(f, "np_v")).toBe("75");
  f = press(r.driver, f, "np.clear_key");
  expect(value_of(f, "np_v")).toBe("0");
 });
 it("should stop at max_digits and have no decimal point or sign key unless asked", () => {
  const r = render_nodes([pad({ max_digits: 2 }), probe("np_v")], { viewport: "desktop" });
  const f = keys(r.driver, r.frame, "np", ["key1.0", "key1.1", "key1.2"]);
  expect(value_of(f, "np_v")).toBe("78");
  expect(has(f, "np.dot_key")).toBe(false);
  expect(has(f, "np.sign_key")).toBe(false);
 });
 it("should type fractional digits after the point up to decimals and delete them again", () => {
  const r = render_nodes([pad({ decimals: 2 }), probe("np_v")], { viewport: "desktop" });
  let f = keys(r.driver, r.frame, "np", ["key3.0", "dot_key"]);
  expect(text_of(f, "np.display_text")).toBe("1.");
  f = keys(r.driver, f, "np", ["key2.1", "key1.2", "key1.0"]);
  expect(value_of(f, "np_v")).toBe("1.59");
  f = press(r.driver, f, "np.back_key");
  expect(value_of(f, "np_v")).toBe("1.5");
  f = press(r.driver, f, "np.back_key");
  f = press(r.driver, f, "np.back_key");
  expect(text_of(f, "np.display_text")).toBe("1");
 });
 it("should flip the sign, show a pending minus and clamp into min and max on OK", () => {
  const r = render_nodes([pad({ allow_negative: true, min: -50, max: 50 }), probe("np_v"), seen("np_sent")], { viewport: "desktop" });
  let f = press(r.driver, r.frame, "np.sign_key");
  expect(text_of(f, "np.display_text")).toBe("-0");
  f = keys(r.driver, f, "np", ["key1.0", "key1.1"]);
  expect(value_of(f, "np_v")).toBe("-78");
  f = press(r.driver, f, "np.ok_key");
  expect(value_of(f, "np_v")).toBe("-50");
  expect(has(f, "seen_np_sent")).toBe(true);
 });
 it("should show the unit, hide the display on request and follow a controlled value", () => {
  const r = render_node(pad({ unit: " mm", initial: 12 }), { viewport: "desktop" });
  expect(text_of(r.frame, "np.display_text")).toBe("12 mm");
  expect(has(render_node(pad({ show_display: false })).frame, "np.display")).toBe(false);
  const bound = { id: "np", kind: "numeric_keypad", label: "Feed", bindings: { value: "screen.np_ext ?? 0" } } as unknown as Node;
  expect(text_of(render_node(bound, { state_defaults: { np_ext: 42 } }).frame, "np.display_text")).toBe("42");
  expect(find_node(render_node(pad({ disabled: true })), "np.key1.0")?.interaction.enabled).toBe(false);
 });
 const pin = (extra: Record<string, unknown> = {}): Node => ({ id: "pn", kind: "pin_input", label: "Code", bind: "pn_v", events: { change: [flag("pn_changed")], submit: [flag("pn_sent")] }, ...extra }) as unknown as Node;
 it("should keep leading zeros, mask the digits and stop at the length", () => {
  const r = render_nodes([pin(), probe("pn_v"), seen("pn_changed")], { viewport: "desktop" });
  expect(text_of(r.frame, "pn.cells")).toBe("_ _ _ _ ");
  let f = keys(r.driver, r.frame, "pn", ["zero_key", "zero_key", "key3.0"]);
  expect(value_of(f, "pn_v")).toBe("001");
  expect(text_of(f, "pn.cells")).toBe("* * * _ ");
  f = keys(r.driver, f, "pn", ["key1.0", "key1.1"]);
  expect(value_of(f, "pn_v")).toBe("0017");
  expect(has(f, "seen_pn_changed")).toBe(true);
 });
 it("should enable OK only for a full code, delete digits and raise submit", () => {
  const r = render_nodes([pin({ length: 3 }), probe("pn_v"), seen("pn_sent")], { viewport: "desktop" });
  let f = keys(r.driver, r.frame, "pn", ["key3.0", "key3.1"]);
  expect(find_node(render_node(pin({ initial: "12" })), "pn.ok_key")?.interaction.enabled).toBe(false);
  f = press(r.driver, f, "pn.ok_key");
  expect(has(f, "seen_pn_sent")).toBe(false);
  f = press(r.driver, f, "pn.key3.2");
  expect(value_of(f, "pn_v")).toBe("123");
  f = press(r.driver, f, "pn.ok_key");
  expect(has(f, "seen_pn_sent")).toBe(true);
  f = press(r.driver, f, "pn.back_key");
  expect(value_of(f, "pn_v")).toBe("12");
  f = press(r.driver, f, "pn.clear_key");
  expect(value_of(f, "pn_v")).toBe("");
 });
 it("should reveal digits when asked and follow a controlled code", () => {
  expect(text_of(render_node(pin({ reveal: true, initial: "42" })).frame, "pn.cells")).toBe("4 2 _ _ ");
  const bound = { id: "pn", kind: "pin_input", label: "Code", bindings: { value: "screen.pn_ext ?? ''" } } as unknown as Node;
  expect(text_of(render_node(bound, { state_defaults: { pn_ext: "99" } }).frame, "pn.cells")).toBe("* * _ _ ");
 });
});

describe("input batch: password_input", () => {
 const press = (driver: Driver, f: RenderFrame, id: string): RenderFrame => tap_at(driver, f, id, 0.5);
 const field = (extra: Record<string, unknown> = {}): Node => ({ id: "pw", kind: "password_input", label: "Key", bind: "pw_v", open_key: "pw_open", events: { change: [flag("pw_changed")], submit: [flag("pw_sent")], close: [flag("pw_closed")] }, ...extra }) as unknown as Node;
 it("should open the keyboard from the field, mask what is typed and keep it closed until asked", () => {
  const r = render_nodes([field(), probe("pw_v"), probe("pw_open"), seen("pw_changed")], { viewport: "desktop" });
  expect(has(r.frame, "pw.popup")).toBe(false);
  let f = press(r.driver, r.frame, "pw.trigger");
  expect(value_of(f, "pw_open")).toBe("true");
  f = press(r.driver, f, "pw.keys.key2.0");
  f = press(r.driver, f, "pw.keys.key2.1");
  expect(value_of(f, "pw_v")).toBe("qw");
  expect(text_of(f, "pw.value_text")).toBe("**");
  expect(has(f, "seen_pw_changed")).toBe(true);
 });
 it("should store the text, close the overlay and raise submit and close from the OK key", () => {
  const r = render_nodes([field({ initial: "ab" }), probe("pw_v"), probe("pw_open"), seen("pw_sent"), seen("pw_closed")], { viewport: "desktop" });
  let f = press(r.driver, r.frame, "pw.trigger");
  f = press(r.driver, f, "pw.keys.key2.0");
  f = press(r.driver, f, "pw.keys.ok_key");
  expect(value_of(f, "pw_open")).toBe("false");
  expect(value_of(f, "pw_v")).toBe("abq");
  expect(has(f, "seen_pw_sent")).toBe(true);
  expect(has(f, "seen_pw_closed")).toBe(true);
 });
 it("should reveal and hide the text with the Show key and honor reveal and show_toggle", () => {
  const r = render_nodes([field({ initial: "abc" })], { viewport: "desktop" });
  expect(text_of(r.frame, "pw.value_text")).toBe("***");
  expect(text_of(r.frame, "pw.reveal_key")).toBe("Show");
  let f = press(r.driver, r.frame, "pw.reveal_key");
  expect(text_of(f, "pw.value_text")).toBe("abc");
  expect(text_of(f, "pw.reveal_key")).toBe("Hide");
  f = press(r.driver, f, "pw.reveal_key");
  expect(text_of(f, "pw.value_text")).toBe("***");
  expect(text_of(render_node(field({ initial: "abc", reveal: true })).frame, "pw.value_text")).toBe("abc");
  expect(has(render_node(field({ show_toggle: false })).frame, "pw.reveal_key")).toBe(false);
 });
 it("should show the placeholder while empty, follow a controlled value and refuse edits when readonly or disabled", () => {
  const empty = render_node(field({ placeholder: "Tap here" })).frame;
  expect(has(empty, "pw.value_text")).toBe(false);
  expect(text_of(empty, "pw.placeholder")).toBe("Tap here");
  const bound = { id: "pw", kind: "password_input", label: "Key", bindings: { value: "screen.pw_ext ?? ''" } } as unknown as Node;
  expect(text_of(render_node(bound, { state_defaults: { pw_ext: "xyz" } }).frame, "pw.value_text")).toBe("***");
  expect(has(render_node(field({ readonly: true })).frame, "pw.trigger")).toBe(false);
  expect(find_node(render_node(field({ disabled: true })), "pw.trigger")?.interaction.enabled).toBe(false);
 });
});

describe("input batch: tag_input", () => {
 const tags = (extra: Record<string, unknown> = {}): Node => ({ id: "tg", kind: "tag_input", label: "Tags", bind: "tg_v", events: { change: [flag("tg_changed")], add: [flag("tg_added")], remove: [flag("tg_removed")] }, ...extra }) as unknown as Node;
 const enter_tag = (driver: Driver, f: RenderFrame, text: string): RenderFrame => {
  tap_at(driver, f, "tg.entry", 0.5);
  type_text(driver, text);
  return press_enter(driver);
 };
 it("should add typed tags in order, join them under the bind key and raise add and change", () => {
  const r = render_nodes([tags(), probe("tg_v"), probe("tg_v_1"), seen("tg_added"), seen("tg_changed")], {});
  expect(has(r.frame, "tg.chip1")).toBe(false);
  let f = enter_tag(r.driver, r.frame, "steel");
  expect(text_of(f, "tg.chip_text1")).toBe("steel");
  expect(value_of(f, "tg_v_1")).toBe("steel");
  f = enter_tag(r.driver, f, "brass");
  expect(text_of(f, "tg.chip_text2")).toBe("brass");
  expect(value_of(f, "tg_v")).toBe("steel,brass,");
  expect(has(f, "seen_tg_added")).toBe(true);
  expect(has(f, "seen_tg_changed")).toBe(true);
 });
 it("should ignore duplicates and stop at max_tags", () => {
  const r = render_nodes([tags({ max_tags: 2 }), probe("tg_v")], {});
  let f = enter_tag(r.driver, r.frame, "a");
  f = enter_tag(r.driver, f, "a");
  f = enter_tag(r.driver, f, "b");
  f = enter_tag(r.driver, f, "c");
  expect(value_of(f, "tg_v")).toBe("a,b,");
  expect(has(f, "tg.chip3")).toBe(false);
 });
 it("should remove a tag with its x key, free the place for the next tag and raise remove", () => {
  const r = render_nodes([tags({ tag1: "x1", tag2: "x2" }), probe("tg_v"), seen("tg_removed")], {});
  expect(text_of(r.frame, "tg.chip_text1")).toBe("x1");
  let f = tap_at(r.driver, r.frame, "tg.remove_key1", 0.5);
  expect(has(f, "tg.chip1")).toBe(false);
  expect(value_of(f, "tg_v")).toBe("x2,");
  expect(has(f, "seen_tg_removed")).toBe(true);
  f = enter_tag(r.driver, f, "z");
  expect(text_of(f, "tg.chip_text1")).toBe("z");
  expect(value_of(f, "tg_v")).toBe("z,x2,");
 });
 it("should hide the entry and the x keys when readonly and ignore taps when disabled", () => {
  const ro = render_node(tags({ readonly: true, tag1: "x1" })).frame;
  expect(has(ro, "tg.entry")).toBe(false);
  expect(has(ro, "tg.remove_key1")).toBe(false);
  expect(has(ro, "tg.chip1")).toBe(true);
  expect(find_node(render_node(tags({ disabled: true, tag1: "x1" })), "tg.remove_key1")?.interaction.enabled).toBe(false);
 });
});

describe("input batch: color_picker", () => {
 const cp = (extra: Record<string, unknown> = {}): Node => ({ id: "cp", kind: "color_picker", label: "LED", bind: "cp_c", events: { change: [flag("cp_changed")], commit: [flag("cp_committed")] }, ...extra }) as unknown as Node;
 const probes = [probe("cp_c"), probe("cp_c_h"), probe("cp_c_s"), probe("cp_c_v")];
 /** Canvas size of the medium picker in the test: field 114 px high, 6 px gap, 24 px strip (rect viewport, width 304). */
 const at_xy = (driver: Driver, f: RenderFrame, x: number, y: number): RenderFrame => {
  const box = f.nodes.find(n => n.id === "cp")!.bounds;
  pointer(driver, "pointer_down", box.x + x, box.y + y);
  return pointer(driver, "pointer_up", box.x + x, box.y + y);
 };
 const unpack = (f: RenderFrame): number[] => { const n = Number(value_of(f, "cp_c")); return [Math.floor(n / 65536), Math.floor(n / 256) % 256, n % 256]; };
 it("should pick saturation and brightness from the field and hue from the strip", () => {
  const r = render_nodes([cp(), ...probes, seen("cp_changed"), seen("cp_committed")], {});
  let f = at_xy(r.driver, r.frame, 303.5, 0.5);
  expect(value_of(f, "cp_c_s")).toBe("100");
  expect(value_of(f, "cp_c_v")).toBe("100");
  expect(value_of(f, "cp_c_h")).toBe("210");
  f = at_xy(r.driver, f, 0, 132);
  expect(value_of(f, "cp_c_h")).toBe("0");
  expect(unpack(f)).toEqual([255, 0, 0]);
  f = at_xy(r.driver, f, 152, 132);
  expect(value_of(f, "cp_c_h")).toBe("180");
  expect(unpack(f)).toEqual([0, 255, 255]);
  f = at_xy(r.driver, f, 0, 114);
  expect(value_of(f, "cp_c_s")).toBe("0");
  expect(value_of(f, "cp_c_v")).toBe("0");
  expect(unpack(f)).toEqual([0, 0, 0]);
  expect(has(f, "seen_cp_changed")).toBe(true);
  expect(has(f, "seen_cp_committed")).toBe(true);
 });
 it("should keep a drag in the area it started in and ignore a touch below the strip", () => {
  const r = render_nodes([cp(), ...probes], {});
  const box = r.frame.nodes.find(n => n.id === "cp")!.bounds;
  pointer(r.driver, "pointer_down", box.x + 76, box.y + 132);
  pointer(r.driver, "pointer_move", box.x + 228, box.y + 20);
  const f = pointer(r.driver, "pointer_up", box.x + 228, box.y + 20);
  expect(value_of(f, "cp_c_h")).toBe("270");
  expect(value_of(f, "cp_c_s")).toBe("80");
  expect(value_of(f, "cp_c_v")).toBe("90");
  const below = at_xy(r.driver, f, 100, 160);
  expect(value_of(below, "cp_c_h")).toBe("270");
 });
 it("should change the active quantity with the encoder and switch it with Enter, not with a tap", () => {
  const r = render_nodes([cp(), ...probes], { initial_focus: "cp" });
  let f = adjust(r.driver, 2);
  expect(value_of(f, "cp_c_h")).toBe("220");
  f = activate(r.driver);
  f = adjust(r.driver, 1);
  expect(value_of(f, "cp_c_s")).toBe("85");
  expect(value_of(f, "cp_c_h")).toBe("220");
  f = activate(r.driver);
  f = adjust(r.driver, -2);
  expect(value_of(f, "cp_c_v")).toBe("80");
  f = at_xy(r.driver, f, 0, 132);
  f = adjust(r.driver, 1);
  expect(value_of(f, "cp_c_v")).toBe("85");
  expect(value_of(f, "cp_c_h")).toBe("0");
  f = activate(r.driver);
  f = adjust(r.driver, -1);
  expect(value_of(f, "cp_c_h")).toBe("355");
 });
 it("should print the hex code, follow controlled values and refuse input while disabled", () => {
  const hex = (extra: Record<string, unknown>): string[] => texts_of(render_node(cp(extra)), "cp");
  expect(hex({ initial_hue: 0, initial_saturation: 100, initial_brightness: 100 })).toContain("#ff0000");
  expect(hex({ initial_hue: 120, initial_saturation: 100, initial_brightness: 50 })).toContain("#008000");
  expect(texts_of(render_node({ id: "cp", kind: "color_picker", label: "LED", bindings: { hue: "screen.h_ext ?? 240" }, initial_saturation: 100, initial_brightness: 100 } as unknown as Node), "cp")).toContain("#0000ff");
  expect(hex({ show_value: false })).toEqual([]);
  expect(find_node(render_node(cp({ disabled: true })), "cp")?.interaction.enabled).toBe(false);
  const draw = (extra: Record<string, unknown>): string => JSON.stringify(draw_of(render_node(cp(extra)), "cp"));
  expect(draw({ variant: "outlined" })).not.toBe(draw({ variant: "filled" }));
  expect(draw({ initial_hue: 0 })).not.toBe(draw({ initial_hue: 120 }));
 });
});

describe("input batch: time_picker", () => {
 const tp = (extra: Record<string, unknown> = {}): Node => ({ id: "tp", kind: "time_picker", label: "Start", bind: "tp_t", events: { change: [flag("tp_changed")], commit: [flag("tp_committed")] }, ...extra }) as unknown as Node;
 const at_xy = (driver: Driver, f: RenderFrame, x: number, y: number): RenderFrame => {
  const box = f.nodes.find(n => n.id === "tp")!.bounds;
  pointer(driver, "pointer_down", box.x + x, box.y + y);
  return pointer(driver, "pointer_up", box.x + x, box.y + y);
 };
 /** Tap the dial at `degrees` clockwise from 12 o'clock and `radius` px from the center (small size on the rect screen: center 152,114). */
 const dial = (driver: Driver, f: RenderFrame, degrees: number, radius = 66): RenderFrame => at_xy(driver, f, 152 + radius * Math.sin((degrees * Math.PI) / 180), 114 - radius * Math.cos((degrees * Math.PI) / 180));
 it("should pick the hour first and then the minutes from the dial, keeping the other field", () => {
  const r = render_nodes([tp(), probe("tp_t"), seen("tp_changed"), seen("tp_committed")], {});
  let f = dial(r.driver, r.frame, 90);
  expect(value_of(f, "tp_t")).toBe("180");
  expect(has(f, "seen_tp_changed")).toBe(true);
  expect(has(f, "seen_tp_committed")).toBe(true);
  f = dial(r.driver, f, 180);
  expect(value_of(f, "tp_t")).toBe("210");
  f = at_xy(r.driver, f, 100, 10);
  f = dial(r.driver, f, 270);
  expect(value_of(f, "tp_t")).toBe("570");
 });
 it("should switch the half of the day from the AM and PM label and show it in the header", () => {
  const r = render_nodes([tp(), probe("tp_t")], {});
  expect(JSON.stringify(draw_of(r, "tp"))).toContain('"text":"AM"');
  let f = at_xy(r.driver, r.frame, 300, 10);
  expect(value_of(f, "tp_t")).toBe("1200");
  f = at_xy(r.driver, f, 300, 10);
  expect(value_of(f, "tp_t")).toBe("480");
  expect(JSON.stringify(draw_of(render_node(tp({ initial: 1200 })), "tp"))).toContain('"text":"PM"');
 });
 it("should use an inner ring for 13 to 23 and 00 in 24 hour format and keep the PM half in 12 hour format", () => {
  const r = render_nodes([tp({ hour24: true }), probe("tp_t")], {});
  expect(value_of(dial(r.driver, r.frame, 90, 66), "tp_t")).toBe("180");
  const r2 = render_nodes([tp({ hour24: true }), probe("tp_t")], {});
  expect(value_of(dial(r2.driver, r2.frame, 90, 36), "tp_t")).toBe("900");
  const r3 = render_nodes([tp({ hour24: true }), probe("tp_t")], {});
  expect(value_of(dial(r3.driver, r3.frame, 0, 66), "tp_t")).toBe("720");
  const r4 = render_nodes([tp({ hour24: true }), probe("tp_t")], {});
  expect(value_of(dial(r4.driver, r4.frame, 0, 36), "tp_t")).toBe("0");
  expect(JSON.stringify(draw_of(render_node(tp({ hour24: true })), "tp"))).not.toContain('"text":"AM"');
  const r5 = render_nodes([tp({ initial: 1200 }), probe("tp_t")], {});
  expect(value_of(dial(r5.driver, r5.frame, 90), "tp_t")).toBe("900");
 });
 it("should follow a drag live and snap the minutes to minute_step", () => {
  const r = render_nodes([tp({ minute_step: 15 }), probe("tp_t")], {});
  const box = r.frame.nodes.find(n => n.id === "tp")!.bounds;
  pointer(r.driver, "pointer_down", box.x + 152 + 66, box.y + 114);
  let f = pointer(r.driver, "pointer_move", box.x + 152, box.y + 114 + 66);
  expect(value_of(f, "tp_t")).toBe("360");
  f = pointer(r.driver, "pointer_up", box.x + 152, box.y + 114 + 66);
  f = dial(r.driver, f, 100);
  expect(value_of(f, "tp_t")).toBe("375");
 });
 it("should step hours and minutes with the encoder, wrap around midnight and switch with Enter", () => {
  const r = render_nodes([tp({ initial: 1430, minute_step: 5 }), probe("tp_t")], { initial_focus: "tp" });
  let f = adjust(r.driver, 1);
  expect(value_of(f, "tp_t")).toBe("50");
  f = activate(r.driver);
  f = adjust(r.driver, 3);
  expect(value_of(f, "tp_t")).toBe("5");
  f = adjust(r.driver, -4);
  expect(value_of(f, "tp_t")).toBe("45");
 });
 it("should show the header digits, follow a controlled value and refuse input while disabled", () => {
  const text_items = (extra: Record<string, unknown>): string => JSON.stringify(draw_of(render_node(tp(extra)), "tp"));
  expect(text_items({ initial: 1065, hour24: true })).toContain('"text":"17"');
  expect(text_items({ initial: 1065, hour24: true })).toContain('"text":"45"');
  expect(text_items({ initial: 1065 })).toContain('"text":"05"');
  const bound = { id: "tp", kind: "time_picker", label: "Start", bindings: { value: "screen.t_ext ?? 90" } } as unknown as Node;
  expect(JSON.stringify(draw_of(render_node(bound, { state_defaults: { t_ext: 90 } }), "tp"))).toContain('"text":"30"');
  expect(find_node(render_node(tp({ disabled: true })), "tp")?.interaction.enabled).toBe(false);
  expect(text_items({ variant: "outlined" })).not.toBe(text_items({ variant: "filled" }));
 });
});

// ---------------------------------------------------------------------------------------------------------------------
// Machine-actuating kinds: hold_button and slide_to_confirm. Requests are read from the effects the core emits.
// ---------------------------------------------------------------------------------------------------------------------
const measurement = { value: 0, unit: "mm", observed_at: 1000, validity: "known" as const };
/** Synthetic test fixture of a connected, idle machine. Never product data. */
const connected_snapshot = (): MachineSnapshot => ({ session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000, capabilities: { jog: true, home: true }, axes: { x: measurement }, work_axes: { x: measurement }, machine_axes: { x: measurement }, homed: { x: "known_homed" }, endstops: {}, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [] }) as unknown as MachineSnapshot;
interface Live { readonly driver: Driver; readonly frame: () => RenderFrame }
/** Load nodes into a fresh core, optionally with a connected machine snapshot, and follow the newest frame. */
const live = (nodes: readonly unknown[], options: { readonly connected: boolean; readonly viewport?: string; readonly initial_focus?: string }): Live => {
 const driver = new Driver({ registry, theme: themes.light, viewport: VIEWPORTS[options.viewport ?? "rect"] as Viewport });
 const definition = screen("lab", nodes as NodeDefinition[], options.initial_focus ? { initial_focus: options.initial_focus } : {});
 (definition as { root: unknown }).root = { ...definition.root, layout: { direction: "column", padding: 8, gap: 6 } } as never;
 let newest = frame(driver.load(definition));
 const track = (effects: readonly CoreEffect[]): readonly CoreEffect[] => { if (effects.some(e => e.kind === "render")) newest = frame(effects); return effects; };
 const original_send = driver.send.bind(driver);
 driver.send = ((input: Parameters<Driver["send"]>[0]) => track(original_send(input))) as Driver["send"];
 if (options.connected) driver.send({ kind: "machine_snapshot", snapshot: connected_snapshot() });
 return { driver, frame: () => newest };
};
const effects_of = (driver: Driver, kind: "pointer_down" | "pointer_move" | "pointer_up", x: number, y: number): readonly CoreEffect[] => driver.send({ kind: "input", event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x, y } as never } as Parameters<Driver["send"]>[0]);
const requests_of = (effects: readonly CoreEffect[]): unknown[] => effects.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []);
const box_of = (l: Live, id: string): { x: number; y: number; width: number; height: number } => { const n = l.frame().nodes.find(node => node.id === id); if (!n) throw new Error(`no node ${id}`); return n.bounds; };
const shown_text = (l: Live, id: string): string => JSON.stringify(draw_of({ frame: l.frame() } as never, id));

describe("input batch: hold_button", () => {
 const fire = (extra: Record<string, unknown> = {}): Node => ({ ...example_node("hold_button", "complete"), ...extra }) as Node;
 it("should start the action on touch down, stop it on lift even away from the button and show the held look", () => {
  const l = live([fire(), probe("test_fire_held")], { connected: true });
  const b = box_of(l, "test_fire");
  expect(shown_text(l, "test_fire")).toContain("Hold to test fire");
  const down = effects_of(l.driver, "pointer_down", b.x + 20, b.y + 10);
  expect(requests_of(down)).toEqual([{ kind: "set_output", output_id: "laser", value: 5, unit: "percent" }]);
  expect(value_of(l.frame(), "test_fire_held")).toBe("true");
  expect(shown_text(l, "test_fire")).toContain("Firing 5 percent");
  const up = effects_of(l.driver, "pointer_up", b.x + b.width + 40, b.y + 400);
  expect(requests_of(up)).toEqual([{ kind: "set_output", output_id: "laser", value: 0, unit: "percent" }]);
  expect(value_of(l.frame(), "test_fire_held")).toBe("false");
  expect(shown_text(l, "test_fire")).toContain("Hold to test fire");
 });
 it("should send nothing while the machine is not connected", () => {
  const l = live([fire()], { connected: false });
  const b = box_of(l, "test_fire");
  expect(requests_of(effects_of(l.driver, "pointer_down", b.x + 20, b.y + 10))).toEqual([]);
  expect(requests_of(effects_of(l.driver, "pointer_up", b.x + 20, b.y + 10))).toEqual([]);
 });
 it("should show the hint after a quick tap and never hold from the keyboard", () => {
  const plain = { id: "hb", kind: "hold_button", label: "Hold to move", hint: "Keep holding", events: { hold_start: [flag("hb_started")], hold_end: [flag("hb_ended")] } } as unknown as Node;
  const l = live([plain, seen("hb_started"), seen("hb_ended")], { connected: false, initial_focus: "hb" });
  const b = box_of(l, "hb");
  effects_of(l.driver, "pointer_down", b.x + 20, b.y + 10);
  effects_of(l.driver, "pointer_up", b.x + 20, b.y + 10);
  expect(shown_text(l, "hb")).toContain("Keep holding");
  expect(has(l.frame(), "seen_hb_started")).toBe(true);
  expect(has(l.frame(), "seen_hb_ended")).toBe(true);
  const keyed = live([plain, seen("hb_started")], { connected: false, initial_focus: "hb" });
  keyed.driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: keyed.driver.now + 1, repeat: false } } as never);
  expect(has(keyed.frame(), "seen_hb_started")).toBe(false);
  expect(shown_text(keyed, "hb")).toContain("Keep holding");
 });
 it("should raise hold_complete only after min_hold_ms on the panel clock and show the hint for a shorter hold", () => {
  const timed = { id: "hb", kind: "hold_button", label: "Hold to move", hint: "Keep holding", min_hold_ms: 500, events: { hold_complete: [flag("hb_done")] } } as unknown as Node;
  const at = (l: Live, kind: "pointer_down" | "pointer_up", elapsed: number): void => { const b = box_of(l, "hb"); l.driver.now += elapsed - 1; l.driver.send({ kind: "input", event: { kind, timestamp: l.driver.now + 1, source: "pointer", repeat: false, id: 1, x: b.x + 20, y: b.y + 10 } as never } as Parameters<Driver["send"]>[0]); };
  const quick = live([timed, seen("hb_done")], { connected: false });
  at(quick, "pointer_down", 10);
  at(quick, "pointer_up", 200);
  expect(has(quick.frame(), "seen_hb_done")).toBe(false);
  expect(shown_text(quick, "hb")).toContain("Keep holding");
  const long = live([timed, seen("hb_done")], { connected: false });
  at(long, "pointer_down", 10);
  at(long, "pointer_up", 700);
  expect(has(long.frame(), "seen_hb_done")).toBe(true);
 });
 it("should change the drawing with the variant and honor a disabled flag", () => {
  const draw = (extra: Record<string, unknown>): string => JSON.stringify(draw_of(render_node(fire(extra)), "test_fire"));
  expect(draw({ variant: "filled" })).not.toBe(draw({ variant: "outlined" }));
  expect(find_node(render_node({ id: "hb", kind: "hold_button", label: "Hold", disabled: true }), "hb")?.interaction.enabled).toBe(false);
 });
});

describe("input batch: slide_to_confirm", () => {
 const spindle = (extra: Record<string, unknown> = {}): Node => ({ ...example_node("slide_to_confirm", "complete"), ...extra }) as Node;
 /** Rect screen, large size: the track is 304 px wide and 72 px high; the handle starts at the left end. */
 const drag_to = (l: Live, end_fraction: number, start_x = 20): readonly CoreEffect[] => {
  const b = box_of(l, "spindle_start.track");
  effects_of(l.driver, "pointer_down", b.x + start_x, b.y + b.height / 2);
  effects_of(l.driver, "pointer_move", b.x + start_x + 60, b.y + b.height / 2);
  effects_of(l.driver, "pointer_move", b.x + b.width * end_fraction, b.y + b.height / 2);
  return effects_of(l.driver, "pointer_up", b.x + b.width * end_fraction, b.y + b.height / 2);
 };
 it("should arm only after the handle reaches the end and run nothing until Confirm is tapped", () => {
  const l = live([spindle(), probe("spindle_armed")], { connected: true });
  expect(has(l.frame(), "spindle_start.keys")).toBe(false);
  expect(requests_of(drag_to(l, 0.98))).toEqual([]);
  expect(value_of(l.frame(), "spindle_armed")).toBe("true");
  expect(has(l.frame(), "spindle_start.keys")).toBe(true);
  expect(has(l.frame(), "spindle_start.track")).toBe(false);
  const confirm = box_of(l, "spindle_start.confirm_key");
  const effects = [...effects_of(l.driver, "pointer_down", confirm.x + 10, confirm.y + 10), ...effects_of(l.driver, "pointer_up", confirm.x + 10, confirm.y + 10)];
  expect(requests_of(effects)).toEqual([{ kind: "set_output", output_id: "spindle", value: 1000, unit: "rpm" }]);
  expect(value_of(l.frame(), "spindle_armed")).toBe("false");
  expect(has(l.frame(), "spindle_start.track")).toBe(true);
 });
 it("should disarm itself after arm_timeout_ms without raising confirm, and keep the arm when the timeout is 0", () => {
  const l = live([spindle(), probe("spindle_armed")], { connected: true });
  drag_to(l, 0.98);
  expect(value_of(l.frame(), "spindle_armed")).toBe("true");
  l.driver.now += 5000;
  l.driver.send({ kind: "tick" });
  expect(value_of(l.frame(), "spindle_armed")).toBe("true");
  l.driver.now += 6000;
  expect(requests_of(l.driver.send({ kind: "tick" }))).toEqual([]);
  expect(value_of(l.frame(), "spindle_armed")).toBe("false");
  expect(has(l.frame(), "spindle_start.track")).toBe(true);
  const forever = live([spindle({ arm_timeout_ms: 0 }), probe("spindle_armed")], { connected: true });
  drag_to(forever, 0.98);
  forever.driver.now += 600000;
  forever.driver.send({ kind: "tick" });
  expect(value_of(forever.frame(), "spindle_armed")).toBe("true");
 });
 it("should send the handle back when it is released short of the threshold", () => {
  const l = live([spindle(), probe("spindle_armed")], { connected: true });
  drag_to(l, 0.6);
  expect(value_of(l.frame(), "spindle_armed")).toBe("false");
  expect(has(l.frame(), "spindle_start.keys")).toBe(false);
 });
 it("should ignore a drag that does not start on the handle", () => {
  const l = live([spindle(), probe("spindle_armed")], { connected: true });
  drag_to(l, 0.99, 150);
  expect(value_of(l.frame(), "spindle_armed")).not.toBe("true");
  expect(has(l.frame(), "spindle_start.keys")).toBe(false);
 });
 it("should disarm and raise cancel from the Cancel key without any machine request", () => {
  const node = spindle({ events: { cancel: [flag("slide_cancelled")] } });
  const l = live([node, probe("spindle_armed"), seen("slide_cancelled")], { connected: true });
  drag_to(l, 1);
  const cancel = box_of(l, "spindle_start.cancel_key");
  const effects = [...effects_of(l.driver, "pointer_down", cancel.x + 10, cancel.y + 10), ...effects_of(l.driver, "pointer_up", cancel.x + 10, cancel.y + 10)];
  expect(requests_of(effects)).toEqual([]);
  expect(value_of(l.frame(), "spindle_armed")).toBe("false");
  expect(has(l.frame(), "seen_slide_cancelled")).toBe(true);
 });
 it("should arm with the encoder in ten steps and refuse everything while disabled", () => {
  const plain = { id: "sc", kind: "slide_to_confirm", label: "Slide to start", bind: "sc_armed" } as unknown as Node;
  const l = live([plain, probe("sc_armed")], { connected: false, initial_focus: "sc.track" });
  for (let i = 0; i < 9; i++) l.driver.send({ kind: "input", event: { kind: "adjust", source: "encoder", timestamp: l.driver.now + 1, repeat: false, delta: 1 } as never } as never);
  expect(value_of(l.frame(), "sc_armed")).not.toBe("true");
  l.driver.send({ kind: "input", event: { kind: "adjust", source: "encoder", timestamp: l.driver.now + 1, repeat: false, delta: 1 } as never } as never);
  expect(value_of(l.frame(), "sc_armed")).toBe("true");
  expect(has(l.frame(), "sc.keys")).toBe(true);
  const off = live([spindle(), probe("spindle_armed")], { connected: false });
  expect(find_node({ frame: off.frame() } as never, "spindle_start.track")?.interaction.enabled).toBe(false);
  const draw = (extra: Record<string, unknown>): string => JSON.stringify(draw_of(render_node(spindle(extra)), "spindle_start.track"));
  expect(draw({ variant: "filled" })).not.toBe(draw({ variant: "outlined" }));
 });
});

describe("input batch: component lab screen", () => {
 const file = "input.yaml";
 const read_lab = async (): Promise<string> => Bun.file(new URL(`../../../../examples/component-lab/${file}`, import.meta.url)).text();
 it("should use every kind of the batch", async () => {
  const kinds = new Set<string>();
  for (const match of (await read_lab()).matchAll(/\bkind:\s*([a-z_]+)/gu)) kinds.add(match[1] as string);
  expect(KINDS.filter(kind => !kinds.has(kind))).toEqual([]);
 });
 it("should decode with the registry and render cleanly at every theme and viewport", async () => {
  const bytes = new TextEncoder().encode(await read_lab());
  const decoded = decode_screen(bytes, DEFAULT_LIMITS, file, { registry } as never);
  if (!decoded.ok) throw new Error(`decode failed: ${decoded.error.code}: ${decoded.error.message} ${JSON.stringify(decoded.error.details ?? {})}`);
  const definition = required(read_restricted_yaml(bytes, DEFAULT_LIMITS, file));
  const problems: string[] = [];
  for (const theme of THEME_NAMES) for (const viewport of Object.keys(VIEWPORTS)) {
   const driver = new Driver({ registry, theme: themes[theme] as never, viewport: VIEWPORTS[viewport] as never });
   const effects = driver.load(definition as never, file);
   if (!effects.some(e => e.kind === "render")) { problems.push(`[${theme}/${viewport}] load failed ${JSON.stringify(effects.map(e => (e.kind === "diagnostic" ? e.error : e.kind))).slice(0, 500)}`); continue; }
   const rendered = { frame: frame(effects), diagnostics: effects.flatMap(e => (e.kind === "diagnostic" ? [e.error] : [])), driver, effects };
   for (const problem of frame_problems(rendered, { expect_text: true })) problems.push(`[${theme}/${viewport}] ${problem}`);
  }
  expect(problems).toEqual([]);
 });
});
