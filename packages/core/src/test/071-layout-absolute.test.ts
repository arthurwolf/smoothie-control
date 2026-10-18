// External
import { describe, expect, it } from "bun:test";
// Ours
import type { NodeDefinition } from "@smoothie-control/contracts";
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { decode_screen_value } from "../index.ts";
import { Driver, config, frame, screen } from "./runtime_helpers.ts";

const bounds = (rendered: ReturnType<typeof frame>, id: string) => rendered.nodes.find(n => n.id === id)?.bounds;
function layout(children: readonly NodeDefinition[], container: Record<string, unknown> = {}, overrides = {}) {
 const driver = new Driver(overrides);
 return frame(driver.load(screen("abs", children, { root: { id: "root", kind: "container", layout: { direction: "column", ...container }, children } })));
}
const box = (id: string, layout_: Record<string, unknown>): NodeDefinition => ({ id, kind: "container", layout: layout_ } as NodeDefinition);

describe("absolute positioning", () => {
 it("should remove absolute children from flex flow", () => {
  const r = layout([box("a", { height: 20 }), box("float", { position: "absolute", top: 5, left: 7, width: 30, height: 30 }), box("b", { height: 20 })]);
  expect(bounds(r, "b")?.y).toBe(20);
  expect(bounds(r, "float")).toMatchObject({ x: 7, y: 5, width: 30, height: 30 });
 });
 it("should resolve right and bottom insets against the parent bounds", () => {
  const r = layout([box("corner", { position: "absolute", right: 10, bottom: 4, width: 20, height: 12 })]);
  expect(bounds(r, "corner")).toMatchObject({ x: 320 - 10 - 20, y: 240 - 4 - 12, width: 20, height: 12 });
 });
 it("should stretch between opposite insets when the size is auto", () => {
  const r = layout([box("band", { position: "absolute", left: 10, right: 30, top: 0, height: 8 })]);
  expect(bounds(r, "band")).toMatchObject({ x: 10, width: 280, height: 8 });
 });
 it("should accept percent insets and snap results to 1/64", () => {
  const r = layout([box("pct", { position: "absolute", left: { percent: 25 }, top: { percent: 10 }, width: 10, height: 10 })]);
  expect(bounds(r, "pct")).toMatchObject({ x: 80, y: 24 });
  const odd = layout([box("odd", { position: "absolute", left: 0.001, top: 0, width: 10, height: 10 })]);
  expect(bounds(odd, "odd")?.x).toBe(0);
 });
 it("should not scroll absolute children and should paint by z", () => {
  const r = layout([box("low", { position: "absolute", left: 0, top: 0, width: 10, height: 10, z: 5 }), box("high", { position: "absolute", left: 0, top: 0, width: 10, height: 10, z: 9 }), box("zero", { position: "absolute", left: 0, top: 0, width: 10, height: 10 })]);
  const order = r.nodes.map(n => n.id).filter(id => ["low", "high", "zero"].includes(id));
  expect(order).toEqual(["zero", "low", "high"]);
 });
 it("should keep source order for equal z", () => {
  const r = layout([box("first", { position: "absolute", left: 0, top: 0, width: 4, height: 4 }), box("second", { position: "absolute", left: 0, top: 0, width: 4, height: 4 })]);
  expect(r.nodes.map(n => n.id).filter(id => id === "first" || id === "second")).toEqual(["first", "second"]);
 });
 it("should size a parent without counting absolute children", () => {
  const r = layout([{ id: "wrap", kind: "container", layout: { direction: "column" }, children: [box("fixed", { height: 10, width: 20 }), box("float", { position: "absolute", top: 100, left: 100, width: 80, height: 80 })] } as NodeDefinition], { align: "start" });
  expect(bounds(r, "wrap")?.height).toBe(10);
 });
 it("should lift overlay nodes against the safe rectangle and paint them last", () => {
  const r = layout([{ id: "col", kind: "container", layout: { direction: "column", width: 50, height: 50 }, children: [box("popup", { overlay: true, position: "absolute", left: 0, top: 0, width: 40, height: 40, z: 1 })] } as NodeDefinition, box("after", { height: 10 })]);
  expect(r.nodes[r.nodes.length - 1]?.id).toBe("popup");
  expect(bounds(r, "popup")).toMatchObject({ width: 40, height: 40 });
 });
 it("should honor safe insets for overlays only", () => {
  const r = layout([box("popup", { overlay: true, position: "absolute", left: 0, top: 0, width: 10, height: 10 })], {}, { viewport: { ...config().viewport, safe_insets: { top: 8, right: 0, bottom: 0, left: 6 } } });
  expect(bounds(r, "popup")).toMatchObject({ x: 6, y: 8 });
 });
});

describe("absolute layout validation", () => {
 const load = (layout_: Record<string, unknown>) => { const r = decode_screen_value(screen("v", [box("n", layout_)]) as never, DEFAULT_LIMITS); return r.ok ? "loaded" : r.error.message; };
 it("should accept the new layout fields", () => {
  expect(load({ position: "absolute", top: 1, left: 2, width: 3, height: 4, z: -3 })).toBe("loaded");
 });
 it("should reject insets without absolute positioning", () => {
  expect(load({ top: 1 })).not.toBe("loaded");
  expect(load({ position: "relative", left: 1 })).not.toBe("loaded");
 });
 it("should reject bad inset, z and position values", () => {
  for (const bad of [{ position: "fixed" }, { position: "absolute", top: "5" }, { position: "absolute", top: { percent: 400 } }, { position: "absolute", z: 1.5 }, { position: "absolute", z: 99999 }, { position: "absolute", top: Number.NaN }, { overlay: "yes" }, { overlay: true, position: "relative" }]) expect(load(bad as never)).not.toBe("loaded");
 });
});
