// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type ControlScheme, type CoreEffect, type DrawPrimitive, type InputEvent, type NodeDefinition, type RenderFrame, type RenderNode, type RuntimeConfig } from "@smoothie-control/contracts";
import { route_input } from "../input/input_router.ts";
import { focus_order, spatial_target } from "../input/focus.ts";
import { hit_test } from "../layout/hit_test.ts";
import { blip_ease, hint_targets } from "../render/decorations.ts";
import { dirty_regions } from "../render/invalidation.ts";
import { animation_fps, frame_interval } from "../runtime/animation.ts";
import { Driver, config, screen } from "./runtime_helpers.ts";

const FAST = { ...DEFAULT_LIMITS, max_animation_fps: 20 };
const lit = (style?: Record<string, string>) => ({ foreground: "#112233", ...style });
const menu = (): NodeDefinition[] => ["a", "b", "c"].map(id => ({ id, kind: "button", text: id, style: lit(), layout: { height: 30 } }) as NodeDefinition);
const last_frame = (effects: readonly CoreEffect[]): RenderFrame => {
 const render = [...effects].reverse().find(effect => effect.kind === "render");
 if (!render || render.kind !== "render") throw new Error("Expected a rendered frame");
 return render.frame;
};
const renders = (effects: readonly CoreEffect[]) => effects.some(effect => effect.kind === "render");
const decorations = (frame: RenderFrame, prefix = "~") => frame.nodes.filter(node => node.decoration === true && node.id.startsWith(prefix));
const ids = (nodes: readonly RenderNode[]) => nodes.map(node => node.id);
/** Drive input with a timestamp equal to the dispatch time, as hosts do. */
function press(driver: Driver, event: Record<string, unknown>, elapsed = 1) {
 return driver.send({ kind: "input", event: { source: "keyboard", repeat: false, ...event, timestamp: driver.now + elapsed } as unknown as InputEvent }, elapsed);
}
function loaded(children: readonly NodeDefinition[], overrides: Partial<RuntimeConfig> = {}, extra: Record<string, unknown> = {}) {
 const driver = new Driver({ limits: FAST, ...overrides });
 const effects = driver.load(screen("controls", children, { initial_focus: "b", ...extra }));
 return { driver, frame: last_frame(effects) };
}
const box = (x: number, y: number, width: number, height: number) => ({ x, y, width, height });
/** Hand-built frame node: only geometry matters to the spatial rule. */
const stub = (id: string, x: number, y: number, w = 10, h = 10): RenderNode => ({ id, kind: "button", bounds: box(x, y, w, h), clip: box(x, y, w, h), style: {}, interaction: { enabled: true, focused: false, pressed: false, busy: false, unknown: false }, a11y: { label: id } });

describe("damage from changing key hints", () => {
 it("should damage inserted and removed hint bounds without repainting retained content", () => {
  const { frame } = loaded(menu(), { controls: "cross" });
  const previous = { ...frame, nodes: [stub("content", 0, 0), stub("~hint.a", 20, 20)] };
  const next = { ...frame, nodes: [stub("content", 0, 0), stub("~hint.b", 40, 40)] };
  expect(dirty_regions(previous, next, DEFAULT_LIMITS)).toEqual([box(40, 40, 10, 10), box(20, 20, 10, 10)]);
 });
 it("should repaint when retained nodes change paint order even if a hint is also added", () => {
  const { frame } = loaded(menu(), { controls: "cross" });
  const a = stub("a", 0, 0), b = stub("b", 0, 0);
  expect(dirty_regions({ ...frame, nodes: [a, b] }, { ...frame, nodes: [b, a, stub("~hint.b", 20, 20)] }, DEFAULT_LIMITS))
   .toEqual([box(0, 0, frame.viewport.width, frame.viewport.height)]);
 });
 it("should keep a focus change with replaced key hints within local damage", () => {
  const { driver, frame } = loaded(menu(), { controls: "encoder" });
  const next = last_frame(press(driver, { kind: "focus_next" }));
  expect(ids(decorations(next))).not.toEqual(ids(decorations(frame)));
  expect(next.dirty_regions).not.toContainEqual(box(0, 0, next.viewport.width, next.viewport.height));
  expect(next.dirty_regions.length).toBeGreaterThan(0);
 });
});

