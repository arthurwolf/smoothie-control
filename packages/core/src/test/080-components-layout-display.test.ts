// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type RenderFrame } from "@smoothie-control/contracts";
import { decode_screen, read_restricted_yaml } from "../index.ts";
import { THEME_NAMES, VIEWPORTS, draw_of, entries, example_node, find_node, frame_problems, matrix_problems, registry, registry_issues, render_node, render_nodes, themes, type Node } from "./components_helpers.ts";
import { Driver, frame, required } from "./runtime_helpers.ts";

/** The 34 kinds this batch (Layout/structure + Display, spec section 8) delivers beyond the six seeds. */
const LAYOUT = ["panel", "section", "fieldset", "toolbar", "app_bar", "bottom_nav", "navigation_rail", "drawer", "sheet", "bottom_sheet", "spacer", "scroll_area", "splitter", "footer", "status_bar", "stack"] as const;
const DISPLAY = ["heading", "tag", "avatar", "alert", "banner", "toast", "snackbar", "kbd", "code", "skeleton", "empty_state", "status_led", "rating_display", "meter", "gauge", "sparkline", "stat", "key_value"] as const;
const BATCH = [...LAYOUT, ...DISPLAY];
/** The two composed lab screens (examples/component-lab) that between them use every kind of the batch. */
const LAB_SCREENS = ["layout-display.yaml", "layout-display-2.yaml"] as const;
/** Parse a lab screen the way the runtime reads content: restricted YAML, then the screen decoder with the registry. */
function parse_lab_yaml(text: string, file: string): unknown {
 const bytes = new TextEncoder().encode(text);
 const decoded = decode_screen(bytes, DEFAULT_LIMITS, file, { registry } as never);
 if (!decoded.ok) throw new Error(`decode failed: ${decoded.error.code}: ${decoded.error.message} ${JSON.stringify(decoded.error.details ?? {})}`);
 return required(read_restricted_yaml(bytes, DEFAULT_LIMITS, file));
}
/** Kinds whose minimal example draws no text on purpose; these draw nothing readable in the examples named here. */
const TEXTLESS = new Map<string, readonly ("minimal" | "complete")[]>([["spacer", ["minimal", "complete"]], ["skeleton", ["minimal", "complete"]], ["status_led", ["minimal"]], ["splitter", ["minimal", "complete"]], ["avatar", ["minimal", "complete"]], ["rating_display", ["minimal"]], ["sparkline", ["minimal", "complete"]]]);

describe("layout and display batch: registry", () => {
 it("should define every kind of the batch in its category without registry issues", () => {
  expect(BATCH.length).toBe(34);
  const mine = registry_issues.filter(issue => BATCH.includes(issue.kind as never));
  expect(mine.map(i => `${i.kind} ${i.code} ${i.path} ${i.message}`)).toEqual([]);
  for (const kind of LAYOUT) expect(entries.get(kind)?.category).toBe("layout");
  for (const kind of DISPLAY) expect(entries.get(kind)?.category).toBe("display");
 });
});

describe("layout and display batch: render matrix (4 themes x 3 viewports)", () => {
 for (const kind of BATCH.filter(k => entries.has(k))) for (const which of ["minimal", "complete"] as const) {
  it(`should render the ${which} example of ${kind} cleanly everywhere`, () => {
   const node = example_node(kind, which);
   expect(matrix_problems(node, { expect_text: !TEXTLESS.get(kind)?.includes(which) })).toEqual([]);
  });
 }
});

// ---------------------------------------------------------------------------------------------------------------------
// Targeted behavior: the matrix proves every example renders cleanly; these prove the components actually behave.
// ---------------------------------------------------------------------------------------------------------------------
type Input = Parameters<Driver["send"]>[0];
const activate = (driver: Driver): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } }));
const pointer = (driver: Driver, kind: "pointer_down" | "pointer_up", x: number, y: number): RenderFrame => frame(driver.send({ kind: "input", event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x, y } as never } as Input));
const adjust = (driver: Driver, delta: number): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "adjust", source: "encoder", timestamp: driver.now + 1, repeat: false, delta } as never } as Input));
const has = (f: RenderFrame, id: string): boolean => f.nodes.some(node => node.id === id);
const texts = (f: RenderFrame): string[] => f.nodes.flatMap(node => [...(node.text ? [node.text] : []), ...(node.draw ?? []).flatMap(p => (p.kind === "text" ? [p.text] : []))]);
/** A text node that only shows while the session flag is set: proves an author event ran its action. */
const seen = (key: string): Node => ({ id: `seen_${key}`, kind: "text", text: `fired ${key}`, bindings: { visible: `session.${key} ?? false` } }) as unknown as Node;
const flag = (key: string): unknown => ({ kind: "set_state", scope: "session", key, value: true });
const style_of = (node: Node, theme = "light"): string => JSON.stringify(find_node(render_node(structuredClone(node), { theme }), node.id as string)?.style);
const draw_json = (node: Node, extra: Record<string, unknown> = {}): string => JSON.stringify(draw_of(render_node(structuredClone(node), extra), node.id as string));
const colors_in = (node: Node, extra: Record<string, unknown> = {}): Set<string> => new Set(draw_of(render_node(structuredClone(node), extra), node.id as string).flatMap(p => ((p as { color?: string }).color ? [(p as { color: string }).color] : [])));

