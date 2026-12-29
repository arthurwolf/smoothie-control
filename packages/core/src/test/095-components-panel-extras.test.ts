// External
import { describe, expect, it } from "bun:test";
import { readdirSync } from "node:fs";
// Ours
import type { RenderFrame } from "@smoothie-control/contracts";
import { entries, example_node, matrix_problems, registry_issues, render_node, render_nodes, texts_of, draw_of, type Node } from "./components_helpers.ts";
import { Driver, frame } from "./runtime_helpers.ts";

/** The five panel components added to the library after the 141-kind baseline. */
const KINDS = ["rating", "tooltip", "popover", "speed_dial", "date_picker"] as const;
const CATEGORY: Record<(typeof KINDS)[number], "input" | "display"> = { rating: "input", tooltip: "display", popover: "display", speed_dial: "input", date_picker: "input" };

describe("panel extras: registry", () => {
 it("should define every added kind in its category without registry issues", () => {
  expect(new Set(KINDS).size).toBe(5);
  const mine = registry_issues.filter(issue => KINDS.includes(issue.kind as never));
  expect(mine.map(i => `${i.kind} ${i.code} ${i.path} ${i.message}`)).toEqual([]);
  for (const kind of KINDS) expect(entries.get(kind)?.category).toBe(CATEGORY[kind]);
 });
 it("should keep the 39 archived machine components separate from the active registry", () => {
  const archived = readdirSync(new URL("../../../../contracts/components/archive/machine/",import.meta.url))
   .filter(name => name.endsWith(".yaml")).map(name => name.slice(0,-5));
  expect(archived).toHaveLength(39);
  expect(entries.size).toBe(114);
  expect(new Set([...entries.keys(), ...archived]).size).toBe(153);
  expect([...entries.values()].filter(entry => entry.category === "machine").length).toBe(14);
  expect([...entries.values()].filter(entry => entry.category === "input").length).toBe(35);
  expect([...entries.values()].filter(entry => entry.category === "display").length).toBe(25);
 });
});

describe("panel extras: render matrix", () => {
 for (const kind of KINDS.filter(k => entries.has(k))) for (const which of ["minimal", "complete"] as const) {
  it(`should render the ${which} example of ${kind} cleanly in every theme and viewport`, () => {
   expect(matrix_problems(example_node(kind, which), { expect_text: false })).toEqual([]);
  });
 }
});

// ---------------------------------------------------------------------------------------------------------------------
// Behavior helpers (file-local so the shared harness stays untouched).
// ---------------------------------------------------------------------------------------------------------------------
type Input = Parameters<Driver["send"]>[0];
const activate = (driver: Driver): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } }));
const pointer = (driver: Driver, kind: "pointer_down" | "pointer_up" | "pointer_move", x: number, y: number): RenderFrame => frame(driver.send({ kind: "input", event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x, y } as never } as Input));
const adjust = (driver: Driver, delta: number): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "adjust", source: "encoder", timestamp: driver.now + 1, repeat: false, delta } as never } as Input));
const has = (f: RenderFrame, id: string): boolean => f.nodes.some(node => node.id === id);
const text_of = (f: RenderFrame, id: string): string | undefined => f.nodes.find(node => node.id === id)?.text;
const seen = (key: string): Node => ({ id: `seen_${key}`, kind: "text", text: `fired ${key}`, bindings: { visible: `session.${key} ?? false` } }) as unknown as Node;
const flag = (key: string): unknown => ({ kind: "set_state", scope: "session", key, value: true });
const probe = (key: string): Node => ({ id: `probe_${key}`, kind: "text", text: "", bindings: { text: `concat(screen.${key} ?? 'unset')` } }) as unknown as Node;
const value_of = (f: RenderFrame, key: string): string | undefined => text_of(f, `probe_${key}`);
/** Press at a point given in node-local pixels and release there; returns the frame after the release. */
const tap_px = (driver: Driver, f: RenderFrame, id: string, x: number, y: number): RenderFrame => {
 const box = f.nodes.find(node => node.id === id)?.bounds;
 if (!box) throw new Error(`no node ${id}`);
 pointer(driver, "pointer_down", box.x + x, box.y + y);
 return pointer(driver, "pointer_up", box.x + x, box.y + y);
};
const tap_at = (driver: Driver, f: RenderFrame, id: string, u: number, v = 0.5): RenderFrame => {
 const box = f.nodes.find(node => node.id === id)?.bounds;
 if (!box) throw new Error(`no node ${id}`);
 return tap_px(driver, f, id, box.width * u, box.height * v);
};
const day_texts = (f: RenderFrame, id: string): string[] => (f.nodes.find(node => node.id === id)?.draw ?? []).filter(p => p.kind === "text").map(p => p.text);