describe("decoration layer (section 1)", () => {
 it("should append decoration canvases with the documented shape after all content nodes", () => {
  const { frame } = loaded(menu(), { controls: "cross" });
  const first = frame.nodes.findIndex(node => node.decoration === true);
  expect(first).toBeGreaterThan(0);
  expect(frame.nodes.slice(first).every(node => node.decoration === true)).toBe(true);
  const hint = frame.nodes.find(node => node.id === "~hint.a") as RenderNode;
  expect(hint.kind).toBe("canvas");
  expect(hint.style).toEqual({ foreground: "#112233", background: "#00000000" });
  expect(hint.interaction).toEqual({ enabled: false, focused: false, pressed: false, busy: false, unknown: false });
  expect(hint.a11y).toEqual({ label: "", role: "presentation" });
  expect(hint.clip).toEqual(hint.bounds);
 });
 it("should keep decorations out of focus order and hit testing", () => {
  const { frame, driver } = loaded(menu(), { controls: "cross" });
  const definitions = new Map(menu().map(node => [node.id, node]));
  expect(focus_order(frame, definitions)).toEqual(["a", "b", "c"]);
  const hint = frame.nodes.find(node => node.id === "~hint.a") as RenderNode;
  expect(hit_test(frame, hint.bounds.x + 2, hint.bounds.y + 2)?.id).toBe("a");
  expect(driver.runtime.get_snapshot().focus_id).toBe("b");
 });
});