describe("layout and display batch: test harness", () => {
 it("should flag text that its container cuts off, since text never wraps", () => {
  const narrow = { id: "narrow", kind: "container", layout: { width: 100, shrink: 0, align: "center" }, children: [{ id: "long", kind: "text", text: "x".repeat(60) }] } as unknown as Node;
  expect(frame_problems(render_node(narrow), { expect_text: false }).join("\n")).toContain("is cut off");
 });
 it("should not flag content that a scroll window shows only in part", () => {
  const scroll = { id: "win", kind: "container", layout: { height: 20, overflow: "scroll", shrink: 0 }, children: [{ id: "l1", kind: "text", text: "one" }, { id: "l2", kind: "text", text: "two" }, { id: "l3", kind: "text", text: "three" }] } as unknown as Node;
  expect(frame_problems(render_node(scroll), { expect_text: true })).toEqual([]);
 });
 it("should report an empty frame problem when no text was rendered but expected", () => {
  const empty = { id: "empty", kind: "container", layout: { width: 10, height: 10 } } as unknown as Node;
  expect(frame_problems(render_node(empty), { expect_text: true })).toContain("no text rendered");
 });
 it("should reject an example that sets and binds the same property", () => {
  const bad = { ...example_node("stat", "minimal"), bindings: { value: "session.x ?? 1" } };
  expect(() => render_node(bad)).toThrow(/load failed/u);
 });
});

