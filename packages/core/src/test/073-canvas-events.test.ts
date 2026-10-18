// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type CoreEffect, type InputEvent, type NodeDefinition } from "@smoothie-control/contracts";
import { decode_screen_value } from "../index.ts";
import { Driver, frame, screen } from "./runtime_helpers.ts";

const set = (key: string, value: unknown) => ({ kind: "set_state", scope: "screen", key, value });
const readouts = ["px", "py", "pu", "pv", "pdx", "pdy", "pp", "d", "w", "log"].map(key => ({ id: `r_${key}`, kind: "value", bindings: { value: `screen.${key}` } }));
function pad_screen(events: Record<string, unknown[]>, kind = "canvas", extra: Record<string, unknown> = {}) {
 const pad = { id: "pad", kind, layout: { width: 100, height: 50 }, ...(kind === "canvas" ? { draw: [] } : { draw: [] }), events, ...extra } as unknown as NodeDefinition;
 return screen("pad", [pad, ...(readouts as unknown as NodeDefinition[])], { initial_focus: "pad", state_defaults: { px: -1, py: -1, pu: -1, pv: -1, pdx: 0, pdy: 0, pp: false, d: 0, w: 0, log: "" } });
}
const pointer = (kind: "pointer_down" | "pointer_move" | "pointer_up" | "pointer_cancel", driver: Driver, x: number, y: number): InputEvent => ({ kind, timestamp: driver.now + 1, source: "pointer", repeat: false, id: 1, x, y }) as InputEvent;
const value = (effects: readonly CoreEffect[], key: string) => frame(effects).nodes.find(n => n.id === `r_${key}`)?.value;
const send = (driver: Driver, event: InputEvent) => driver.send({ kind: "input", event });
const all_events = {
 press: [set("px", { expr: "pointer.x" }), set("py", { expr: "pointer.y" }), set("pp", { expr: "pointer.pressed" }), set("log", { expr: "concat(screen.log, 'P')" })],
 drag: [set("pu", { expr: "pointer.u" }), set("pv", { expr: "pointer.v" }), set("pdx", { expr: "pointer.dx" }), set("pdy", { expr: "pointer.dy" }), set("log", { expr: "concat(screen.log, 'D')" })],
 release: [set("pp", { expr: "pointer.pressed" }), set("log", { expr: "concat(screen.log, 'R')" })],
};

