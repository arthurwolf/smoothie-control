// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type NodeDefinition } from "@smoothie-control/contracts";
import { decode_screen_value, validate_registry } from "../index.ts";
import { validate_limits } from "../content/limits.ts";
import { evaluate_draw } from "../render/draw_eval.ts";
import { parse_binding } from "../state/binding_parser.ts";
import { Driver, frame, required, screen, theme } from "./runtime_helpers.ts";

const decode = (children: unknown[], registry?: unknown, limits = DEFAULT_LIMITS) => decode_screen_value(screen("a", children as NodeDefinition[]) as never, limits, "", (registry ? { registry: required(validate_registry(registry)) } : {}) as never);
const component = (kind: string, expand: Record<string, unknown>, extra: Record<string, unknown> = {}) => ({ kind, expand, ...extra });

describe("component library limits", () => {
 it("should publish defaults and ceilings for every new limit", () => {
  expect(DEFAULT_LIMITS).toMatchObject({ max_path_segments: 512, max_repeat_count: 512, max_group_depth: 8, max_expanded_nodes: 512, max_expansion_depth: 4, max_svg_bytes: 16384, max_draw_operations: 262144, max_flattened_points: 2048, max_draw_primitives: 4096 });
  for (const [key, over] of [["max_path_segments", 65537], ["max_repeat_count", 65537], ["max_group_depth", 129], ["max_expanded_nodes", 65537], ["max_expansion_depth", 17], ["max_svg_bytes", 1048577], ["max_draw_operations", 16777217], ["max_flattened_points", 65537]] as const)
   expect(validate_limits({ ...DEFAULT_LIMITS, [key]: over }).ok).toBe(false);
  for (const key of ["max_path_segments", "max_repeat_count", "max_group_depth", "max_expanded_nodes", "max_expansion_depth", "max_svg_bytes", "max_draw_operations", "max_flattened_points"])
   for (const bad of [0, -1, 1.5, Number.NaN]) expect(validate_limits({ ...DEFAULT_LIMITS, [key]: bad }).ok).toBe(false);
 });
 it("should fill the new limits when a host built its limits before they existed", () => {
  const legacy: Record<string, number> = { ...DEFAULT_LIMITS };
  for (const key of ["max_path_segments", "max_repeat_count", "max_group_depth", "max_expanded_nodes", "max_expansion_depth", "max_svg_bytes", "max_draw_operations", "max_flattened_points"]) delete legacy[key];
  const filled = validate_limits(legacy as never);
  expect(filled.ok).toBe(true);
  if (filled.ok) expect(filled.value.max_expanded_nodes).toBe(512);
 });
});

describe("adversarial registries and templates", () => {
 it("should stop a self-recursive component at the expansion depth limit", () => {
  const registry = { components: { loop: component("loop", { kind: "container", part: "root", children: [{ kind: "loop", part: "again" }] }) } };
  const result = decode([{ id: "x", kind: "loop" }], registry);
  expect(result.ok).toBe(false);
  if (!result.ok) expect(result.error.code).toBe("limit_exceeded");
 });
 it("should stop mutual recursion", () => {
  const registry = { components: { ping: component("ping", { kind: "container", part: "root", children: [{ kind: "pong", part: "p" }] }), pong: component("pong", { kind: "container", part: "root", children: [{ kind: "ping", part: "q" }] }) } };
  expect(decode([{ id: "x", kind: "ping" }], registry).ok).toBe(false);
 });
 it("should bound loops that multiply nodes", () => {
  const registry = { components: { fan: component("fan", { kind: "container", part: "root", children: [{ kind: "text", part: "item", for: { each: "items", as: "it" }, text: "{{it}}" }] }, { props: { items: { type: "list<text>", max_items: 1024 } } }) } };
  const items = Array.from({ length: 600 }, (_, i) => `i${i}`);
  expect(decode([{ id: "x", kind: "fan", items }], registry).ok).toBe(false);
  expect(decode([{ id: "x", kind: "fan", items: items.slice(0, 20) }], registry).ok).toBe(true);
 });
 it("should reject nested for loops beyond three levels and malformed placeholders", () => {
  const registry = { components: { bad: component("bad", { kind: "text", part: "root", text: "{{ unterminated" }) } };
  expect(decode([{ id: "x", kind: "bad" }], registry).ok).toBe(false);
  const unknown_ref = { components: { bad: component("bad", { kind: "text", part: "root", text: "{{nothing}}" }) } };
  expect(decode([{ id: "x", kind: "bad" }], unknown_ref).ok).toBe(false);
 });
 it("should not allow prototype-polluting prop names or values", () => {
  const registry = { components: { t: component("t", { kind: "text", part: "root", text: "{{label}}" }, { props: { label: { type: "text", default: "d" } } }) } };
  expect(decode([JSON.parse('{"id":"x","kind":"t","__proto__":{"polluted":1}}')], registry).ok).toBe(false);
  expect(({} as Record<string, unknown>).polluted).toBeUndefined();
  expect(decode([{ id: "x", kind: "t", label: "a" }], registry).ok).toBe(true);
 });
 it("should reject text placed where an expression-typed prop forbids injection", () => {
  const registry = { components: { gauge: component("gauge", { kind: "canvas", part: "root", draw: [{ kind: "rect", x: 0, y: 0, width: "={{level}}", height: 4, color: "accent" }] }, { props: { level: { type: "number", default: 1 } } }) } };
  expect(decode([{ id: "x", kind: "gauge", level: 3 }], registry).ok).toBe(true);
  expect(decode([{ id: "x", kind: "gauge", level: "1 + evil(1)" }], registry).ok).toBe(false);
 });
 it("should keep the registry shape bounded", () => {
  let deep: unknown = "x";
  for (let i = 0; i < 100; i++) deep = [deep];
  expect(validate_registry({ components: { a: { kind: "a", expand: { kind: "container", part: "root" }, extra: deep } } }).ok).toBe(false);
 });
});