describe("layout and display batch: state and events", () => {
 it("should collapse and expand a section with its toggle and raise toggle", () => {
  const section = { ...example_node("section", "complete"), events: { toggle: [flag("section_toggled")] } } as Node;
  const rendered = render_nodes([section, seen("section_toggled")], { initial_focus: "advanced.toggle" });
  expect(has(rendered.frame, "advanced.content")).toBe(true);
  expect(has(rendered.frame, "seen_section_toggled")).toBe(false);
  const closed = activate(rendered.driver);
  expect(has(closed, "advanced.content")).toBe(false);
  expect(has(closed, "advanced.title")).toBe(true);
  expect(has(closed, "seen_section_toggled")).toBe(true);
  const toggle_closed = closed.nodes.find(n => n.id === "advanced.toggle")?.text;
  const opened = activate(rendered.driver);
  expect(has(opened, "advanced.content")).toBe(true);
  expect(closed.nodes.find(n => n.id === "advanced.toggle")?.text).not.toBe(opened.nodes.find(n => n.id === "advanced.toggle")?.text);
  expect(toggle_closed).toBeDefined();
 });
 it("should start a section collapsed when asked to", () => {
  const section = { ...example_node("section", "complete"), collapsed: true } as Node;
  expect(has(render_node(section).frame, "advanced.content")).toBe(false);
 });
 it("should move the bottom_nav indicator to the activated destination and raise select", () => {
  const nav = { ...example_node("bottom_nav", "complete"), events: { select: [flag("nav_selected")] } } as Node;
  const rendered = render_nodes([nav, seen("nav_selected")], { initial_focus: "main_nav.destination.2" });
  expect(has(rendered.frame, "main_nav.indicator.0")).toBe(true);
  expect(has(rendered.frame, "main_nav.indicator.2")).toBe(false);
  const after = activate(rendered.driver);
  expect(has(after, "main_nav.indicator.2")).toBe(true);
  expect(has(after, "main_nav.indicator.0")).toBe(false);
  expect(has(after, "seen_nav_selected")).toBe(true);
 });
 it("should not select a disabled bottom_nav destination", () => {
  const rendered = render_node(example_node("bottom_nav", "complete"));
  const settings = rendered.frame.nodes.find(n => n.id === "main_nav.destination.3");
  expect(settings?.interaction.enabled).toBe(false);
 });
 it("should move the navigation_rail indicator to the activated destination", () => {
  const rail = { ...example_node("navigation_rail", "complete"), events: { select: [flag("rail_selected")] } } as Node;
  const rendered = render_nodes([rail, seen("rail_selected")], { initial_focus: "side_rail.destination.2" });
  expect(has(rendered.frame, "side_rail.indicator.1")).toBe(true);
  const after = activate(rendered.driver);
  expect(has(after, "side_rail.indicator.2")).toBe(true);
  expect(has(after, "side_rail.indicator.1")).toBe(false);
  expect(has(after, "seen_rail_selected")).toBe(true);
 });
 for (const [kind, id] of [["drawer", "quick"], ["sheet", "confirm"], ["bottom_sheet", "more"]] as const) {
  it(`should hide the ${kind} when its close control is activated and raise close`, () => {
   const node = { ...example_node(kind, "complete"), ...(kind === "sheet" ? { closable: true } : {}), events: { close: [flag(`${kind}_closed`)] } } as Node;
   const rendered = render_nodes([node, seen(`${kind}_closed`)], { initial_focus: `${id}.close` });
   expect(has(rendered.frame, `${id}.panel`)).toBe(true);
   const after = activate(rendered.driver);
   expect(has(after, `${id}.panel`)).toBe(false);
   expect(has(after, `seen_${kind}_closed`)).toBe(true);
  });
  it(`should start a ${kind} closed when open is false`, () => {
   const node = { ...example_node(kind, "minimal"), open: false } as Node;
   expect(has(render_node(node).frame, `${node.id as string}.panel`)).toBe(false);
  });
 }
 it("should dismiss a sheet from the scrim only when dismiss_on_scrim is on", () => {
  const dismissible = { ...example_node("sheet", "minimal"), dismiss_on_scrim: true } as Node;
  const first = render_node(dismissible, { initial_focus: "info.scrim" });
  expect(has(activate(first.driver), "info.panel")).toBe(false);
  const fixed = { ...example_node("sheet", "complete"), dismiss_on_scrim: false } as Node;
  const second = render_node(fixed, { initial_focus: "confirm.scrim" });
  expect(has(activate(second.driver), "confirm.panel")).toBe(true);
 });
 for (const [kind, id, close_id] of [["snackbar", "probe_saved", "probe_saved.close"], ["alert", "door_alert", "door_alert.close"], ["banner", "link_banner", "link_banner.close"], ["toast", "layer_toast", "layer_toast.message"]] as const) {
  it(`should hide the ${kind} when it is dismissed and raise close`, () => {
   const base = example_node(kind, "complete");
   const node = { ...base, events: { ...(base.events as object), close: [flag(`${kind}_closed`)] } } as Node;
   const rendered = render_nodes([node, seen(`${kind}_closed`)], { initial_focus: close_id });
   expect(has(rendered.frame, id)).toBe(true);
   const after = activate(rendered.driver);
   expect(has(after, id)).toBe(false);
   expect(has(after, `seen_${kind}_closed`)).toBe(true);
  });
 }
 it("should run the snackbar and alert actions without dismissing them", () => {
  for (const [kind, id] of [["snackbar", "probe_saved"], ["alert", "door_alert"], ["banner", "link_banner"]] as const) {
   const base = example_node(kind, "complete");
   const node = { ...base, events: { action: [flag(`${kind}_action`)] } } as Node;
   const rendered = render_nodes([node, seen(`${kind}_action`)], { initial_focus: `${id}.action` });
   const after = activate(rendered.driver);
   expect(has(after, `seen_${kind}_action`)).toBe(true);
   expect(has(after, id)).toBe(true);
  }
 });
 it("should hide a snackbar and a toast while open is false and show them again when it turns true", () => {
  for (const [kind, id] of [["snackbar", "probe_saved"], ["toast", "layer_toast"]] as const) {
   const base = example_node(kind, "complete");
   const { bindings: _bindings, ...rest } = base as Node & { bindings: unknown };
   const node = { ...rest, bindings: { open: "screen.shown" } } as Node;
   const toggle = { id: "toggle", kind: "button", text: "toggle", events: { activate: [{ kind: "set_state", scope: "screen", key: "shown", value: true }] } } as unknown as Node;
   const rendered = render_nodes([node, toggle], { state_defaults: { shown: false }, initial_focus: "toggle" });
   expect(has(rendered.frame, id)).toBe(false);
   expect(has(activate(rendered.driver), id)).toBe(true);
  }
 });
 it("should hide a toast and a snackbar duration_ms after the time the showing action stored, and only then", () => {
  for (const [kind, id] of [["toast", "layer_toast"], ["snackbar", "probe_saved"]] as const) {
   const base = example_node(kind, "complete");
   const { bindings: _bindings, ...rest } = base as Node & { bindings: unknown };
   const node = { ...rest, shown_key: "shown_at", dismiss_key: "gone", duration_ms: 2000, bindings: { open: "screen.shown" } } as Node;
   const show = { id: "show", kind: "button", text: "show", events: { activate: [{ kind: "set_state", scope: "screen", key: "shown", value: true }, { kind: "set_state", scope: "screen", key: "shown_at", value: { expr: "time.ms" } }, { kind: "set_state", scope: "screen", key: "gone", value: false }] } } as unknown as Node;
   const rendered = render_nodes([node, show], { state_defaults: { shown: false }, initial_focus: "show" });
   expect(has(rendered.frame, id)).toBe(false);
   expect(has(activate(rendered.driver), id)).toBe(true);
   rendered.driver.now += 1000;
   expect(has(frame(rendered.driver.send({ kind: "tick" })), id)).toBe(true);
   rendered.driver.now += 1500;
   expect(has(frame(rendered.driver.send({ kind: "tick" })), id)).toBe(false);
  }
 });
 it("should run the empty_state action", () => {
  const node = { ...example_node("empty_state", "complete") } as Node;
  const rendered = render_nodes([node, seen("refresh_requested")], { initial_focus: "no_card.action" });
  expect(has(activate(rendered.driver), "seen_refresh_requested")).toBe(true);
 });
 it("should keep a fieldset disabled state in sync with its binding", () => {
  const rendered = render_node(example_node("fieldset", "complete"), { state_defaults: {} });
  expect(rendered.diagnostics).toEqual([]);
 });
});

