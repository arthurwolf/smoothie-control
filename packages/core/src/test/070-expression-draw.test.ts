// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type DrawItem, type JsonValue } from "@smoothie-control/contracts";
import { parse_binding } from "../state/binding_parser.ts";
import { evaluate_binding } from "../state/binding_evaluator.ts";
import { decode_draw } from "../content/draw_decoder.ts";
import { evaluate_draw } from "../render/draw_eval.ts";
import { parse_svg } from "../content/svg_parser.ts";
import { theme } from "./runtime_helpers.ts";

/** The same snapshot the native qualification harness uses for `binding` fixtures. */
const snapshot = { screen: { x: 3, first: { a: 1 }, second: { a: 1 } }, session: { y: 4 }, machine: {}, capabilities: { motion: true } } as never;
function run(text: string, scope: "data" | "draw" | "event" = "data", locals: Record<string, number> = {}) {
 const parsed = parse_binding(text, DEFAULT_LIMITS, scope);
 if (!parsed.ok) return { parse: parsed.error.code } as const;
 const result = evaluate_binding(parsed.value, snapshot, DEFAULT_LIMITS, { theme, locals });
 return result.known ? { value: result.value } as const : { unknown: result.reason.code } as const;
}
const items = (value: unknown) => value as readonly DrawItem[];
function draw(list: unknown, box = { width: 100, height: 50 }, extra: Record<string, unknown> = {}) {
 const cache = new Map<string, ReturnType<typeof parse_binding>>();
 return evaluate_draw(items(list), {
  limits: DEFAULT_LIMITS, theme, snapshot, box, foreground: "#112233", node_id: "n",
  parse: (text: string) => { let hit = cache.get(text); if (!hit) { hit = parse_binding(text, DEFAULT_LIMITS, "draw"); cache.set(text, hit); } return hit; }, ...extra,
 } as never);
}

describe("fixture parity for the expression function table", () => {
 const lines = require("node:fs").readFileSync(new URL("../../../../contracts/fixtures/runtime-v0.1.jsonl", import.meta.url), "utf8").split("\n").filter(Boolean).map((l: string) => JSON.parse(l)).filter((c: { op: string }) => c.op === "binding");
 it("should hold every shared binding fixture in the TypeScript core", () => {
  expect(lines.length).toBeGreaterThan(60);
  for (const c of lines as { id: string; input: string; want?: JsonValue; error?: string }[]) {
   const got = run(c.input);
   if (c.error === "unknown") expect({ id: c.id, unknown: "unknown" in got }).toEqual({ id: c.id, unknown: true });
   else if (c.error === "invalid_binding") expect({ id: c.id, got }).toEqual({ id: c.id, got: { parse: "invalid_binding" } });
   else expect({ id: c.id, got }).toEqual({ id: c.id, got: { value: c.want } } as never);
  }
 });
});

