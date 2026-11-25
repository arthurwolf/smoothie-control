// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type CoreEffect, type InputEvent, type NodeDefinition, type RenderFrame, type RenderNode } from "@smoothie-control/contracts";
import { Driver, screen } from "./runtime_helpers.ts";

const FAST = { ...DEFAULT_LIMITS, max_animation_fps: 20 };
const lit = () => ({ foreground: "#112233" });
const last_frame = (effects: readonly CoreEffect[]): RenderFrame => {
 const render = [...effects].reverse().find(effect => effect.kind === "render");
 if (!render || render.kind !== "render") throw new Error("Expected a rendered frame");
 return render.frame;
};
const press = (driver: Driver, event: Record<string, unknown>) => last_frame(driver.send({ kind: "input", event: { source: "keyboard", repeat: false, ...event, timestamp: driver.now + 1 } as unknown as InputEvent }, 1));
const node = (frame: RenderFrame, id: string): RenderNode => {
 const found = frame.nodes.find(candidate => candidate.id === id);
 if (!found) throw new Error(`No node ${id}`);
 return found;
};
const whole = (frame: RenderFrame, id: string): boolean => {
 const { bounds, clip } = node(frame, id);
 return clip.width >= bounds.width && clip.height >= bounds.height && bounds.width > 0 && bounds.height > 0;
};
const more = (frame: RenderFrame) => frame.nodes.filter(candidate => candidate.id.startsWith("~more.")).map(candidate => candidate.id);
const buttons = (names: readonly string[], layout: Record<string, unknown>) => names.map(id => ({ id, kind: "button", text: id, style: lit(), layout }) as NodeDefinition);
function load(children: readonly NodeDefinition[], container: Record<string, unknown>) {
 const driver = new Driver({ limits: FAST });
 const effects = driver.load(screen("reveal", [{ id: "sc", kind: "container", style: lit(), layout: container, children } as unknown as NodeDefinition], { initial_focus: children[0]?.id }));
 return { driver, frame: last_frame(effects) };
}
const NAMES = ["a", "b", "c", "d", "e"] as const;

describe("focus reveal (controls-and-indicators-v0.1 section 7)", () => {
 it("should keep the focused entry fully visible while stepping down and back up a column", () => {
  const { driver, frame } = load(buttons(NAMES, { height: 30 }), { overflow: "scroll", height: 60, direction: "column" });
  expect(more(frame)).toEqual(["~more.sc.bottom"]);
  let current = frame;
  for (const id of NAMES.slice(1)) {
   current = press(driver, { kind: "focus_next" });
   expect(current.focus_id).toBe(id);
   expect(whole(current, id)).toBe(true);
  }
  expect(more(current)).toEqual(["~more.sc.top"]);
  for (const id of [...NAMES].reverse().slice(1)) {
   current = press(driver, { kind: "focus_previous" });
   expect(current.focus_id).toBe(id);
   expect(whole(current, id)).toBe(true);
  }
  expect(more(current)).toEqual(["~more.sc.bottom"]);
 });
 it("should reach hidden entries with arrow keys and spatial moves", () => {
  const { driver } = load(buttons(NAMES, { height: 30 }), { overflow: "scroll", height: 60, direction: "column" });
  let current = press(driver, { kind: "key", key: "ArrowDown", pressed: true, modifiers: [] });
  current = press(driver, { kind: "focus_move", direction: "down" });
  current = press(driver, { kind: "focus_move", direction: "down" });
  expect(current.focus_id).toBe("d");
  expect(whole(current, "d")).toBe(true);
 });
 it("should wrap from the last entry back to the first and show the top", () => {
  const { driver } = load(buttons(NAMES, { height: 30 }), { overflow: "scroll", height: 60, direction: "column" });
  let current = press(driver, { kind: "focus_previous" });
  expect(current.focus_id).toBe("e");
  expect(whole(current, "e")).toBe(true);
  current = press(driver, { kind: "focus_next" });
  expect(current.focus_id).toBe("a");
  expect(node(current, "a").bounds.y).toBe(node(current, "sc").bounds.y);
 });
 it("should reveal along the horizontal axis of a row", () => {
  const { driver } = load(buttons(NAMES, { width: 60 }), { overflow: "scroll", direction: "row", width: 100, height: 40 });
  let current = press(driver, { kind: "focus_next" });
  current = press(driver, { kind: "focus_next" });
  current = press(driver, { kind: "focus_next" });
  expect(current.focus_id).toBe("d");
  expect(whole(current, "d")).toBe(true);
 });
 it("should scroll a wrapped grid by whole rows to the focused cell", () => {
  const { driver } = load(buttons(["a", "b", "c", "d", "e", "f"], { width: 90, height: 50, shrink: 0 }), { overflow: "scroll", direction: "row", wrap: true, gap: 4, width: 190, height: 100 });
  let current: RenderFrame | undefined;
  for (let step = 0; step < 5; step++) current = press(driver, { kind: "focus_next" });
  expect(current?.focus_id).toBe("f");
  expect(whole(current as RenderFrame, "f")).toBe(true);
 });
 it("should not move the list when focus did not change or a pointer taps", () => {
  const { driver, frame } = load(buttons(NAMES, { height: 30 }), { overflow: "scroll", height: 60, direction: "column" });
  const after = press(driver, { kind: "activate" });
  expect(node(after, "a").bounds).toEqual(node(frame, "a").bounds);
 });
 it("should let wheel scrolling move focus to a visible entry instead of snapping the list back", () => {
  const { driver } = load(buttons(NAMES, { height: 30 }), { overflow: "scroll", height: 60, direction: "column" });
  let current = press(driver, { kind: "scroll", node_id: "sc", dx: 0, dy: 90, source: "pointer" });
  expect(whole(current, current.focus_id as string)).toBe(true);
  expect(current.focus_id).not.toBe("a");
  const focused = current.focus_id;
  const position = node(current, "sc").bounds.y;
  current = press(driver, { kind: "focus_previous" });
  expect(current.focus_id).not.toBe(focused);
  expect(whole(current, current.focus_id as string)).toBe(true);
  expect(position).toBe(node(current, "sc").bounds.y);
 });
 it("should keep focus on a node that stays at least partly visible after a scroll", () => {
  const { driver } = load(buttons(NAMES, { height: 30 }), { overflow: "scroll", height: 60, direction: "column" });
  const current = press(driver, { kind: "scroll", node_id: "sc", dx: 0, dy: 10, source: "pointer" });
  expect(current.focus_id).toBe("a");
 });
 it("should reveal a selected list row below the scrolling viewport", () => {
  const row_height = 22;
  const list: NodeDefinition = {
   id: "programs", kind: "list", layout: { height: NAMES.length * row_height, shrink: 0 },
   items: NAMES.map(key => ({ key, text: key }))
  };
  const { driver, frame } = load([list], { overflow: "scroll", height: 50, direction: "column" });
  const viewport = node(frame, "sc").bounds;
  let current = frame;
  for (const name of NAMES.slice(1)) {
   current = press(driver, { kind: "focus_move", direction: "down" });
   const rendered = node(current, "programs");
   expect(rendered.selected_key).toBe(name);
   const top = rendered.bounds.y + NAMES.indexOf(name) * row_height;
   expect(top).toBeGreaterThanOrEqual(viewport.y);
   expect(top + row_height).toBeLessThanOrEqual(viewport.y + viewport.height);
  }
 });
});