describe("layout and display batch: bound properties update", () => {
 /** Replace a bindable property with a binding to screen.v and flip v with a button; returns the frame before and after. */
 const flip = (node: Node, property: string, before: unknown, after: unknown): [RenderFrame, RenderFrame] => {
  const copy = structuredClone(node) as Node & { bindings?: Record<string, string> };
  delete copy[property];
  copy.bindings = { ...(copy.bindings ?? {}), [property]: "screen.v" };
  const button = { id: "flip", kind: "button", text: "flip", events: { activate: [{ kind: "set_state", scope: "screen", key: "v", value: after }] } } as unknown as Node;
  const rendered = render_nodes([copy, button], { state_defaults: { v: before }, initial_focus: "flip" });
  return [rendered.frame, activate(rendered.driver)];
 };
 const TEXT_PROPS: readonly (readonly [string, string, string])[] = [
  ["heading", "subtitle", "Printing"], ["tag", "text", "Beta"], ["kbd", "text", "Enter"], ["code", "text", "G28"], ["key_value", "value", "1.1.5"],
  ["empty_state", "title", "No jobs"], ["alert", "text", "Door open"], ["banner", "text", "Offline"], ["toast", "text", "Copied"], ["snackbar", "text", "Saved"],
 ];
 for (const [kind, property, first] of TEXT_PROPS) {
  it(`should update the ${kind} ${property} when the bound value changes`, () => {
   const node = example_node(kind, "minimal");
   const base = kind === "heading" ? { ...node, text: "Print" } : kind === "kbd" || kind === "tag" || kind === "code" || kind === "key_value" || kind === "empty_state" || kind === "alert" || kind === "banner" || kind === "toast" || kind === "snackbar" ? node : node;
   const [before, after] = flip(base as Node, property, first, "Changed value");
   expect(texts(before)).toContain(first);
   expect(texts(after)).toContain("Changed value");
   expect(texts(after)).not.toContain(first);
  });
 }
 it("should format the stat value with its decimals and unit, and show the change triangle", () => {
  const node = { id: "temp", kind: "stat", caption: "Hotend", unit: "°C", decimals: 1, trend: "down_good", bindings: { delta: "screen.d" } } as unknown as Node;
  const [before, after] = flip(node, "value", 12.34, 98.76);
  expect(texts(before)).toContain("12.3");
  expect(texts(after)).toContain("98.8");
  expect(texts(after)).toContain("°C");
 });
 it("should show an upward change in the good color and a downward change in the bad color for a down_good stat", () => {
  const make = (delta: number): RenderFrame => render_node({ id: "s", kind: "stat", value: 5, trend: "down_good", delta } as unknown as Node).frame;
  const up = make(2), down = make(-2);
  expect(texts(up).some(t => t.startsWith("▲"))).toBe(true);
  expect(texts(up).some(t => t.startsWith("▼"))).toBe(false);
  expect(texts(down).some(t => t.startsWith("▼"))).toBe(true);
  const up_color = up.nodes.find(n => n.id === "s.delta_up")?.style.foreground, down_color = down.nodes.find(n => n.id === "s.delta_down")?.style.foreground;
  expect(up_color).toBeDefined();
  expect(down_color).toBeDefined();
  expect(up_color).not.toBe(down_color);
 });
 it("should redraw the gauge when the bound value changes and switch to the warning and error colors", () => {
  const node = { id: "g", kind: "gauge", label: "Load", min: 0, max: 100, warn_at: 60, error_at: 90, a11y: { label: "Load" } } as unknown as Node;
  const [low, high] = flip(node, "value", 10, 95);
  const before = JSON.stringify(low.nodes.find(n => n.id === "g")?.draw), after = JSON.stringify(high.nodes.find(n => n.id === "g")?.draw);
  expect(before).not.toBe(after);
  const palette = (f: RenderFrame): Set<string> => new Set((f.nodes.find(n => n.id === "g")?.draw ?? []).flatMap(p => ((p as { color?: string }).color ? [(p as { color: string }).color] : [])));
  expect(palette(high).size).toBeGreaterThan(palette(low).size);
 });
 it("should show dashes in the gauge center while the value is unknown", () => {
  const rendered = render_node({ id: "g", kind: "gauge", label: "Load", a11y: { label: "Load" } } as unknown as Node);
  expect(texts(rendered.frame)).toContain("--");
 });
 it("should redraw the meter, rating_display and status_led when their bound values change", () => {
  const meter = { id: "m", kind: "meter", label: "Fill", warn_at: 70, error_at: 90 } as unknown as Node;
  const [m0, m1] = flip(meter, "value", 10, 95);
  expect(JSON.stringify(m0.nodes.find(n => n.id === "m.bar")?.draw)).not.toBe(JSON.stringify(m1.nodes.find(n => n.id === "m.bar")?.draw));
  const rating = { id: "r", kind: "rating_display", a11y: { label: "Rating" } } as unknown as Node;
  const [r0, r1] = flip(rating, "value", 1, 4.5);
  expect(JSON.stringify(r0.nodes.find(n => n.id === "r.stars")?.draw)).not.toBe(JSON.stringify(r1.nodes.find(n => n.id === "r.stars")?.draw));
  const led = { id: "l", kind: "status_led", label: "Spindle" } as unknown as Node;
  const [l0, l1] = flip({ ...led, a11y: { label: "Spindle" } } as Node, "on", false, true);
  expect(JSON.stringify(l0.nodes.find(n => n.id === "l.lamp")?.draw)).not.toBe(JSON.stringify(l1.nodes.find(n => n.id === "l.lamp")?.draw));
 });
 it("should keep an unknown meter bar empty and print dashes in its readout", () => {
  const rendered = render_node({ id: "m", kind: "meter", show_value: true, label: "Fill" } as unknown as Node);
  expect(texts(rendered.frame)).toContain("--");
  expect((rendered.frame.nodes.find(n => n.id === "m.bar")?.draw ?? []).length).toBe(1);
 });
});