describe("control schemes and key hints (sections 2 and 4)", () => {
 it("should show no hints for the none scheme and when controls is omitted", () => {
  expect(decorations(loaded(menu()).frame)).toEqual([]);
  expect(decorations(loaded(menu(), { controls: "none" }).frame)).toEqual([]);
 });
 it("should hint the up and down neighbours of the focused node for cross", () => {
  const { frame } = loaded(menu(), { controls: "cross" });
  expect(ids(decorations(frame, "~hint."))).toEqual(["~hint.a", "~hint.c"]);
 });
 it("should draw the documented up triangle on a 16 px key cap", () => {
  const { frame } = loaded(menu(), { controls: "cross" });
  const hint = frame.nodes.find(node => node.id === "~hint.a") as RenderNode;
  // Button a: 320 x 30 at the origin; s = min(16, max(8, floor(30 - 8))) = 16 at x = 320 - 6 - 16, y = 15 - 8.
  expect(hint.bounds).toEqual(box(298, 7, 16, 16));
  expect(hint.draw).toEqual([
   { kind: "rounded_rect", x: 0, y: 0, width: 16, height: 16, radius: 4, color: "#11223338" },
   { kind: "triangle", points: [{ x: 8, y: 3.515625 }, { x: 3.515625, y: 11.515625 }, { x: 12.484375, y: 11.515625 }], color: "#112233b3" },
  ]);
 });
 it("should draw down, left and right triangles mirrored around the cap center", () => {
  const { frame } = loaded(menu(), { controls: "cross" });
  const down = (frame.nodes.find(node => node.id === "~hint.c") as RenderNode).draw?.[1] as DrawPrimitive;
  expect(down).toEqual({ kind: "triangle", points: [{ x: 8, y: 12.484375 }, { x: 3.515625, y: 4.484375 }, { x: 12.484375, y: 4.484375 }], color: "#112233b3" });
 });
 it("should map left and right through spatial targets in a row of buttons", () => {
  const row = ["a", "b", "c"].map(id => ({ id, kind: "button", style: lit(), layout: { basis: 0, grow: 1, height: 30 } }) as NodeDefinition);
  const { frame } = loaded(row, { controls: "cross" }, { root: { id: "root", kind: "container", layout: { direction: "row" }, children: row } });
  expect(ids(decorations(frame, "~hint."))).toEqual(["~hint.a", "~hint.c"]);
  const glyph = (id: string) => (frame.nodes.find(node => node.id === id) as RenderNode).draw?.[1] as unknown as { points: { x: number; y: number }[] };
  expect(glyph("~hint.a").points[0]).toEqual({ x: 3.515625, y: 8 });
  expect(glyph("~hint.c").points[0]).toEqual({ x: 12.484375, y: 8 });
 });
 it("should hint next as cw and previous as ccw for the encoder with a ring arc", () => {
  const { frame } = loaded(menu(), { controls: "encoder" });
  expect(ids(decorations(frame, "~hint."))).toEqual(["~hint.a", "~hint.c"]);
  const cw = (frame.nodes.find(node => node.id === "~hint.c") as RenderNode).draw as DrawPrimitive[];
  expect(cw[1]).toEqual({ kind: "triangle", points: [{ x: 8, y: 15.046875 }, { x: 3.515625, y: 7.046875 }, { x: 12.484375, y: 7.046875 }], color: "#112233b3" });
  expect(cw[2]).toEqual({ kind: "ring", x: 8, y: 8, radius: 4.484375, thickness: 1.921875, color: "#112233b3", start_angle: 180, end_angle: 360 });
  const ccw = (frame.nodes.find(node => node.id === "~hint.a") as RenderNode).draw as DrawPrimitive[];
  expect(ccw[1]).toEqual({ kind: "triangle", points: [{ x: 8, y: 0.953125 }, { x: 3.515625, y: 8.953125 }, { x: 12.484375, y: 8.953125 }], color: "#112233b3" });
  expect(ccw[2]).toMatchObject({ kind: "ring", start_angle: 0, end_angle: 180 });
 });
 it("should give two nodes one encoder hint and a lone node none", () => {
  const two = loaded(menu().slice(0, 2), { controls: "encoder" }).frame;
  expect(ids(decorations(two, "~hint."))).toEqual(["~hint.a"]);
  const one = loaded([{ id: "b", kind: "button", style: lit() }], { controls: "encoder" }).frame;
  expect(decorations(one, "~hint.")).toEqual([]);
 });
 it("should hint only the next node with the next glyph for two_button", () => {
  const { frame } = loaded(menu(), { controls: "two_button" });
  expect(ids(decorations(frame, "~hint."))).toEqual(["~hint.c"]);
  const draw = (frame.nodes.find(node => node.id === "~hint.c") as RenderNode).draw as DrawPrimitive[];
  expect(draw[1]).toEqual({ kind: "triangle", points: [{ x: 10.875, y: 8 }, { x: 2.875, y: 3.515625 }, { x: 2.875, y: 12.484375 }], color: "#112233b3" });
  expect(draw[2]).toEqual({ kind: "rect", x: 12.15625, y: 3.515625, width: 1.921875, height: 8.953125, color: "#112233b3" });
 });
 it("should hint the nodes the first move reaches when nothing is focused", () => {
  const { frame } = loaded(menu(), { controls: "cross" }, { initial_focus: undefined });
  const cross = hint_targets(frame, ["a", "b", "c"], undefined, "cross");
  expect([...cross]).toEqual([["c", "up"], ["a", "down"]]);
  expect([...hint_targets(frame, ["a", "b", "c"], undefined, "two_button")]).toEqual([["a", "next"]]);
  expect(ids(decorations(frame, "~hint."))).toEqual(["~hint.a", "~hint.c"]);
 });
 it("should size the key cap from the clipped height and clamp it to 8..16", () => {
  const short = ["a", "b"].map(id => ({ id, kind: "button", style: lit(), layout: { height: 14 } }) as NodeDefinition);
  const { frame } = loaded(short, { controls: "two_button" }, { initial_focus: "a" });
  const hint = frame.nodes.find(node => node.id === "~hint.b") as RenderNode;
  expect(hint.bounds.width).toBe(8);
  expect(hint.bounds.height).toBe(8);
  expect(hint.bounds.y).toBe(14 + 7 - 4);
 });
 it("should rebuild the frame when the scheme changes and reject unknown schemes", () => {
  const { driver, frame } = loaded(menu());
  expect(decorations(frame)).toEqual([]);
  for (const [scheme, expected] of [["cross", 2], ["encoder", 2], ["two_button", 1], ["none", 0]] as const) {
   const next = last_frame(driver.send({ kind: "controls_changed", scheme }));
   expect(decorations(next, "~hint.").length).toBe(expected);
  }
  const result = driver.runtime.dispatch({ kind: "controls_changed", scheme: "wheel" as ControlScheme, now_ms: driver.now + 1 });
  expect(result.ok).toBe(false);
  if (!result.ok) expect(result.error.code).toBe("invalid_config");
 });
 it("should move hints with focus", () => {
  const { driver } = loaded(menu(), { controls: "cross" });
  const next = last_frame(press(driver, { kind: "focus_move", direction: "down" }));
  expect(next.focus_id).toBe("c");
  expect(ids(decorations(next, "~hint."))).toEqual(["~hint.b"]);
 });
});