describe("expression language", () => {
 it("should keep the ternary operator right associative and lowest precedence", () => {
  expect(run("1 > 2 ? 10 : 2 > 1 ? 20 : 30")).toEqual({ value: 20 });
  expect(run("true ? 1 : 2 + 5")).toEqual({ value: 1 });
  expect(run("false ? 1 : 2 + 5")).toEqual({ value: 7 });
  expect(run("true ? 1")).toEqual({ parse: "invalid_binding" });
 });
 it("should evaluate only the selected ternary branch", () => {
  expect(run("false ? screen.missing : 1")).toEqual({ value: 1 });
  expect(run("true ? screen.missing : 1")).toHaveProperty("unknown");
  expect(run("screen.missing ? 1 : 2")).toHaveProperty("unknown");
 });
 it("should reject identifiers and roots that do not belong to the scope", () => {
  expect(run("w")).toEqual({ parse: "invalid_binding" });
  expect(run("pointer.x")).toEqual({ parse: "invalid_binding" });
  expect(run("component.focused")).toEqual({ parse: "invalid_binding" });
  expect(run("w + 1", "draw", { w: 4 })).toEqual({ value: 5 });
  expect(run("delta * 2", "event", { delta: 3 })).toEqual({ value: 6 });
  expect(run("i", "event", { i: 1 })).toEqual({ parse: "invalid_binding" });
  expect(run("color('#ff0000')", "event")).toEqual({ value: "#ff0000" }); // wave 6: color functions work in every scope
 });
 it("should report an identifier without a value as unknown", () => {
  expect(run("w", "draw")).toHaveProperty("unknown");
 });
 it("should check function arity at parse time", () => {
  for (const bad of ["min(1)", "max()", "clamp(1, 2)", "pi(1)", "sqrt()", "nosuch(1)", "concat()", "min(1,2,3,4,5,6,7,8,9)"]) expect(run(bad)).toEqual({ parse: "invalid_binding" });
 });
 it("should use floored modulo, half-up rounding and degree trigonometry", () => {
  expect(run("mod(-7, 3)")).toEqual({ value: 2 });
  expect(run("round(-2.5)")).toEqual({ value: -2 });
  expect(run("round(sin(30) * 1000)")).toEqual({ value: 500 });
  expect(run("sin(390) == sin(30)")).toEqual({ value: true });
  expect(run("sin(-30) == -sin(30)")).toEqual({ value: true });
  expect(run("cos(90)")).toEqual({ value: 0 });
 });
 it("should never produce negative zero or non-finite numbers", () => {
  expect(Object.is((run("round(-0.4)") as { value: number }).value, 0)).toBe(true);
  expect(run("pow(10, 64) * pow(10, 64)")).toHaveProperty("unknown");
  expect(run("pow(2, 64)")).toHaveProperty("unknown");
 });
 it("should stay within the operation budget for adversarial nesting", () => {
  const deep = "1" + " + 1".repeat(3000);
  expect("parse" in run(deep) || "unknown" in run(deep)).toBe(true);
  const nested = "(".repeat(200) + "1" + ")".repeat(200);
  expect(run(nested)).toEqual({ parse: "invalid_binding" });
  expect(run("min(" + "min(".repeat(40) + "1,2" + ",2)".repeat(40) + ",3)")).toEqual({ parse: "invalid_binding" });
 });
 it("should keep prototype names out of lookups and identifiers", () => {
  expect(run("screen.__proto__")).toEqual({ parse: "invalid_binding" });
  expect(run("screen.constructor", "data")).toEqual({ parse: "invalid_binding" });
 });
 it("should resolve color helpers against the theme in draw scope only", () => {
  expect(run("token('accent')", "draw")).toHaveProperty("value");
  expect(run("token('nope_token')", "draw")).toHaveProperty("unknown");
  expect(run("alpha('#ff0000', 0.5)", "draw")).toEqual({ value: "#ff000080" });
  expect(run("mix_color('#000000', '#ffffff', 0.5)", "draw")).toEqual({ value: "#808080" });
  expect(run("alpha('#ff0000', 2)", "draw")).toEqual({ value: "#ff0000" });
 });
});