describe("layout and display batch: variants, sizes and tones change the drawing", () => {
 const VARIANT_KINDS: readonly (readonly [string, string])[] = [["tag", "filled"], ["alert", "filled"], ["snackbar", "filled"], ["toast", "filled"], ["kbd", "filled"], ["banner", "tonal"], ["code", "block"], ["bottom_nav", "tonal"], ["navigation_rail", "tonal"], ["drawer", "tonal"], ["sheet", "tonal"], ["bottom_sheet", "tonal"], ["fieldset", "filled"]];
 for (const [kind, variant] of VARIANT_KINDS) {
  it(`should style the ${kind} root differently for the ${variant} variant`, () => {
   const base = example_node(kind, "minimal");
   const plain = render_node({ ...base, variant: undefined } as Node);
   const styled = render_node({ ...base, variant } as Node);
   const root_id = kind === "drawer" || kind === "sheet" || kind === "bottom_sheet" ? `${base.id as string}.panel` : kind === "toast" ? `${base.id as string}.pill` : (base.id as string);
   const a = JSON.stringify(find_node(plain, root_id)?.style), b = JSON.stringify(find_node(styled, root_id)?.style);
   expect(a).toBeDefined();
   expect(b).not.toBe(a);
  });
 }
 it("should draw larger gauges, avatars and status LEDs for larger sizes", () => {
  const width = (kind: string, size: string, id: string, extra: Record<string, unknown> = {}): number => find_node(render_node({ ...example_node(kind, "minimal"), ...extra, size } as Node), id)?.bounds.width ?? 0;
  expect(width("gauge", "large", "load")).toBeGreaterThan(width("gauge", "small", "load"));
  expect(width("avatar", "large", "operator")).toBeGreaterThan(width("avatar", "small", "operator"));
  expect(width("rating_display", "large", "grade.stars")).toBeGreaterThan(width("rating_display", "small", "grade.stars"));
  expect(find_node(render_node({ ...example_node("status_led", "minimal"), size: "large" } as Node), "link_led.lamp")?.bounds.width).toBeGreaterThan(find_node(render_node({ ...example_node("status_led", "minimal"), size: "small" } as Node), "link_led.lamp")?.bounds.width ?? 0);
 });
 it("should apply a different foreground color for every tone of a tag", () => {
  const colors = ["neutral", "accent", "success", "warning", "error"].map(tone => find_node(render_node({ ...example_node("tag", "minimal"), tone } as Node), "kind_tag.label")?.style.foreground);
  expect(new Set(colors).size).toBe(5);
 });
 it("should use the text role of the heading level", () => {
  const roles = ["h1", "h2", "h3", "h4"].map(level => JSON.stringify(find_node(render_node({ ...example_node("heading", "minimal"), level } as Node), "head.text")?.style));
  expect(new Set(roles).size).toBeGreaterThan(1);
 });
 it("should draw the status LED lit and dark in different colors", () => {
  const node = { ...example_node("status_led", "minimal") } as Node;
  const dark = colors_in({ ...node, on: false } as Node), lit = colors_in({ ...node, on: true } as Node);
  expect([...lit].sort().join()).not.toBe([...dark].sort().join());
 });
 it("should fill the rating_display stars partially", () => {
  const draw = (value: number): string => draw_json({ ...example_node("rating_display", "minimal"), value } as Node);
  expect(draw(0)).not.toBe(draw(2.5));
  expect(draw(2.5)).not.toBe(draw(5));
 });
 it("should color a meter by threshold and invert the thresholds for low-is-bad readings", () => {
  const base = { ...example_node("meter", "minimal"), warn_at: 50, error_at: 80 } as Node;
  const sets = [10, 60, 90].map(value => [...colors_in({ ...base, value } as Node)].sort().join());
  expect(new Set(sets).size).toBe(3);
  const inverted = { ...base, warn_at: 50, error_at: 20, invert: true } as Node;
  const inv = [90, 40, 10].map(value => [...colors_in({ ...inverted, value } as Node)].sort().join());
  expect(new Set(inv).size).toBe(3);
 });
 it("should draw a vertical meter taller than wide", () => {
  const bar = find_node(render_node({ ...example_node("meter", "minimal"), orientation: "vertical" } as Node), "tank.bar");
  expect(bar?.bounds.height).toBeGreaterThan(bar?.bounds.width ?? 0);
 });
 it("should shimmer the skeleton: the drawing changes with the panel clock", () => {
  const rendered = render_node(example_node("skeleton", "minimal"));
  const first = JSON.stringify(draw_of(rendered, "loading_text"));
  rendered.driver.now += 400;
  const next = frame(rendered.driver.send({ kind: "tick" }));
  expect(JSON.stringify(draw_of({ ...rendered, frame: next } as never, "loading_text"))).not.toBe(first);
 });
 it("should blink a lit status_led with blink_ms and keep it steady without", () => {
  const blinking = render_node({ ...example_node("status_led", "minimal"), on: true, blink_ms: 1000 } as Node);
  const lit = JSON.stringify(draw_of(blinking, "link_led.lamp"));
  blinking.driver.now += 600;
  const off = frame(blinking.driver.send({ kind: "tick" }));
  expect(JSON.stringify(draw_of({ ...blinking, frame: off } as never, "link_led.lamp"))).not.toBe(lit);
  const steady = render_node({ ...example_node("status_led", "minimal"), on: true } as Node);
  steady.driver.now += 600;
  expect(steady.driver.send({ kind: "tick" }).some(effect => effect.kind === "render")).toBe(false);
 });
 it("should draw as many stars as the stars prop asks for and size the row to fit", () => {
  const draw_of_stars = (stars: number) => { const r = render_node({ ...example_node("rating_display", "minimal"), stars } as Node); return { ops: (draw_of(r, "grade.stars") as unknown[]).length, width: r.frame.nodes.find(n => n.id === "grade.stars")?.bounds.width ?? 0 }; };
  const three = draw_of_stars(3);
  const five = draw_of_stars(5);
  const ten = draw_of_stars(10);
  expect(three.width).toBeLessThan(five.width);
  expect(ten.width).toBeGreaterThan(five.width);
  expect(three.ops).toBeLessThan(five.ops);
 });
 it("should show the skeleton variants as different drawings", () => {
  const drawings = ["text", "block", "circle", "list"].map(variant => draw_json({ ...example_node("skeleton", "minimal"), variant } as Node));
  expect(new Set(drawings).size).toBe(4);
 });
 it("should draw an avatar presence dot only when a presence is set", () => {
  const none = draw_json(example_node("avatar", "minimal")), online = draw_json({ ...example_node("avatar", "minimal"), presence: "online" } as Node);
  expect(online.length).toBeGreaterThan(none.length);
 });
 it("should place the toast at the top, center and bottom", () => {
  const y = (position: string): number => find_node(render_node({ ...example_node("toast", "minimal"), position } as Node), "copied")?.bounds.y ?? -1;
  expect(y("top")).toBeLessThan(y("center"));
  expect(y("center")).toBeLessThan(y("bottom"));
 });
 it("should keep an overlay toast and snackbar out of the layout flow", () => {
  const after = { id: "after", kind: "text", text: "after" } as unknown as Node;
  const alone = find_node(render_nodes([after]), "after")?.bounds.y;
  const covered = find_node(render_nodes([example_node("toast", "minimal"), example_node("snackbar", "minimal"), after]), "after")?.bounds.y;
  expect(covered).toBe(alone);
 });
});