describe("spatial target (section 3)", () => {
 const grid = [stub("a", 0, 0), stub("b", 20, 0), stub("c", 0, 20), stub("d", 20, 20)];
 const order = ["a", "b", "c", "d"];
 it("should pick the nearest node in each direction", () => {
  const frame = { nodes: grid };
  expect(spatial_target(frame, order, "a", "right")).toBe("b");
  expect(spatial_target(frame, order, "a", "down")).toBe("c");
  expect(spatial_target(frame, order, "d", "left")).toBe("c");
  expect(spatial_target(frame, order, "d", "up")).toBe("b");
 });
 it("should return undefined when nothing lies in that direction", () => {
  const frame = { nodes: grid };
  expect(spatial_target(frame, order, "a", "up")).toBeUndefined();
  expect(spatial_target(frame, order, "a", "left")).toBeUndefined();
  expect(spatial_target(frame, order, "d", "down")).toBeUndefined();
 });
 it("should require a primary delta above 1/64", () => {
  const frame = { nodes: [stub("a", 0, 0), stub("b", 1 / 64, 0), stub("c", 2 / 64, 0)] };
  expect(spatial_target(frame, ["a", "b", "c"], "a", "right")).toBe("c");
 });
 it("should weigh the secondary axis twice", () => {
  // From the origin: b is 30 right and 10 down (score 50); c is 40 right and 0 down (score 40).
  const frame = { nodes: [stub("a", 0, 0), stub("b", 30, 10), stub("c", 40, 0)] };
  expect(spatial_target(frame, ["a", "b", "c"], "a", "right")).toBe("c");
 });
 it("should break equal scores by focus-order index", () => {
  // b scores 20 + 2 * 10 = 40 and c scores 40 + 0: a tie.
  const frame = { nodes: [stub("a", 0, 0), stub("b", 20, 10), stub("c", 40, 0)] };
  expect(spatial_target(frame, ["a", "b", "c"], "a", "right")).toBe("b");
  expect(spatial_target(frame, ["a", "c", "b"], "a", "right")).toBe("c");
 });
 it("should use bounds centers and skip nodes with an empty clip", () => {
  const hidden = { ...stub("b", 20, 0), clip: box(20, 0, 0, 10) };
  const wide = { ...stub("w", 20, 0, 40, 10), clip: box(20, 0, 40, 10) };
  expect(spatial_target({ nodes: [stub("a", 0, 0), hidden, wide] }, ["a", "b", "w"], "a", "right")).toBe("w");
 });
 it("should start from the first node for down and right and the last for up and left without focus", () => {
  const frame = { nodes: grid };
  expect(["down", "right"].map(d => spatial_target(frame, order, undefined, d as "down"))).toEqual(["a", "a"]);
  expect(["up", "left"].map(d => spatial_target(frame, order, undefined, d as "up"))).toEqual(["d", "d"]);
  expect(spatial_target(frame, [], undefined, "down")).toBeUndefined();
 });
});