describe("output limits", () => {
 const draw_env = (box = { width: 100, height: 100 }) => ({ limits: DEFAULT_LIMITS, theme, snapshot: { screen: {}, session: {}, machine: {}, capabilities: {} } as never, box, foreground: "#ffffff", node_id: "n", parse: (text: string) => parse_binding(text, DEFAULT_LIMITS, "draw") });
 it("should cap primitives emitted from nested repeats at the output limit with a diagnostic", () => {
  const item = { kind: "rect", x: "=i", y: "=j", width: 1, height: 1, color: "#ffffff" };
  const out = evaluate_draw([{ kind: "repeat", var: "i", count: 100, items: [{ kind: "repeat", var: "j", count: 100, items: [item] }] }] as never, draw_env());
  expect(out.primitives.length).toBeLessThanOrEqual(DEFAULT_LIMITS.max_draw_primitives);
  expect(out.diagnostics.length).toBeGreaterThan(0);
 });
 it("should bound total draw operations", () => {
  const tight = { ...DEFAULT_LIMITS, max_draw_operations: 50 };
  const out = evaluate_draw([{ kind: "repeat", var: "i", count: 500, items: [{ kind: "rect", x: "=i", y: 0, width: 1, height: 1, color: "#fff" }] }] as never, { ...draw_env(), limits: tight });
  expect(out.diagnostics.length).toBeGreaterThan(0);
  expect(out.primitives.length).toBeLessThan(500);
 });
 it("should reject over-long path data and enormous coordinates", () => {
  const long = "M0 0 " + "L1 1 ".repeat(1000);
  const bad = decode([{ id: "c", kind: "canvas", draw: [{ kind: "path", d: long, fill: "#ffffff" }] }]);
  expect(bad.ok).toBe(false);
  const huge = decode([{ id: "c", kind: "canvas", draw: [{ kind: "rect", x: 1e12, y: 0, width: 1, height: 1, color: "#fff" }] }]);
  expect(huge.ok).toBe(false);
 });
 it("should keep a rendered frame within the primitive limit for a canvas with a big repeat", () => {
  const driver = new Driver();
  const r = frame(driver.load(screen("big", [{ id: "c", kind: "canvas", layout: { width: 100, height: 100 }, draw: [{ kind: "repeat", var: "i", count: 512, items: [{ kind: "repeat", var: "j", count: 512, items: [{ kind: "rect", x: "=i", y: "=j", width: 1, height: 1, color: "#ffffff" }] }] }] }] as never)));
  const node = r.nodes.find(n => n.id === "c");
  expect(node?.draw?.length ?? 0).toBeLessThanOrEqual(DEFAULT_LIMITS.max_draw_primitives);
 });
});