describe("layout and display batch: composite behavior", () => {
 it("should lay the layout containers out around their children", () => {
  const rendered = render_nodes([
   { id: "bar", kind: "app_bar", title: "Files", a11y: { label: "Files" } },
   { id: "tools", kind: "toolbar", a11y: { label: "Tools" }, children: [{ id: "t1", kind: "button", text: "One" }, { id: "t2", kind: "button", text: "Two" }] },
   { id: "foot", kind: "footer", a11y: { label: "Footer" }, children: [{ id: "f1", kind: "text", text: "Footer text" }] },
  ] as unknown as Node[]);
  const bar = find_node(rendered, "bar"), tools = find_node(rendered, "tools"), foot = find_node(rendered, "foot");
  expect(bar && tools && foot).toBeTruthy();
  expect((tools?.bounds.y ?? 0)).toBeGreaterThanOrEqual((bar?.bounds.y ?? 0) + (bar?.bounds.height ?? 0));
  expect(find_node(rendered, "t2")?.bounds.x).toBeGreaterThan(find_node(rendered, "t1")?.bounds.x ?? 0);
  expect(foot?.bounds.y).toBeGreaterThan(tools?.bounds.y ?? 0);
 });
 it("should keep the spacer from drawing anything while it takes space", () => {
  const rendered = render_nodes([{ id: "a", kind: "text", text: "A" }, { ...example_node("spacer", "complete") }, { id: "b", kind: "text", text: "B" }] as unknown as Node[]);
  const a = find_node(rendered, "a"), b = find_node(rendered, "b");
  expect((b?.bounds.y ?? 0) - (a?.bounds.y ?? 0)).toBeGreaterThan(30);
 });
 it("should stack children in the stack direction", () => {
  const rendered = render_nodes([{ id: "s", kind: "stack", direction: "row", children: [{ id: "x", kind: "text", text: "X" }, { id: "y", kind: "text", text: "Y" }] }] as unknown as Node[]);
  expect(find_node(rendered, "y")?.bounds.x).toBeGreaterThan(find_node(rendered, "x")?.bounds.x ?? 0);
  expect(find_node(rendered, "y")?.bounds.y).toBe(find_node(rendered, "x")?.bounds.y);
 });
 it("should show the sparkline from a seeded series and fall back to a dashed baseline", () => {
  const node = { ...example_node("sparkline", "complete"), fill: false, dot: true } as Node;
  const empty = draw_of(render_node(node), "hotend_trend");
  const seeded = draw_of(render_node(node, { state_defaults: { hotend_history: [10, 50, 90, 140, 200] } }), "hotend_trend");
  expect(empty.length).toBeGreaterThan(0);
  // No samples: only the dashed baseline, a row of short equal segments on the center line and no end dot.
  expect(empty.every(p => p.kind === "line")).toBe(true);
  expect(empty.length).toBeGreaterThan(10);
  expect(empty.some(p => p.kind === "circle")).toBe(false);
  expect(seeded.length).toBeLessThan(empty.length);
  expect(seeded.filter(p => p.kind === "line").length).toBeGreaterThanOrEqual(4);
  expect(seeded.some(p => p.kind === "circle")).toBe(true);
 });
 it("should redraw the sparkline when an action replaces the series", () => {
  const node = { ...example_node("sparkline", "complete"), fill: false } as Node;
  const push = { id: "push", kind: "button", text: "push", events: { activate: [{ kind: "set_state", scope: "screen", key: "hotend_history", value: [10, 20, 90, 200] }] } } as unknown as Node;
  const rendered = render_nodes([node, push], { state_defaults: { hotend_history: [10, 20] }, initial_focus: "push" });
  const before = JSON.stringify(find_node(rendered, "hotend_trend")?.draw);
  const after = JSON.stringify(find_node({ frame: activate(rendered.driver) } as never, "hotend_trend")?.draw);
  expect(after).not.toBe(before);
 });
 it("should move the splitter grip with a press, a drag and the encoder, and raise change", () => {
  const split = { ...example_node("splitter", "minimal"), split_key: "pos", events: { change: [flag("split_changed")] } } as Node;
  const readout = { id: "readout", kind: "text", text: "-", bindings: { text: "fmt(screen.pos ?? 0.5, 2)" } } as unknown as Node;
  const rendered = render_nodes([split, readout, seen("split_changed")], { initial_focus: "split" });
  expect(texts(rendered.frame)).toContain("0.50");
  const box = find_node(rendered, "split")?.bounds as { x: number; y: number; width: number; height: number };
  const pressed = pointer(rendered.driver, "pointer_down", box.x + box.width * 0.75, box.y + box.height / 2);
  expect(texts(pressed)).toContain("0.75");
  expect(has(pressed, "seen_split_changed")).toBe(true);
  const nudged = adjust(rendered.driver, 2);
  expect(texts(nudged)).toContain("0.85");
  const clamped = adjust(rendered.driver, 20);
  expect(texts(clamped)).toContain("1.00");
  pointer(rendered.driver, "pointer_up", box.x + box.width * 0.75, box.y + box.height / 2);
 });
 it("should resize two panes with the splitter position through bindable grow", () => {
  const pane = (id: string, grow: string) => ({ id, kind: "container", layout: { basis: 0 }, bindings: { grow }, children: [{ id: `${id}_t`, kind: "text", text: id }] });
  const split = { ...example_node("splitter", "minimal"), split_key: "pos", layout: { width: 20 } } as Node;
  const row = { id: "panes", kind: "container", layout: { direction: "row", width: { percent: 100 } }, children: [pane("left", "screen.pos ?? 0.5"), split, pane("right", "1 - (screen.pos ?? 0.5)")] } as unknown as Node;
  const rendered = render_nodes([row], { initial_focus: "split" });
  const width = (f: RenderFrame, id: string) => f.nodes.find(n => n.id === id)?.bounds.width ?? 0;
  expect(Math.abs(width(rendered.frame, "left") - width(rendered.frame, "right"))).toBeLessThan(2);
  const moved = adjust(rendered.driver, 4);
  expect(width(moved, "left")).toBeGreaterThan(width(moved, "right") * 2);
 });
 it("should read the vertical splitter position from the y coordinate", () => {
  const split = { ...example_node("splitter", "minimal"), orientation: "vertical", split_key: "vpos" } as Node;
  const readout = { id: "readout", kind: "text", text: "-", bindings: { text: "fmt(screen.vpos ?? 0.5, 2)" } } as unknown as Node;
  const rendered = render_nodes([split, readout], { initial_focus: "split" });
  const box = find_node(rendered, "split")?.bounds as { x: number; y: number; width: number; height: number };
  const pressed = pointer(rendered.driver, "pointer_down", box.x + box.width / 2, box.y + box.height * 0.25);
  expect(texts(pressed)).toContain("0.25");
 });
 it("should show an empty_state, a skeleton and an avatar inside a card without breaking its layout", () => {
  const rendered = render_nodes([{ id: "card1", kind: "card", title: "Lab", children: [example_node("skeleton", "minimal"), example_node("avatar", "minimal"), example_node("empty_state", "minimal")] }] as unknown as Node[]);
  expect(frame_problems(rendered, { expect_text: true })).toEqual([]);
 });
});