describe("focus_move routing (section 2)", () => {
 const { frame } = loaded(menu());
 const definitions = new Map(menu().map(node => [node.id, node]));
 const event = (direction: "up" | "down" | "left" | "right", timestamp: number, repeat = false): InputEvent => ({ kind: "focus_move", direction, source: "button", timestamp, repeat });
 it("should move focus spatially and leave it when there is no target", () => {
  const down = route_input({ event: event("down", 0), state: { focus_id: "b" }, frame, definitions, instance_id: 1 });
  expect(down.state.focus_id).toBe("c");
  const left = route_input({ event: event("left", 0), state: { focus_id: "b" }, frame, definitions, instance_id: 1 });
  expect(left.state.focus_id).toBe("b");
 });
 it("should apply the repeat gate per direction", () => {
  const first = route_input({ event: event("down", 0), state: { focus_id: "a" }, frame, definitions, instance_id: 1 });
  expect(first.state.focus_id).toBe("b");
  const early = route_input({ event: event("down", 200, true), state: first.state, frame, definitions, instance_id: 1 });
  expect(early.state.focus_id).toBe("b");
  const delayed = route_input({ event: event("down", 350, true), state: early.state, frame, definitions, instance_id: 1 });
  expect(delayed.state.focus_id).toBe("c");
  const other = route_input({ event: event("up", 500, true), state: delayed.state, frame, definitions, instance_id: 1 });
  expect(other.state.focus_id).toBe("c");
  const soon = route_input({ event: event("down", 400, true), state: delayed.state, frame, definitions, instance_id: 1 });
  expect(soon.state.focus_id).toBe("c");
 });
 it("should reject an unknown direction before routing", () => {
  const driver = new Driver();
  driver.load(screen("controls", menu()));
  const result = driver.runtime.dispatch({ kind: "input", now_ms: driver.now + 1, event: { kind: "focus_move", direction: "diagonal", source: "button", timestamp: driver.now + 1, repeat: false } as unknown as InputEvent });
  expect(result.ok).toBe(false);
 });
});