describe("panel extras: date_picker", () => {
 const picker = (extra: Record<string, unknown> = {}): Node => ({ id: "dp", kind: "date_picker", label: "Date", bind: "dp_v", view_key: "dp_view", size: "small", ...extra }) as unknown as Node;
 const cell = (c: number, hdr: number, wk: number, col: number, row: number): [number, number] => [col * c + c / 2, hdr + wk + row * c + c / 2];
 it("should draw the month and year, the weekday names and every day of the opening month", () => {
  const rendered = render_nodes([picker({ initial: 261016 })], {});
  const texts = day_texts(rendered.frame, "dp");
  expect(texts).toContain("Oct 2026");
  expect(texts.filter(t => /^\d+$/u.test(t)).length).toBe(31);
  expect(texts.slice(1, 8)).toEqual(["Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"]);
 });
 it("should place the first of the month in the right weekday column for either week start", () => {
  // 1 October 2026 is a Thursday: column 3 with Monday first, column 4 with Sunday first, column 5 with Saturday first.
  for (const [week_start, column] of [["monday", 3], ["sunday", 4], ["saturday", 5]] as const) {
   const rendered = render_nodes([picker({ initial: 261016, week_start }), probe("dp_v")], {});
   const [x, y] = cell(24, 28, 18, column, 0);
   expect(value_of(tap_px(rendered.driver, rendered.frame, "dp", x, y), "dp_v")).toBe("261001");
  }
 });
 it("should choose a day by tap, raise change and ignore taps on empty cells and outside the range", () => {
  const rendered = render_nodes([picker({ initial: 261016, min: 261005, max: 261020, events: { change: [flag("dp_changed")] } }), probe("dp_v"), seen("dp_changed")], {});
  expect(value_of(rendered.frame, "dp_v")).toBe("261016");
  const [x18, y18] = cell(24, 28, 18, 6, 2); // Sunday 18 October (Monday first)
  const picked = tap_px(rendered.driver, rendered.frame, "dp", x18, y18);
  expect(value_of(picked, "dp_v")).toBe("261018");
  expect(has(picked, "seen_dp_changed")).toBe(true);
  const [x1, y1] = cell(24, 28, 18, 3, 0); // 1 October is before min
  expect(value_of(tap_px(rendered.driver, picked, "dp", x1, y1), "dp_v")).toBe("261018");
  const [x_empty, y_empty] = cell(24, 28, 18, 0, 0); // empty cell before the first of the month
  expect(value_of(tap_px(rendered.driver, picked, "dp", x_empty, y_empty), "dp_v")).toBe("261018");
 });
 it("should step months and years with the header chevrons and stop at the minimum and maximum", () => {
  const rendered = render_nodes([picker({ initial: 261016, min: 260901, max: 270228 }), probe("dp_view.year"), probe("dp_view.month")], {});
  const header = (col: number): [number, number] => [col * 24 + 12, 14];
  let current = tap_px(rendered.driver, rendered.frame, "dp", ...header(5));
  expect(value_of(current, "dp_view.month")).toBe("11");
  expect(day_texts(current, "dp")).toContain("Nov 2026");
  current = tap_px(rendered.driver, current, "dp", ...header(6));
  // max is 28 February 2027: a year forward from November 2026 stops at February 2027 and stays there.
  expect(day_texts(current, "dp")).toContain("Feb 2027");
  expect(value_of(current, "dp_view.year")).toBe("2027");
  expect(value_of(current, "dp_view.month")).toBe("2");
  current = tap_px(rendered.driver, current, "dp", ...header(6));
  expect(day_texts(current, "dp")).toContain("Feb 2027");
  current = tap_px(rendered.driver, current, "dp", ...header(0));
  current = tap_px(rendered.driver, current, "dp", ...header(0));
  expect(day_texts(current, "dp")).toContain("Sep 2026");
  current = tap_px(rendered.driver, current, "dp", ...header(1));
  expect(day_texts(current, "dp")).toContain("Sep 2026");
 });
 it("should handle leap years: 29 days in February 2028 and 28 in 2027", () => {
  const dim = (initial: number): number => day_texts(render_nodes([picker({ initial, max: 991231 })], {}).frame, "dp").filter(t => /^\d+$/u.test(t)).length;
  expect(dim(280215)).toBe(29);
  expect(dim(270215)).toBe(28);
  expect(dim(260215)).toBe(28);
  expect(dim(215)).toBe(29); // 15 February 2000: divisible by 400
  expect(dim(1215)).toBe(31); // 15 December 2000
  expect(dim(970215)).toBe(28); // 15 February 2097
 });
 it("should move the chosen day with the encoder, stay inside the shown month and respect min and max", () => {
  const rendered = render_nodes([picker({ initial: 261030, max: 261031 }), probe("dp_v")], { initial_focus: "dp" });
  expect(value_of(adjust(rendered.driver, 1), "dp_v")).toBe("261031");
  expect(value_of(adjust(rendered.driver, 5), "dp_v")).toBe("261031");
  expect(value_of(adjust(rendered.driver, -10), "dp_v")).toBe("261021");
 });
});

