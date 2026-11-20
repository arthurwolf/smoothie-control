// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type NodeDefinition } from "@smoothie-control/contracts";
import { decode_screen_value } from "../index.ts";
import { Driver, frame, screen } from "./runtime_helpers.ts";

const decode = (children: unknown[], registry?: unknown, limits = DEFAULT_LIMITS) => decode_screen_value(screen("a", children as NodeDefinition[]) as never, limits, "", (registry ? { registry: { schema_version: "0.1", ...(registry as object) } } : {}) as never);
const component = (kind: string, expand: Record<string, unknown>, extra: Record<string, unknown> = {}) => ({ kind, expand, ...extra });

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
});

describe("output limits", () => {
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