describe("scroll-more indicators (section 5)", () => {
 const items = (n: number) => Array.from({ length: n }, (_, i) => ({ key: `k${i}`, text: `Item ${i}` }));
 const scroller = (extra: Record<string, unknown> = {}): NodeDefinition[] => [{ id: "sc", kind: "container", style: lit(), layout: { overflow: "scroll", height: 60, direction: "column" }, children: ["x", "y", "z", "w", "v"].map(id => ({ id, kind: "button", layout: { height: 30 } })), ...extra } as unknown as NodeDefinition];
 const more = (frame: RenderFrame) => ids(decorations(frame, "~more."));
 const scrolled = (driver: Driver, dy: number, dx = 0) => last_frame(press(driver, { kind: "scroll", node_id: "sc", dx, dy, source: "touch" }));
 it("should show only the bottom indicator at the top of a vertical scroll container", () => {
  expect(more(loaded(scroller(), {}, { initial_focus: undefined }).frame)).toEqual(["~more.sc.bottom"]);
 });
 it("should show both sides in the middle and only the top at the end", () => {
  const { driver } = loaded(scroller(), {}, { initial_focus: undefined });
  expect(more(scrolled(driver, 40))).toEqual(["~more.sc.top", "~more.sc.bottom"]);
  expect(more(scrolled(driver, 1000))).toEqual(["~more.sc.top"]);
 });
 it("should treat offsets within 1/64 as not scrolled", () => {
  const { driver } = loaded(scroller(), {}, { initial_focus: undefined });
  expect(more(scrolled(driver, 1 / 64))).toEqual(["~more.sc.bottom"]);
  expect(more(scrolled(driver, 1 / 64))).toEqual(["~more.sc.top", "~more.sc.bottom"]);
 });
 it("should show the right indicator for a horizontal overflow", () => {
  const row = [{ id: "sc", kind: "container", style: lit(), layout: { overflow: "scroll", direction: "row", width: 100, height: 40 }, children: ["x", "y", "z"].map(id => ({ id, kind: "button", layout: { width: 60, height: 40 } })) } as unknown as NodeDefinition];
  const { driver, frame } = loaded(row, {}, { initial_focus: undefined });
  expect(more(frame)).toEqual(["~more.sc.right"]);
  expect(more(scrolled(driver, 0, 30))).toEqual(["~more.sc.left", "~more.sc.right"]);
 });
 it("should show nothing when the content fits", () => {
  const fit = scroller({ layout: { overflow: "scroll", height: 200, direction: "column" } });
  expect(more(loaded(fit, {}, { initial_focus: undefined }).frame)).toEqual([]);
 });
 it("should mark hidden items of a windowed list", () => {
  const list = (window_start: number, selected_key?: string) => [{ id: "list", kind: "list", style: lit(), items: items(10), window_size: 4, window_start, ...(selected_key ? { selected_key } : {}), layout: { height: 80 } } as unknown as NodeDefinition];
  expect(more(loaded(list(0, "k0"), {}, { initial_focus: undefined }).frame)).toEqual(["~more.list.bottom"]);
  expect(more(loaded(list(3, "k4"), {}, { initial_focus: undefined }).frame)).toEqual(["~more.list.top", "~more.list.bottom"]);
  expect(more(loaded(list(6, "k9"), {}, { initial_focus: undefined }).frame)).toEqual(["~more.list.top"]);
  const all = [{ id: "list", kind: "list", style: lit(), items: items(3), window_size: 4, layout: { height: 80 } } as unknown as NodeDefinition];
  expect(more(loaded(all, {}, { initial_focus: undefined }).frame)).toEqual([]);
 });
 it("should place the pill on the clipped edge and draw the chevron toward the hidden side", () => {
  const { driver } = loaded(scroller(), {}, { initial_focus: undefined });
  driver.now = 999;
  const frame = last_frame(press(driver, { kind: "scroll", node_id: "sc", dx: 0, dy: 40 }, 1));
  // now_ms = 1000: phase 0, offset 0. The container is 320 x 60 at the origin.
  const top = frame.nodes.find(node => node.id === "~more.sc.top") as RenderNode;
  const bottom = frame.nodes.find(node => node.id === "~more.sc.bottom") as RenderNode;
  expect(top.bounds).toEqual(box(146, 0, 28, 14));
  expect(bottom.bounds).toEqual(box(146, 46, 28, 14));
  expect(top.draw).toEqual([
   { kind: "rounded_rect", x: 0, y: 4, width: 28, height: 10, radius: 5, color: "#11223359" },
   { kind: "polyline", points: [{ x: 10, y: 11 }, { x: 14, y: 7 }, { x: 18, y: 11 }], color: "#112233b3", width: 2 },
  ]);
  expect(bottom.draw).toEqual([
   { kind: "rounded_rect", x: 0, y: 0, width: 28, height: 10, radius: 5, color: "#11223359" },
   { kind: "polyline", points: [{ x: 10, y: 3 }, { x: 14, y: 7 }, { x: 18, y: 3 }], color: "#112233b3", width: 2 },
  ]);
 });
 it("should orient side indicators vertically with the chevron pointing outward", () => {
  const row = [{ id: "sc", kind: "container", style: lit(), layout: { overflow: "scroll", direction: "row", width: 100, height: 40 }, children: ["x", "y", "z"].map(id => ({ id, kind: "button", layout: { width: 60, height: 40 } })) } as unknown as NodeDefinition];
  const { driver } = loaded(row, {}, { initial_focus: undefined });
  driver.now = 999;
  const frame = last_frame(press(driver, { kind: "scroll", node_id: "sc", dx: 30, dy: 0 }, 1));
  const left = frame.nodes.find(node => node.id === "~more.sc.left") as RenderNode;
  const right = frame.nodes.find(node => node.id === "~more.sc.right") as RenderNode;
  expect(left.bounds).toEqual(box(0, 6, 14, 28));
  expect(right.bounds).toEqual(box(86, 6, 14, 28));
  expect(left.draw?.[0]).toEqual({ kind: "rounded_rect", x: 4, y: 0, width: 10, height: 28, radius: 5, color: "#11223359" });
  expect(left.draw?.[1]).toMatchObject({ points: [{ x: 11, y: 10 }, { x: 7, y: 14 }, { x: 11, y: 18 }] });
  expect(right.draw?.[0]).toMatchObject({ x: 0, y: 0, width: 10, height: 28 });
  expect(right.draw?.[1]).toMatchObject({ points: [{ x: 3, y: 10 }, { x: 7, y: 14 }, { x: 3, y: 18 }] });
 });
 it("should append hints before indicators in owner order", () => {
  const children = [...scroller(), { id: "tail", kind: "button", style: lit(), layout: { height: 20 } } as NodeDefinition];
  const { frame } = loaded(children, { controls: "two_button" }, { initial_focus: "x" });
  expect(ids(decorations(frame))).toEqual(["~hint.y", "~more.sc.bottom"]);
 });
});