describe("panel extras: rating", () => {
 const rating = (extra: Record<string, unknown> = {}): Node => ({ id: "rt", kind: "rating", label: "Quality", bind: "rt_v", size: "small", ...extra }) as unknown as Node;
 // Small size: symbols are 24 px wide at 30 px spacing.
 it("should set a whole symbol on tap, raise change and commit, and clear to zero with the encoder", () => {
  const rendered = render_nodes([rating({ events: { change: [flag("rt_changed")], commit: [flag("rt_committed")] } }), probe("rt_v"), seen("rt_changed"), seen("rt_committed")], { initial_focus: "rt" });
  const tapped = tap_px(rendered.driver, rendered.frame, "rt", 3 * 30 + 10, 10);
  expect(value_of(tapped, "rt_v")).toBe("4");
  expect(has(tapped, "seen_rt_changed")).toBe(true);
  expect(has(tapped, "seen_rt_committed")).toBe(true);
  expect(value_of(adjust(rendered.driver, -1), "rt_v")).toBe("3");
  expect(value_of(adjust(rendered.driver, -9), "rt_v")).toBe("0");
  expect(value_of(adjust(rendered.driver, 9), "rt_v")).toBe("5");
 });
 it("should give half steps with allow_half and follow max", () => {
  const rendered = render_nodes([rating({ allow_half: true, max: 3 }), probe("rt_v")], { initial_focus: "rt" });
  expect(value_of(tap_px(rendered.driver, rendered.frame, "rt", 30 + 5, 10), "rt_v")).toBe("1.5");
  expect(value_of(tap_px(rendered.driver, rendered.frame, "rt", 30 + 20, 10), "rt_v")).toBe("2");
  expect(value_of(adjust(rendered.driver, 1), "rt_v")).toBe("2.5");
  expect(value_of(adjust(rendered.driver, 10), "rt_v")).toBe("3");
 });
 it("should show the initial value and ignore taps when readonly or disabled", () => {
  const filled = (extra: Record<string, unknown>): number => draw_of(render_node(rating({ initial: 2, ...extra })), "rt").filter(p => (p as { color?: string }).color !== undefined).length;
  expect(filled({})).toBeGreaterThan(0);
  for (const extra of [{ readonly: true }, { disabled: true }]) {
   const rendered = render_nodes([rating({ initial: 2, ...extra }), probe("rt_v")], {});
   expect(value_of(tap_px(rendered.driver, rendered.frame, "rt", 4 * 30 + 10, 10), "rt_v")).toBe("2");
  }
 });
});