describe("canvas pointer events", () => {
 it("should deliver node-local press coordinates to the press actions", () => {
  const driver = new Driver();
  driver.load(pad_screen(all_events));
  const effects = send(driver, pointer("pointer_down", driver, 30, 20));
  expect(value(effects, "px")).toBe(30);
  expect(value(effects, "py")).toBe(20);
  expect(value(effects, "pp")).toBe(true);
 });
 it("should deliver drag and release in order and keep capture outside the node", () => {
  const driver = new Driver();
  driver.load(pad_screen(all_events));
  send(driver, pointer("pointer_down", driver, 10, 10));
  const moved = send(driver, pointer("pointer_move", driver, 60, 30));
  expect(value(moved, "pu")).toBe(0.6);
  expect(value(moved, "pv")).toBe(0.6);
  expect(value(moved, "pdx")).toBe(50);
  expect(value(moved, "pdy")).toBe(20);
  const outside = send(driver, pointer("pointer_move", driver, 400, -80));
  expect(value(outside, "pu")).toBe(1);
  expect(value(outside, "pv")).toBe(0);
  const released = send(driver, pointer("pointer_up", driver, 400, -80));
  expect(value(released, "pp")).toBe(false);
  expect(value(released, "log")).toBe("PDDR");
 });
 it("should not deliver drag without a press and should stop after release", () => {
  const driver = new Driver();
  driver.load(pad_screen(all_events));
  const idle = send(driver, pointer("pointer_move", driver, 20, 20));
  expect(frame(idle).nodes.find(n => n.id === "r_log")?.value).toBe("");
  send(driver, pointer("pointer_down", driver, 10, 10));
  send(driver, pointer("pointer_up", driver, 10, 10));
  const after = send(driver, pointer("pointer_move", driver, 30, 30));
  expect(frame(after).nodes.find(n => n.id === "r_log")?.value).toBe("PR");
 });
 it("should deliver release when the pointer is cancelled", () => {
  const driver = new Driver();
  driver.load(pad_screen(all_events));
  send(driver, pointer("pointer_down", driver, 10, 10));
  const cancelled = send(driver, pointer("pointer_cancel", driver, 10, 10));
  expect(value(cancelled, "log")).toBe("PR");
  expect(value(cancelled, "pp")).toBe(false);
 });
 it("should use the node box origin for hit coordinates", () => {
  const driver = new Driver();
  const children = [{ id: "spacer", kind: "container", layout: { height: 40, shrink: 0 } }, { id: "pad", kind: "canvas", layout: { width: 100, height: 50 }, draw: [], events: { press: [set("py", { expr: "pointer.y" }), set("px", { expr: "pointer.x" })] } }, ...readouts] as unknown as NodeDefinition[];
  driver.load(screen("offset", children, { state_defaults: { px: -1, py: -1 } }));
  const effects = send(driver, pointer("pointer_down", driver, 12, 55));
  const top = frame(effects).nodes.find(n => n.id === "pad")?.bounds.y ?? 0;
  expect(top).toBeGreaterThan(39);
  expect(value(effects, "py")).toBe(55 - top);
  expect(value(effects, "px")).toBe(12);
 });
 it("should evaluate expression values in the screen state, not leave them literal", () => {
  const driver = new Driver();
  driver.load(pad_screen({ press: [set("px", { expr: "pointer.x * 2 + 1" })] }));
  expect(value(send(driver, pointer("pointer_down", driver, 5, 5)), "px")).toBe(11);
 });
 it("should skip an action whose expression is unknown without failing the dispatch", () => {
  const driver = new Driver();
  driver.load(pad_screen({ press: [set("px", { expr: "screen.nothing" }), set("py", 9)] }));
  const effects = send(driver, pointer("pointer_down", driver, 5, 5));
  expect(value(effects, "px")).toBe(-1);
  expect(value(effects, "py")).toBe(9);
  expect(effects.some(e => e.kind === "diagnostic")).toBe(true);
 });
 it("should deliver adjust with the signed delta to a focused canvas", () => {
  const driver = new Driver();
  driver.load(pad_screen({ adjust: [set("d", { expr: "screen.d + delta" })] }));
  send(driver, { kind: "adjust", timestamp: driver.now + 1, source: "encoder", repeat: false, delta: 3 } as InputEvent);
  const effects = send(driver, { kind: "adjust", timestamp: driver.now + 1, source: "encoder", repeat: false, delta: -1 } as InputEvent);
  expect(value(effects, "d")).toBe(2);
 });
 it("should run activate on a focused canvas through the keyboard", () => {
  const driver = new Driver();
  driver.load(pad_screen({ activate: [set("log", "A")] }));
  const effects = send(driver, { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } as InputEvent);
  expect(value(effects, "log")).toBe("A");
 });
 it("should build a machine request from pointer expressions", () => {
  const driver = new Driver();
  driver.load(pad_screen({ release: [{ kind: "machine_request", intent: { kind: "jog", axis: "x", delta: { expr: "round(pointer.u * 10)" }, feed_rate: { expr: "100 + pointer.v" } } }] }, "canvas"));
  send(driver, pointer("pointer_down", driver, 50, 25));
  const effects = send(driver, pointer("pointer_up", driver, 50, 25));
  const request = effects.find(e => e.kind === "machine_request");
  expect(request).toBeDefined();
  expect(JSON.stringify(request)).toContain("\"delta\":5");
 });
});