describe("draw vocabulary evaluation", () => {
 it("should emit rect primitives with 1/64 snapped coordinates", () => {
  const out = draw([{ kind: "rect", x: 0.001, y: 1 / 3, width: 10, height: 5, color: "#ff0000" }]);
  expect(out.diagnostics).toEqual([]);
  expect(out.primitives).toEqual([{ kind: "rect", x: 0, y: 0.328125, width: 10, height: 5, color: "#ff0000" }]);
 });
 it("should evaluate = expressions with the node box identifiers", () => {
  const out = draw([{ kind: "rect", x: 0, y: 0, width: "=w / 2", height: "=h", color: "current" }]);
  expect(out.primitives[0]).toMatchObject({ width: 50, height: 50, color: "#112233" });
 });
 it("should map the view box to the node box with meet fit", () => {
  const out = draw([{ kind: "rect", x: 0, y: 0, width: 10, height: 10, color: "#ffffff" }], { width: 200, height: 100 }, { view_box: [0, 0, 10, 10], fit: "meet" });
  expect(out.primitives[0]).toMatchObject({ x: 50, y: 0, width: 100, height: 100 });
 });
 it("should repeat items with loop variables and honor the repeat limit", () => {
  const out = draw([{ kind: "repeat", var: "i", count: 3, items: [{ kind: "rect", x: "=i * 10", y: 0, width: 5, height: 5, color: "#ffffff" }] }]);
  expect(out.primitives.map(p => (p as { x: number }).x)).toEqual([0, 10, 20]);
  expect(decode_draw(items([{ kind: "repeat", var: "i", count: 100000, items: [] }]) as never, DEFAULT_LIMITS)).toMatchObject({ ok: false, error: { code: "limit_exceeded" } });
  expect(decode_draw(items([{ kind: "repeat", var: "i", count: "=screen.x * 1000", items: [] }]) as never, DEFAULT_LIMITS).ok).toBe(true);
  const big = draw([{ kind: "repeat", var: "i", count: "=screen.x * 100000", items: [{ kind: "rect", x: 0, y: 0, width: 1, height: 1, color: "#ffffff" }] }]);
  expect(big.primitives.length).toBeLessThanOrEqual(DEFAULT_LIMITS.max_draw_primitives);
  expect(big.diagnostics.length).toBeGreaterThan(0);
 });
 it("should omit a primitive whose expression is unknown and report a diagnostic", () => {
  const out = draw([{ kind: "rect", x: 0, y: 0, width: "=screen.missing", height: 5, color: "#ffffff" }, { kind: "rect", x: 1, y: 1, width: 2, height: 2, color: "#ffffff" }]);
  expect(out.unknown).toBe(true);
  expect(out.primitives.length).toBe(1);
  expect(out.diagnostics.length).toBe(1);
 });
 it("should skip items whose if is false", () => {
  const out = draw([{ kind: "rect", if: "=screen.x > 5", x: 0, y: 0, width: 5, height: 5, color: "#fff" }, { kind: "rect", if: true, x: 0, y: 0, width: 4, height: 4, color: "#ffffff" }]);
  expect(out.primitives.length).toBe(1);
 });
 it("should turn a stroked circle into a ring and a flat arc into a filled pie", () => {
  const ring = draw([{ kind: "circle", x: 10, y: 10, radius: 8, stroke: "#ffffff", stroke_width: 2 }]);
  expect(ring.primitives[0]).toMatchObject({ kind: "ring", radius: 9, thickness: 2 });
  const pie = draw([{ kind: "arc", x: 10, y: 10, radius: 8, start_angle: 0, end_angle: 90, color: "#ffffff" }]);
  expect(pie.primitives[0]?.kind).toBe("arc");
 });
 it("should fold opacity into alpha and resolve theme tokens", () => {
  const out = draw([{ kind: "rect", x: 0, y: 0, width: 5, height: 5, color: "#ff0000", opacity: 0.5 }]);
  expect((out.primitives[0] as { color: string }).color).toBe("#ff000080");
  const token = draw([{ kind: "rect", x: 0, y: 0, width: 5, height: 5, color: "accent" }]);
  expect((token.primitives[0] as { color: string }).color).toMatch(/^#[0-9a-f]{6}/u);
 });
 it("should apply group transforms in translate-rotate-scale order", () => {
  const out = draw([{ kind: "group", transform: { translate: [10, 20] }, draw: [{ kind: "rect", x: 1, y: 2, width: 3, height: 4, color: "#ffffff" }] }]);
  expect(out.primitives[0]).toMatchObject({ x: 11, y: 22, width: 3, height: 4 });
 });
 it("should enforce the output primitive limit on gradient slice expansion", () => {
  const many = Array.from({ length: 400 }, () => ({ kind: "gradient_rect", x: 0, y: 0, width: 4, height: 4, from: "#000000", to: "#ffffff", direction: "horizontal" }));
  const out = draw(many);
  expect(out.primitives.length).toBeLessThanOrEqual(DEFAULT_LIMITS.max_draw_primitives);
 });
});

describe("draw decoding", () => {
 it("should reject unknown kinds, unknown fields and bad expressions with a location", () => {
  expect(decode_draw([{ kind: "blob" }] as never, DEFAULT_LIMITS).ok).toBe(false);
  expect(decode_draw([{ kind: "rect", x: 0, y: 0, width: 1, height: 1, bogus: 1 }] as never, DEFAULT_LIMITS)).toMatchObject({ ok: false, error: { code: "unknown_field" } });
  const bad = decode_draw([{ kind: "rect", x: "=1 +", y: 0, width: 1, height: 1 }] as never, DEFAULT_LIMITS);
  expect(bad).toMatchObject({ ok: false });
  if (!bad.ok) expect(bad.error.message).toContain("draw[0].x");
 });
 it("should reject missing required fields and over-deep groups", () => {
  expect(decode_draw([{ kind: "circle", x: 0, y: 0 }] as never, DEFAULT_LIMITS).ok).toBe(false);
  let nested: unknown = [{ kind: "rect", x: 0, y: 0, width: 1, height: 1 }];
  for (let i = 0; i < 20; i++) nested = [{ kind: "group", draw: nested }];
  expect(decode_draw(nested as never, DEFAULT_LIMITS)).toMatchObject({ ok: false });
 });
 it("should validate static path data at decode time", () => {
  expect(decode_draw([{ kind: "path", d: "M0 0 L10 10 Z", fill: "#ffffff" }] as never, DEFAULT_LIMITS).ok).toBe(true);
  expect(decode_draw([{ kind: "path", d: "M0 0 Q", fill: "#ffffff" }] as never, DEFAULT_LIMITS).ok).toBe(false);
 });
});

describe("svg subset parser", () => {
 const ok = (markup: string) => { const r = parse_svg(markup, DEFAULT_LIMITS); if (!r.ok) throw new Error(`${r.error.code}: ${r.error.message}`); return r.value; };
 it("should convert a simple svg into draw items that pass draw decoding", () => {
  const parsed = ok('<svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="10" fill="none" stroke="#ff0000" stroke-width="2"/><path d="M4 4 L20 20" stroke="#00ff00"/><rect x="1" y="1" width="5" height="5" fill="#0000ff"/></svg>');
  expect(parsed.view_box).toEqual([0, 0, 24, 24]);
  expect(parsed.items.length).toBe(3);
  expect(decode_draw(parsed.items as never, DEFAULT_LIMITS).ok).toBe(true);
  const out = draw(parsed.items, { width: 24, height: 24 }, { view_box: parsed.view_box, fit: parsed.fit });
  expect(out.diagnostics).toEqual([]);
  expect(out.primitives.length).toBeGreaterThan(0);
 });
 it("should report parse errors with source line and column", () => {
  const bad = parse_svg('<svg viewBox="0 0 1 1">\n  <rect x="1" y="1" width="2" height="2"\n</svg>', DEFAULT_LIMITS);
  expect(bad.ok).toBe(false);
  if (!bad.ok) { expect(bad.error.line).toBeGreaterThanOrEqual(2); expect(bad.error.column).toBeGreaterThan(0); }
 });
 it("should reject scripts, external references, entities and foreign elements", () => {
  for (const markup of [
   '<svg viewBox="0 0 1 1"><script>alert(1)</script></svg>',
   '<svg viewBox="0 0 1 1"><image href="http://x/y.png"/></svg>',
   '<svg viewBox="0 0 1 1"><use href="#a"/></svg>',
   '<!DOCTYPE svg [<!ENTITY a "b">]><svg viewBox="0 0 1 1"/>',
   '<svg viewBox="0 0 1 1"><foreignObject/></svg>',
   '<svg viewBox="0 0 1 1" onload="x()"><rect x="0" y="0" width="1" height="1"/></svg>',
   '<svg viewBox="0 0 1 1"><rect style="fill:red" x="0" y="0" width="1" height="1"/></svg>',
  ]) expect(parse_svg(markup, DEFAULT_LIMITS).ok).toBe(false);
 });
 it("should enforce the markup size limit", () => {
  const huge = '<svg viewBox="0 0 1 1">' + '<rect x="0" y="0" width="1" height="1"/>'.repeat(2000) + "</svg>";
  expect(parse_svg(huge, DEFAULT_LIMITS)).toMatchObject({ ok: false });
 });
 it("should reject unbounded nesting", () => {
  const deep = '<svg viewBox="0 0 1 1">' + "<g>".repeat(100) + "</g>".repeat(100) + "</svg>";
  expect(parse_svg(deep, DEFAULT_LIMITS).ok).toBe(false);
 });
});