const all_texts = (f: RenderFrame): string[] => f.nodes.flatMap(node => [...(node.text ? [node.text] : []), ...(node.draw ?? []).flatMap(p => (p.kind === "text" ? [p.text] : []))]);

describe("panel extras: tooltip and popover", () => {
 const wrapped = (kind: "tooltip" | "popover", extra: Record<string, unknown> = {}): Node => ({
  id: "tp", kind, open_key: "tp_open", ...(kind === "tooltip" ? { text: "Heated bed" } : { title: "Details", body: [{ id: "tp_text", kind: "label", text: "Stable for 2 minutes" }] }),
  clearance: 100, children: [{ id: "tp_label", kind: "label", text: "Bed 60 C" }], ...extra,
 }) as unknown as Node;
 it("should show the tooltip text only while open and open it with a tap", () => {
  const rendered = render_nodes([wrapped("tooltip", { events: { show: [flag("tp_shown")], hide: [flag("tp_hidden")] } }), probe("tp_open"), seen("tp_shown"), seen("tp_hidden")], {});
  expect(all_texts(rendered.frame)).not.toContain("Heated bed");
  const opened = tap_at(rendered.driver, rendered.frame, "tp", 0.5);
  expect(value_of(opened, "tp_open")).toBe("true");
  expect(all_texts(opened)).toContain("Heated bed");
  expect(has(opened, "seen_tp_shown")).toBe(true);
  const closed = tap_at(rendered.driver, opened, "tp", 0.5);
  expect(value_of(closed, "tp_open")).toBe("false");
  expect(all_texts(closed)).not.toContain("Heated bed");
  expect(has(closed, "seen_tp_hidden")).toBe(true);
 });
 it("should start the tooltip open with open and keep the wrapped content", () => {
  const rendered = render_nodes([wrapped("tooltip", { open: true })], {});
  expect(all_texts(rendered.frame)).toEqual(expect.arrayContaining(["Heated bed", "Bed 60 C"]));
 });
 it("should show the popover title and body only while open and close it from its close button", () => {
  const rendered = render_nodes([wrapped("popover", { events: { open: [flag("tp_opened")], close: [flag("tp_closed")] } }), probe("tp_open"), seen("tp_opened"), seen("tp_closed")], {});
  expect(all_texts(rendered.frame)).not.toContain("Details");
  const opened = tap_at(rendered.driver, rendered.frame, "tp", 0.5);
  expect(all_texts(opened)).toEqual(expect.arrayContaining(["Details", "Stable for 2 minutes", "Bed 60 C"]));
  expect(has(opened, "seen_tp_opened")).toBe(true);
  expect(opened.nodes.find(node => node.id === "tp.close")?.bounds.height).toBeGreaterThanOrEqual(28);
  const closed = tap_at(rendered.driver, opened, "tp.close", 0.5);
  expect(value_of(closed, "tp_open")).toBe("false");
  expect(all_texts(closed)).not.toContain("Details");
  expect(has(closed, "seen_tp_closed")).toBe(true);
 });
 it("should not show a close button when closable is off", () => {
  const rendered = render_nodes([wrapped("popover", { open: true, closable: false })], {});
  expect(rendered.frame.nodes.some(node => node.id === "tp.close")).toBe(false);
 });
});