describe("blip animation (section 5)", () => {
 it("should ease the triangle wave in and out", () => {
  expect([0, 125, 250, 375, 500, 625].map(blip_ease)).toEqual([0, 0.5, 1, 0.5, 0, 0.5]);
  expect(blip_ease(62.5)).toBeCloseTo(0.125, 12);
  expect(blip_ease(187.5)).toBeCloseTo(0.875, 12);
 });
 it("should move the pill by 4 * e pixels toward the hidden edge at phases 0, 0.25, 0.5 and 0.75", () => {
  const rows = [["0", 1000, 4, 28], ["0.25", 1125, 2, 28], ["0.5", 1250, 0, 28], ["0.75", 1375, 2, 28]] as const;
  const { driver } = loaded([{ id: "sc", kind: "container", style: lit(), layout: { overflow: "scroll", height: 60, direction: "column" }, children: ["x", "y", "z", "w", "v"].map(id => ({ id, kind: "button", layout: { height: 30 } })) } as unknown as NodeDefinition], {}, { initial_focus: undefined });
  press(driver, { kind: "scroll", node_id: "sc", dx: 0, dy: 40 });
  for (const [, at, top_y] of rows) {
   const frame = last_frame(driver.send({ kind: "tick" }, at - driver.now));
   const top = frame.nodes.find(node => node.id === "~more.sc.top") as RenderNode;
   const bottom = frame.nodes.find(node => node.id === "~more.sc.bottom") as RenderNode;
   expect((top.draw?.[0] as { y: number }).y).toBe(top_y);
   expect((bottom.draw?.[0] as { y: number }).y).toBe(4 - top_y);
  }
 });
 it("should request min(20, max_animation_fps) while an indicator exists and combine with screen animation by max", () => {
  const frame = loaded([{ id: "sc", kind: "container", layout: { overflow: "scroll", height: 60 }, children: ["x", "y", "z"].map(id => ({ id, kind: "button", layout: { height: 30 } })) } as unknown as NodeDefinition], {}, { initial_focus: undefined }).frame;
  const session = (limit: number, animate?: number) => animation_fps({ definition: { animate: animate === undefined ? undefined : { fps: animate } } as never, definitions: new Map(), frame }, { ...DEFAULT_LIMITS, max_animation_fps: limit });
  expect(session(60)).toBe(20);
  expect(session(12)).toBe(12);
  expect(session(0)).toBe(0);
  expect(session(60, 30)).toBe(30);
  expect(animation_fps({ definition: {} as never, definitions: new Map(), frame: { ...frame, nodes: frame.nodes.filter(node => node.decoration !== true) } }, FAST)).toBe(0);
 });
 it("should produce a new frame on ticks at most once per 50 ms while an indicator is visible", () => {
  const { driver } = loaded([{ id: "sc", kind: "container", style: lit(), layout: { overflow: "scroll", height: 60 }, children: ["x", "y", "z"].map(id => ({ id, kind: "button", layout: { height: 30 } })) } as unknown as NodeDefinition], {}, { initial_focus: undefined });
  expect(frame_interval(20)).toBe(50);
  const loaded_at = driver.now;
  expect(driver.runtime.get_snapshot().next_deadline_ms).toBe(loaded_at + 50);
  expect(renders(driver.send({ kind: "tick" }, 49))).toBe(false);
  const frame = last_frame(driver.send({ kind: "tick" }, loaded_at + 50 - driver.now));
  const again = driver.send({ kind: "tick" }, 10);
  expect(renders(again)).toBe(false);
  expect(frame.nodes.some(node => node.id === "~more.sc.bottom")).toBe(true);
  const stamps = [] as number[];
  for (let i = 0; i < 4; i++) { const effects = driver.send({ kind: "tick" }, 50); stamps.push(last_frame(effects).revision); }
  expect(stamps.every((revision, i) => i === 0 || revision === (stamps[i - 1] as number) + 1)).toBe(true);
 });
 it("should not animate when no indicator exists", () => {
  const { driver } = loaded(menu(), { controls: "cross" });
  expect(driver.runtime.get_snapshot().next_deadline_ms).toBeUndefined();
  expect(renders(driver.send({ kind: "tick" }, 500))).toBe(false);
 });
});