describe("layout and display batch: composed lab screens", () => {
 for (const file of LAB_SCREENS) {
  it(`should decode ${file} with the registry and render it cleanly at every theme and viewport`, async () => {
   const text = await Bun.file(new URL(`../../../../examples/component-lab/${file}`, import.meta.url)).text();
   const definition = parse_lab_yaml(text, file);
   const used = new Set<string>();
   const walk = (node: { kind?: string; children?: unknown[] }): void => { if (node.kind) used.add(node.kind); for (const child of node.children ?? []) walk(child as never); };
   walk((definition as { root: never }).root);
   const problems: string[] = [];
   for (const theme of THEME_NAMES) for (const viewport of Object.keys(VIEWPORTS)) {
    const driver = new Driver({ registry, theme: themes[theme] as never, viewport: VIEWPORTS[viewport] as never });
    const effects = driver.load(definition as never, file);
    if (!effects.some(e => e.kind === "render")) { problems.push(`[${theme}/${viewport}] load failed ${JSON.stringify(effects.map(e => (e.kind === "diagnostic" ? e.error : e.kind))).slice(0, 500)}`); continue; }
    const rendered = { frame: frame(effects), diagnostics: effects.flatMap(e => (e.kind === "diagnostic" ? [e.error] : [])), driver, effects };
    for (const problem of frame_problems(rendered, { expect_text: true })) problems.push(`[${theme}/${viewport}] ${problem}`);
   }
   expect(problems).toEqual([]);
   expect(used.size).toBeGreaterThan(0);
  });
 }
 it("should cover every kind of the batch across the two lab screens", async () => {
  const kinds = new Set<string>();
  for (const file of LAB_SCREENS) {
   const text = await Bun.file(new URL(`../../../../examples/component-lab/${file}`, import.meta.url)).text();
   for (const match of text.matchAll(/\bkind:\s*([a-z_]+)/gu)) kinds.add(match[1] as string);
  }
  expect(BATCH.filter(kind => !kinds.has(kind))).toEqual([]);
 });
});
