// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type ControlScheme, type CoreEffect, type CoreEvent, type DrawPrimitive, type InputEvent, type NodeDefinition, type RenderFrame, type RenderNode, type RuntimeConfig } from "@smoothie-control/contracts";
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
 it("should keep a focus change with replaced key hints within local damage", () => {
  const { driver, frame } = loaded(menu(), { controls: "encoder" });
  const next = last_frame(press(driver, { kind: "focus_next" }));
  expect(ids(decorations(next))).not.toEqual(ids(decorations(frame)));
  expect(next.dirty_regions).not.toContainEqual(box(0, 0, next.viewport.width, next.viewport.height));
  expect(next.dirty_regions.length).toBeGreaterThan(0);
 });
});

describe("live input availability", () => {
 it("updates declared touch and keyboard capabilities without replacing the screen", () => {
  const children: NodeDefinition[] = [
   {id: "touch", kind: "text", text: "Touch", visible_when: "capabilities.input_touch"},
   {id: "keyboard", kind: "text", text: "Keyboard", visible_when: "capabilities.input_keyboard"},
   {id: "b", kind: "button", text: "Keep focus"},
  ];
  const {driver, frame} = loaded(children, {capabilities: {input_touch: true, input_keyboard: false}});
  const before = driver.runtime.get_snapshot();
  expect(ids(frame.nodes)).toContain("touch");
  expect(ids(frame.nodes)).not.toContain("keyboard");
  const next = last_frame(driver.send({kind: "input_availability_changed", touch: false, keyboard: true}));
  expect(ids(next.nodes)).not.toContain("touch");
  expect(ids(next.nodes)).toContain("keyboard");
  expect(driver.runtime.get_snapshot().screen_instance_id).toBe(before.screen_instance_id);
  expect(driver.runtime.get_snapshot().focus_id).toBe(before.focus_id);
 });
 it("rejects undeclared capabilities and malformed input without changing the screen", () => {
  const {driver} = loaded(menu(), {capabilities: {input_touch: true}});
  const before = driver.runtime.get_snapshot();
  for (const event of [
   {kind: "input_availability_changed", touch: false, keyboard: true},
   {kind: "input_availability_changed", touch: false, keyboard: "true"},
   {kind: "input_availability_changed", touch: false},
  ]) {
   const result = driver.runtime.dispatch({...event, now_ms: driver.now + 1} as unknown as CoreEvent);
   expect(result.ok).toBe(false);
   if (!result.ok) expect(result.error.code).toBe("invalid_config");
   expect(driver.runtime.get_snapshot().revision).toBe(before.revision);
  }
 });
 it("retains an in-progress text draft when availability changes", () => {
  const driver = new Driver({capabilities: {input_touch: true, input_keyboard: true}});
  driver.load(screen("draft", [{id: "edit", kind: "text_input", value: "saved"}], {initial_focus: "edit"}));
  driver.send({kind: "input", event: {kind: "text", source: "keyboard", timestamp: driver.now + 1, repeat: false, text: "draft", edit_mode: "replace"}});
  const changed = last_frame(driver.send({kind: "input_availability_changed", touch: false, keyboard: true}));
  expect(changed.nodes.find(node => node.id === "edit")?.value).toBe("draft");
  const canceled = last_frame(driver.send({kind: "input", event: {kind: "back", source: "keyboard", timestamp: driver.now + 1, repeat: false}}));
  expect(canceled.nodes.find(node => node.id === "edit")?.value).toBe("saved");
 });
 it("updates a suspended screen when it is restored", () => {
  const driver = new Driver({capabilities: {input_touch: true, input_keyboard: false}});
  driver.load(screen("first", [{id: "touch", kind: "text", visible_when: "capabilities.input_touch"}]));
  const instance = driver.runtime.get_snapshot().screen_instance_id;
  driver.load(screen("second", [{id: "second", kind: "text"}]));
  driver.send({kind: "input_availability_changed", touch: false, keyboard: true});
  const restored = last_frame(driver.send({kind: "input", event: {kind: "back", source: "keyboard", timestamp: driver.now + 1, repeat: false}}));
  expect(ids(restored.nodes)).not.toContain("touch");
  expect(driver.runtime.get_snapshot().screen_instance_id).toBe(instance);
 });
 it("keeps the explicit availability override until automatic detection is selected", () => {
  const driver = new Driver({capabilities: {input_touch: true, input_keyboard: false}});
  driver.load(screen("override", [{id: "touch", kind: "text", visible_when: "capabilities.input_touch"}]));
  driver.send({kind: "host_root_changed", root: "settings", value: {inputs: {touch: "available"}}});
  const forced = last_frame(driver.send({kind: "input_availability_changed", touch: false, keyboard: false}));
  expect(ids(forced.nodes)).toContain("touch");
  const automatic = last_frame(driver.send({kind: "host_root_changed", root: "settings", value: {inputs: {touch: "auto"}}}));
  expect(ids(automatic.nodes)).not.toContain("touch");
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
 it("should prefer a button in the same row over a closer diagonal action", () => {
  const corner = (id: string): NodeDefinition => ({ id, kind: "button", layout: { basis: 0, grow: 1, height: 44 } });
  const { driver, frame } = loaded([], { controls: "cross", viewport: { ...config().viewport, width: 460 } }, {
   initial_focus: "rear-right",
   root: {
    id: "root", kind: "container", layout: { direction: "column", width: 460, gap: 6 },
    children: [
     { id: "rear-row", kind: "container", layout: { direction: "row", height: 44, gap: 6 },
      children: [corner("rear-left"), corner("rear-right")] },
     { id: "mesh", kind: "button", layout: { height: 44 } },
    ],
   },
  });
  expect(ids(decorations(frame, "~hint."))).toContain("~hint.rear-left");
  expect(last_frame(press(driver, { kind: "focus_move", direction: "left", source: "button" })).focus_id).toBe("rear-left");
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
 it("should pass over a canvas without events and keep one with events reachable", () => {
  const { driver, frame } = loaded([
   { id: "b", kind: "button", text: "First", layout: { height: 30 } },
   { id: "illustration", kind: "canvas", layout: { height: 50 } },
   { id: "surface", kind: "canvas", layout: { height: 50 }, events: { press: [{ kind: "back" }] } },
  ], { controls: "two_button" });
  expect(ids(decorations(frame, "~hint."))).toEqual(["~hint.surface"]);
  expect(last_frame(press(driver, { kind: "focus_next" })).focus_id).toBe("surface");
 });
});

describe("focus_move routing (section 2)", () => {
 const event = (direction: "up" | "down" | "left" | "right", timestamp: number, repeat = false): InputEvent => ({ kind: "focus_move", direction, source: "button", timestamp, repeat });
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
 it("should keep scroll indicators clear of visible rows throughout scroll travel", () => {
  const { driver, frame } = loaded(scroller(), {}, { initial_focus: undefined });
  const frames = [frame, scrolled(driver, 40), scrolled(driver, 1000)];
  for (const current of frames) {
   const rows = current.nodes.filter(node => node.kind === "button" && node.clip.width > 0 && node.clip.height > 0);
   const indicators = decorations(current, "~more.sc.");
   expect(rows.length).toBeGreaterThan(0);
   expect(indicators.length).toBeGreaterThan(0);
   for (const marker of indicators) {
    for (const row of rows) {
     const overlapWidth = Math.min(row.clip.x + row.clip.width, marker.clip.x + marker.clip.width) - Math.max(row.clip.x, marker.clip.x);
     const overlapHeight = Math.min(row.clip.y + row.clip.height, marker.clip.y + marker.clip.height) - Math.max(row.clip.y, marker.clip.y);
     expect({ row: row.id, marker: marker.id, overlaps: overlapWidth > 0 && overlapHeight > 0 })
      .toEqual({ row: row.id, marker: marker.id, overlaps: false });
    }
   }
  }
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
  const { frame } = loaded(list(3, "k4"), {}, { initial_focus: undefined });
  expect(more(frame)).toEqual(["~more.list.top", "~more.list.bottom"]);
  const visible = frame.nodes.find(node => node.id === "list") as RenderNode;
  expect(visible.list_keys).toEqual(["k3", "k4", "k5", "k6"]);
  expect(visible.selected_key).toBe("k4");
  const [top, bottom] = decorations(frame, "~more.list.") as [RenderNode, RenderNode];
  expect(top.clip.y + top.clip.height).toBeLessThanOrEqual(visible.clip.y);
  expect(bottom.clip.y).toBeGreaterThanOrEqual(visible.clip.y + visible.clip.height);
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
  expect(top.bounds).toEqual(box(146, 0, 28, 6));
  expect(bottom.bounds).toEqual(box(146, 54, 28, 6));
  expect(top.draw).toEqual([
   { kind: "rounded_rect", x: 0, y: 1, width: 28, height: 5, radius: 2.5, color: "#11223359" },
   { kind: "polyline", points: [{ x: 10, y: 4.5 }, { x: 14, y: 2.5 }, { x: 18, y: 4.5 }], color: "#112233b3", width: 1 },
  ]);
  expect(bottom.draw).toEqual([
   { kind: "rounded_rect", x: 0, y: 0, width: 28, height: 5, radius: 2.5, color: "#11223359" },
   { kind: "polyline", points: [{ x: 10, y: 1.5 }, { x: 14, y: 3.5 }, { x: 18, y: 1.5 }], color: "#112233b3", width: 1 },
  ]);
 });
 it("should orient side indicators vertically with the chevron pointing outward", () => {
  const row = [{ id: "sc", kind: "container", style: lit(), layout: { overflow: "scroll", direction: "row", width: 100, height: 40 }, children: ["x", "y", "z"].map(id => ({ id, kind: "button", layout: { width: 60, height: 40 } })) } as unknown as NodeDefinition];
  const { driver } = loaded(row, {}, { initial_focus: undefined });
  driver.now = 999;
  const frame = last_frame(press(driver, { kind: "scroll", node_id: "sc", dx: 30, dy: 0 }, 1));
  const left = frame.nodes.find(node => node.id === "~more.sc.left") as RenderNode;
  const right = frame.nodes.find(node => node.id === "~more.sc.right") as RenderNode;
  expect(left.bounds).toEqual(box(0, 6, 6, 28));
  expect(right.bounds).toEqual(box(94, 6, 6, 28));
  expect(left.draw?.[0]).toEqual({ kind: "rounded_rect", x: 1, y: 0, width: 5, height: 28, radius: 2.5, color: "#11223359" });
  expect(left.draw?.[1]).toMatchObject({ points: [{ x: 4.5, y: 10 }, { x: 2.5, y: 14 }, { x: 4.5, y: 18 }] });
  expect(right.draw?.[0]).toMatchObject({ x: 0, y: 0, width: 5, height: 28 });
  expect(right.draw?.[1]).toMatchObject({ points: [{ x: 1.5, y: 10 }, { x: 3.5, y: 14 }, { x: 1.5, y: 18 }] });
 });
 it("should append hints before indicators in owner order", () => {
  const children = [...scroller(), { id: "tail", kind: "button", style: lit(), layout: { height: 20 } } as NodeDefinition];
  const { frame } = loaded(children, { controls: "two_button" }, { initial_focus: "x" });
  expect(ids(decorations(frame))).toEqual(["~hint.y", "~more.sc.bottom"]);
 });
});

describe("blip animation (section 5)", () => {
 it("should move the pill by e pixels toward the hidden edge at phases 0, 0.25, 0.5 and 0.75", () => {
  const rows = [["0", 1000, 1], ["0.25", 1125, 0.5], ["0.5", 1250, 0], ["0.75", 1375, 0.5]] as const;
  const { driver } = loaded([{ id: "sc", kind: "container", style: lit(), layout: { overflow: "scroll", height: 60, direction: "column" }, children: ["x", "y", "z", "w", "v"].map(id => ({ id, kind: "button", layout: { height: 30 } })) } as unknown as NodeDefinition], {}, { initial_focus: undefined });
  press(driver, { kind: "scroll", node_id: "sc", dx: 0, dy: 40 });
  for (const [, at, top_y] of rows) {
   const frame = last_frame(driver.send({ kind: "tick" }, at - driver.now));
   const top = frame.nodes.find(node => node.id === "~more.sc.top") as RenderNode;
   const bottom = frame.nodes.find(node => node.id === "~more.sc.bottom") as RenderNode;
   expect((top.draw?.[0] as { y: number }).y).toBe(top_y);
   expect((bottom.draw?.[0] as { y: number }).y).toBe(1 - top_y);
  }
 });
 it("should produce a new frame on ticks at most once per 50 ms while an indicator is visible", () => {
  const { driver } = loaded([{ id: "sc", kind: "container", style: lit(), layout: { overflow: "scroll", height: 60 }, children: ["x", "y", "z"].map(id => ({ id, kind: "button", layout: { height: 30 } })) } as unknown as NodeDefinition], {}, { initial_focus: undefined });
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
 it("should reserve the hint gutter on editable values even before they receive a hint", () => {
  const editable = [
   { id: "a", kind: "text_input", value: "Synthetic long field value", layout: { height: 36, width: 144 } },
   { id: "b", kind: "button", text: "Review", layout: { height: 30, width: 90 } },
   { id: "c", kind: "number_input", value: 123456789.1, layout: { height: 32, width: 108 } },
  ] satisfies NodeDefinition[];
  const { driver, frame } = loaded(editable, { controls: "cross" });
  expect([inset(frame, "a"), inset(frame, "c")]).toEqual([24, 24]);
  expect(ids(decorations(frame, "~hint."))).toEqual(["~hint.a", "~hint.c"]);
  const moved = last_frame(press(driver, { kind: "focus_move", direction: "down" }));
  expect([inset(moved, "a"), inset(moved, "c")]).toEqual([24, 24]);
  expect(ids(decorations(moved, "~hint."))).not.toContain("~hint.c");
 });
 it("should keep medium captions readable while directional hints are enabled", () => {
  const caption = [
   { id: "a", kind: "button", text: "Job details", layout: { height: 40, width: 110 } },
   { id: "b", kind: "button", text: "Tool options", layout: { height: 40, width: 120 } },
   { id: "c", kind: "button", text: "Tool options", layout: { height: 40, width: 160 } },
  ] satisfies NodeDefinition[];
  const { driver, frame } = loaded(caption, { controls: "cross" });
  try {
   expect([inset(frame, "a"), inset(frame, "b"), inset(frame, "c")])
    .toEqual([undefined, undefined, 24]);
   const moved = last_frame(press(driver, { kind: "focus_move", direction: "up" }));
   expect(moved.focus_id).toBe("a");
   expect([inset(moved, "a"), inset(moved, "b"), inset(moved, "c")])
    .toEqual([undefined, undefined, 24]);
  } finally { driver.runtime.dispose(); }
 });
 it("should fade a key hint that shares an unreserved caption area", () => {
  const narrow: NodeDefinition[] = [
   { id: "a", kind: "button", text: "Refresh", style: lit(), layout: { height: 30, width: 65 } },
   { id: "b", kind: "button", text: "Review", style: lit(), layout: { height: 30, width: 60 } },
   { id: "c", kind: "button", text: "Continue", style: lit(), layout: { height: 30, width: 90 } },
  ];
  const { driver, frame } = loaded(narrow, { controls: "cross" });
  expect([inset(frame, "a"), inset(frame, "b")]).toEqual([undefined, undefined]);
  const hints = decorations(frame, "~hint.");
  expect(ids(hints)).toEqual(["~hint.a", "~hint.c"]);
  expect(hints[0]?.draw?.[0]).toMatchObject({ kind: "rounded_rect", color: "#11223312" });
  expect(hints[0]?.draw?.[1]).toMatchObject({ kind: "triangle", color: "#1122333b" });
  const moved = last_frame(press(driver, { kind: "focus_move", direction: "up" }));
  expect(moved.focus_id).toBe("a");
 });
});

it("keeps a navigation hint out of a canvas's central movement region when the canvas reserves a corner", () => {
 const { frame } = loaded([
  { id: "b", kind: "button", text: "First", layout: { height: 30 } },
  { id: "surface", kind: "canvas", layout: { height: 260, width: 260 },
   extensions: { "smoothie-control:hint-placement": "bottom-right" }, events: { press: [{ kind: "back" }] } },
 ], { controls: "two_button" });
 const surface = frame.nodes.find(node => node.id === "surface");
 const hint = frame.nodes.find(node => node.id === "~hint.surface");
 if (!surface || !hint) throw new Error("Missing interactive canvas or navigation hint");
 expect(hint.bounds.y).toBeGreaterThanOrEqual(surface.bounds.y + surface.bounds.height - 24);
 expect(hint.clip).toEqual(hint.bounds);
});