describe("pointer region on round displays (section 6)", () => {
 const viewport = (round_layout?: RenderFrame["viewport"]["round_layout"]): RenderFrame["viewport"] => ({ width: 100, height: 100, scale: 1, shape: "round", density: 1, orientation: "portrait", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 }, ...(round_layout ? { round_layout } : {}) });
 const frame_with = (v: RenderFrame["viewport"]): RenderFrame => ({ revision: 1, viewport: v, nodes: [stub("full", 0, 0, 100, 100)], dirty_regions: [] });
 it("should accept points up to the chord circle radius, snap(50 * 0.98) = 49, from the center", () => {
  const frame = frame_with(viewport());
  expect(hit_test(frame, 50, 50)?.id).toBe("full");
  expect(hit_test(frame, 99, 50)?.id).toBe("full");
  expect(hit_test(frame, 99.5, 50)).toBeUndefined();
  expect(hit_test(frame, 50, 1)?.id).toBe("full");
  expect(hit_test(frame, 50, 0.5)).toBeUndefined();
  expect(hit_test(frame, 90, 75)?.id).toBe("full");
  expect(hit_test(frame, 95, 80)).toBeUndefined();
 });
 it("should keep the inscribed safe square for the safe_square and fractal layouts and for rectangles", () => {
  for (const v of [viewport({ kind: "safe_square" }), viewport({ kind: "fractal", depth: 2 })]) {
   const frame = frame_with(v);
   expect(hit_test(frame, 90, 75)).toBeUndefined();
   expect(hit_test(frame, 80, 80)?.id).toBe("full");
  }
  expect(hit_test(frame_with({ ...viewport(), shape: "rect" }), 2, 2)?.id).toBe("full");
 });
 it("should center the circle inside the safe insets", () => {
  const v = { ...viewport(), width: 120, safe_insets: { top: 0, right: 0, bottom: 0, left: 20 } };
  const frame: RenderFrame = { ...frame_with(v), nodes: [stub("full", 0, 0, 120, 100)] };
  // Region width 100: center (70, 50), radius 49.
  expect(hit_test(frame, 118, 50)?.id).toBe("full");
  expect(hit_test(frame, 21, 50)?.id).toBe("full");
  expect(hit_test(frame, 20, 50)).toBeUndefined();
 });
});

describe("reserved hint gutter (section 2.1)", () => {
 const inset = (frame: RenderFrame, id: string) => (frame.nodes.find(node => node.id === id) as RenderNode).content_inset_right;
 it("should reserve cap size + right inset + 2 px on every focusable button while a scheme is active", () => {
  const { frame } = loaded(menu(), { controls: "cross" });
  expect(["a", "b", "c"].map(id => inset(frame, id))).toEqual([24, 24, 24]);
  expect(inset(frame, "~hint.a")).toBeUndefined();
 });
 it("should reserve nothing without a control scheme", () => {
  expect(["a", "b", "c"].map(id => inset(loaded(menu(), { controls: "none" }).frame, id))).toEqual([undefined, undefined, undefined]);
  expect(["a", "b", "c"].map(id => inset(loaded(menu()).frame, id))).toEqual([undefined, undefined, undefined]);
 });
 it("should keep the gutter constant as focus moves, so labels do not jitter", () => {
  const { driver, frame } = loaded(menu(), { controls: "encoder" });
  const before = ["a", "b", "c"].map(id => inset(frame, id));
  const after = last_frame(press(driver, { kind: "focus_next" }));
  expect(["a", "b", "c"].map(id => inset(after, id))).toEqual(before);
  expect(before).toEqual([24, 24, 24]);
 });
 it("should skip nodes narrower than three gutters", () => {
  const narrow = ["a", "b"].map(id => ({ id, kind: "button", text: id, style: lit(), layout: { height: 30, width: 60 } }) as NodeDefinition);
  const { frame } = loaded(narrow, { controls: "cross" });
  expect([inset(frame, "a"), inset(frame, "b")]).toEqual([undefined, undefined]);
 });
});