describe("panel extras: speed_dial", () => {
 const dial = (extra: Record<string, unknown> = {}): Node => ({
  id: "sd", kind: "speed_dial", label: "Add", icon: "icons/tools.png", bind: "sd_pick", open_key: "sd_open",
  items: [{ key: "a", text: "Alpha", icon: "icons/file.png" }, { key: "b", text: "Beta", icon: "icons/focus-2.png", enabled: false }, { key: "c", text: "Gamma", icon: "icons/focus-2.png" }], ...extra,
 }) as unknown as Node;
 const watchers = (): Node[] => [probe("sd_open"), probe("sd_pick"), seen("sd_select"), seen("sd_opened"), seen("sd_closed")];
 const events = { select: [flag("sd_select")], open: [flag("sd_opened")], close: [flag("sd_closed")] };
 it("should open from the main button, list the actions, pick one, raise select and close again", () => {
  const rendered = render_nodes([dial({ events }), ...watchers()], {});
  expect(has(rendered.frame, "sd.lead_row.0")).toBe(false);
  const opened = tap_at(rendered.driver, rendered.frame, "sd.main", 0.5);
  expect(value_of(opened, "sd_open")).toBe("true");
  expect(has(opened, "seen_sd_opened")).toBe(true);
  expect(all_texts(opened)).toEqual(expect.arrayContaining(["Alpha", "Beta", "Gamma"]));
  const picked = tap_at(rendered.driver, opened, "sd.lead_mini.2", 0.5);
  expect(value_of(picked, "sd_pick")).toBe("c");
  expect(has(picked, "seen_sd_select")).toBe(true);
  expect(value_of(picked, "sd_open")).toBe("false");
  expect(has(picked, "seen_sd_closed")).toBe(true);
  expect(has(picked, "sd.lead_row.0")).toBe(false);
 });
 it("should not pick a disabled action and should close from the close button", () => {
  const rendered = render_nodes([dial({ events, open: true }), ...watchers()], {});
  expect(value_of(tap_at(rendered.driver, rendered.frame, "sd.lead_mini.1", 0.5), "sd_pick")).toBe("");
  const closed = tap_at(rendered.driver, rendered.frame, "sd.main_close", 0.5);
  expect(value_of(closed, "sd_open")).toBe("false");
  expect(has(closed, "seen_sd_closed")).toBe(true);
 });
 it("should stay open after a pick with close_on_select off", () => {
  const rendered = render_nodes([dial({ open: true, close_on_select: false }), ...watchers()], {});
  const picked = tap_at(rendered.driver, rendered.frame, "sd.lead_mini.0", 0.5);
  expect(value_of(picked, "sd_pick")).toBe("a");
  expect(value_of(picked, "sd_open")).toBe("true");
 });
 it("should place the actions on the side of direction and the main button in the corner", () => {
  const where = (extra: Record<string, unknown>): { main: { x: number; y: number }; item: { x: number; y: number } } => {
   const rendered = render_nodes([dial({ open: true, ...extra })], {});
   const main = rendered.frame.nodes.find(node => node.id === "sd.main_close")?.bounds;
   const item = rendered.frame.nodes.find(node => node.id === "sd.lead_mini.0" || node.id === "sd.trail_mini.0")?.bounds;
   if (!main || !item) throw new Error("dial parts missing");
   return { main, item };
  };
  const up = where({ direction: "up" });
  expect(up.item.y).toBeLessThan(up.main.y);
  const down = where({ direction: "down", corner: "top_end" });
  expect(down.item.y).toBeGreaterThan(down.main.y);
  const start = where({ direction: "start" });
  expect(start.item.x).toBeLessThan(start.main.x);
  const end = where({ direction: "end", corner: "bottom_start" });
  expect(end.item.x).toBeGreaterThan(end.main.x);
  expect(where({ corner: "bottom_start" }).main.x).toBeLessThan(where({ corner: "bottom_end" }).main.x);
 });
 it("should ignore taps when disabled", () => {
  const rendered = render_nodes([dial({ disabled: true }), ...watchers()], {});
  expect(value_of(tap_at(rendered.driver, rendered.frame, "sd.main", 0.5), "sd_open")).toBe("false");
 });
});