describe("event environment isolation", () => {
 it("should not leak the pointer record into later dispatches", () => {
  const driver = new Driver();
  const children = [
   { id: "pad", kind: "canvas", layout: { width: 100, height: 50 }, draw: [], events: { press: [set("px", { expr: "pointer.x" })], activate: [set("w", { expr: "w" })] } },
   { id: "peek", kind: "button", text: "peek", events: { activate: [set("py", { expr: "pointer.x" })] } },
   ...readouts,
  ] as unknown as NodeDefinition[];
  driver.load(screen("leak", children, { initial_focus: "pad", state_defaults: { px: -1, py: -1, w: 0 } }));
  send(driver, pointer("pointer_down", driver, 30, 20));
  send(driver, { kind: "focus_next", timestamp: driver.now + 1, source: "button", repeat: false } as InputEvent);
  const effects = send(driver, { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } as InputEvent);
  expect(value(effects, "py")).toBe(-1);
  expect(effects.some(e => e.kind === "diagnostic")).toBe(true);
 });
 it("should give keyboard activate on a canvas the node size but no pointer", () => {
  const driver = new Driver();
  driver.load(pad_screen({ activate: [set("w", { expr: "w" }), set("px", { expr: "pointer.x" })] }));
  const effects = send(driver, { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } as InputEvent);
  expect(value(effects, "w")).toBe(100);
  expect(value(effects, "px")).toBe(-1);
 });
});

describe("svg events and decoding", () => {
 const markup = '<svg viewBox="0 0 10 10"><rect x="0" y="0" width="10" height="10" fill="#ff0000"/></svg>';
 it("should decode an svg node and make it interactive only with events", () => {
  const plain = decode_screen_value(screen("s", [{ id: "g", kind: "svg", markup, layout: { width: 20, height: 20 } } as unknown as NodeDefinition]) as never, DEFAULT_LIMITS);
  expect(plain.ok).toBe(true);
  const driver = new Driver();
  const rendered = frame(driver.load(screen("s", [{ id: "g", kind: "svg", markup, layout: { width: 20, height: 20 } }, { id: "h", kind: "svg", markup, layout: { width: 20, height: 20 }, events: { press: [set("px", 1)] } }] as unknown as NodeDefinition[])));
  expect(rendered.nodes.find(n => n.id === "g")?.interactive).toBeUndefined();
  expect(rendered.nodes.find(n => n.id === "h")?.interactive).toBe(true);
  expect(rendered.nodes.find(n => n.id === "h")?.draw?.length).toBeGreaterThan(0);
 });
 it("should take pointer press from an interactive svg", () => {
  const driver = new Driver();
  driver.load(pad_screen({ press: [set("px", { expr: "pointer.x" })] }, "svg", { markup: '<svg viewBox="0 0 10 10"><rect x="0" y="0" width="10" height="10" fill="#ff0000"/></svg>', draw: undefined }));
  expect(value(send(driver, pointer("pointer_down", driver, 7, 7)), "px")).toBe(7);
 });
 it("should reject svg with both markup and draw, and canvas-only fields on other kinds", () => {
  const both = decode_screen_value(screen("s", [{ id: "g", kind: "svg", markup, draw: [] } as unknown as NodeDefinition]) as never, DEFAULT_LIMITS);
  expect(both.ok).toBe(false);
  const bad = decode_screen_value(screen("s", [{ id: "b", kind: "button", text: "x", events: { drag: [] } } as unknown as NodeDefinition]) as never, DEFAULT_LIMITS);
  expect(bad.ok).toBe(false);
 });
 it("should place svg markup errors at the markup pointer with line and column", () => {
  const result = decode_screen_value(screen("s", [{ id: "g", kind: "svg", markup: '<svg viewBox="0 0 1 1">\n<rect x=1/></svg>' } as unknown as NodeDefinition]) as never, DEFAULT_LIMITS);
  expect(result.ok).toBe(false);
  if (!result.ok) { expect(JSON.stringify(result.error.details)).toContain("markup"); expect(JSON.stringify(result.error.details)).toContain("markup_line"); }
 });
});
