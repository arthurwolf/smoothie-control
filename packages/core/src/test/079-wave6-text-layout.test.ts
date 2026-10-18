// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, success, type MeasurementPort, type NodeDefinition, type TextMeasureRequest } from "@smoothie-control/contracts";
import { decode_screen_value } from "../index.ts";
import { Driver, config, frame, screen } from "./runtime_helpers.ts";

/** Components-v0.1 section 10.2 and 10.3: text wrapping requests and layout additions. */
const CHAR = 8, LINE = 16;
const requests: TextMeasureRequest[] = [];
/** Deterministic wrapping port: 8 px per Unicode scalar, 16 px lines, greedy word wrap, hard breaks at \n. */
function wrap_lines(text: string, max_width: number, mode: "none" | "word" | "char"): string[] {
 const out: string[] = [];
 for (const paragraph of text.split("\n")) {
  if (mode === "none") { out.push(paragraph); continue; }
  const per_line = Math.max(1, Math.floor(max_width / CHAR)); let line = "";
  const push_word = (word: string) => { while ([...word].length > per_line) { if (line) { out.push(line); line = ""; } out.push([...word].slice(0, per_line).join("")); word = [...word].slice(per_line).join(""); } line = word; };
  if (mode === "char") { const chars = [...paragraph]; for (let i = 0; i < chars.length || i === 0; i += per_line) out.push(chars.slice(i, i + per_line).join("")); continue; }
  for (const word of paragraph.split(" ")) { const joined = line ? `${line} ${word}` : word; if ([...joined].length <= per_line) line = joined; else { if (line) out.push(line); line = ""; push_word(word); } }
  out.push(line);
 }
 return out;
}
const port: MeasurementPort = {
 measure_text: request => {
  requests.push(request);
  const all = wrap_lines(request.text, request.max_width, request.wrap ?? "none"), lines = request.max_lines === undefined ? all : all.slice(0, request.max_lines);
  return success({ width: Math.max(...lines.map(line => [...line].length * CHAR), 0), height: lines.length * LINE, baseline: 12, lines: all.length, line_height: LINE });
 },
 measure_asset: () => success({ width: 32, height: 32 }),
};
const driver_of = (width = 160, height = 200) => new Driver({ measurement_port: port, viewport: { ...config().viewport, width, height } });
const text = (id: string, value: string, extra: Record<string, unknown> = {}, layout: Record<string, unknown> = {}) => ({ id, kind: "text", text: value, layout, ...extra }) as unknown as NodeDefinition;
const col = (children: NodeDefinition[], layout: Record<string, unknown> = {}, direction = "column") => screen("t", children, { root: { id: "root", kind: "container", layout: { direction, ...layout }, children } } as never);
const node = (rendered: ReturnType<typeof frame>, id: string) => { const n = rendered.nodes.find(x => x.id === id); if (!n) throw new Error(`missing ${id}`); return n; };

describe("text measurement requests", () => {
 it("should carry wrap, max_lines and a finite width into the port", () => {
  requests.length = 0; const driver = driver_of(80);
  frame(driver.load(col([text("a", "hello big world", { wrap: true, max_lines: 2 })])));
  const request = requests.find(r => r.text === "hello big world"); expect(request?.wrap).toBe("word"); expect(request?.max_lines).toBe(2); expect(request?.max_width).toBe(80);
 });
 it("should map wrap values and keep non-wrapping text unbounded", () => {
  requests.length = 0; const driver = driver_of(80);
  frame(driver.load(col([text("a", "aaa", { wrap: "char" }), text("b", "bbb", { wrap: false }), text("c", "ccc")])));
  const by = (t: string) => requests.find(r => r.text === t)!;
  expect(by("aaa").wrap).toBe("char"); expect(by("bbb").wrap).toBe("none"); expect(by("ccc").wrap).toBeUndefined(); expect(by("ccc").max_width).toBe(80);
  expect(by("bbb").max_width).toBeGreaterThan(1e6);
 });
 it("should grow the box by wrapped lines and honor max_lines", () => {
  const driver = driver_of(80);
  const rendered = frame(driver.load(col([text("a", "one two three four five", { wrap: true }), text("b", "one two three four five", { wrap: true, max_lines: 2 }), text("c", "one two three four five")])));
  expect(node(rendered, "a").bounds.height).toBe(3 * LINE);
  expect(node(rendered, "b").bounds.height).toBe(2 * LINE);
  expect(node(rendered, "c").bounds.height).toBe(LINE);
 });
 it("should enforce max_lines even when the port ignores the request field", () => {
  const ignoring: MeasurementPort = { measure_text: request => { const lines = wrap_lines(request.text, request.max_width, request.wrap ?? "none"); return success({ width: 80, height: lines.length * LINE, baseline: 12, lines: lines.length, line_height: LINE }); }, measure_asset: () => success({ width: 1, height: 1 }) };
  const driver = new Driver({ measurement_port: ignoring, viewport: { ...config().viewport, width: 80, height: 200 } });
  expect(node(frame(driver.load(col([text("a", "one two three four five six", { wrap: true, max_lines: 2 })]))), "a").bounds.height).toBe(2 * LINE);
 });
 it("should break lines at a literal newline from a binding", () => {
  const driver = driver_of(160);
  const rendered = frame(driver.load(col([text("a", "x\ny", { wrap: true }), text("b", "p\nq\nr", { wrap: true })])));
  expect(node(rendered, "a").bounds.height).toBe(2 * LINE); expect(node(rendered, "b").bounds.height).toBe(3 * LINE);
 });
 it("should pass overflow and alignment through to the render node", () => {
  const driver = driver_of();
  const rendered = frame(driver.load(col([text("a", "hi", { wrap: true, max_lines: 3, overflow: "ellipsis", text_align: "center" })])));
  const n = node(rendered, "a"); expect(n.text_wrap).toBe("word"); expect(n.text_max_lines).toBe(3); expect(n.text_overflow).toBe("ellipsis"); expect(n.text_align).toBe("center");
  expect(node(frame(driver_of().load(col([text("b", "hi")]))), "b").text_wrap).toBeUndefined();
 });
 it("should reject invalid text fields at decode", () => {
  for (const extra of [{ wrap: "sideways" }, { max_lines: 0 }, { max_lines: 17 }, { max_lines: 1.5 }, { overflow: "fade" }, { text_align: "justify" }])
   expect(decode_screen_value(col([text("a", "x", extra)]) as never, DEFAULT_LIMITS, "").ok).toBe(false);
 });
 it("should treat a failing port as a diagnostic, not a crash", () => {
  const failing: MeasurementPort = { measure_text: () => ({ ok: false, error: { code: "measurement_failed", message: "no", retryable: false } }), measure_asset: () => success({ width: 1, height: 1 }) };
  const driver = new Driver({ measurement_port: failing }); expect(() => frame(driver.load(col([text("a", "x", { wrap: true })])))).not.toThrow();
 });
});

describe("layout additions", () => {
 const box = (id: string, layout: Record<string, unknown>) => ({ id, kind: "container", layout }) as unknown as NodeDefinition;
 it("should add margin outside the box in the main and cross axes", () => {
  const rendered = frame(driver_of(100, 100).load(col([box("a", { width: 20, height: 10, margin: 5 }), box("b", { width: 20, height: 10 })], {}, "column")));
  expect(node(rendered, "a").bounds).toMatchObject({ x: 5, y: 5, width: 20, height: 10 });
  expect(node(rendered, "b").bounds.y).toBe(20);
 });
 it("should accept per-side margin and auto-free asymmetric spacing", () => {
  const rendered = frame(driver_of(100, 100).load(col([box("a", { width: 20, height: 10, margin: { top: 3, right: 0, bottom: 0, left: 7 } })], {}, "row")));
  expect(node(rendered, "a").bounds).toMatchObject({ x: 7, y: 3 });
 });
 it("should resolve percent min and max against the parent", () => {
  const rendered = frame(driver_of(200, 100).load(col([box("a", { width: 190, height: 10, max_width: { percent: 50 } }), box("b", { width: 10, height: 10, min_width: { percent: 25 } })])));
  expect(node(rendered, "a").bounds.width).toBe(100); expect(node(rendered, "b").bounds.width).toBe(50);
 });
 it("should derive the missing axis from aspect_ratio", () => {
  const rendered = frame(driver_of(200, 200).load(col([box("a", { width: 100, aspect_ratio: 2 }), box("b", { height: 30, aspect_ratio: 0.5 })])));
  expect(node(rendered, "a").bounds).toMatchObject({ width: 100, height: 50 }); expect(node(rendered, "b").bounds).toMatchObject({ width: 15, height: 30 });
 });
 it("should reject a non-positive aspect_ratio at decode", () => {
  for (const aspect_ratio of [0, -1, Number.NaN, "wide"]) expect(decode_screen_value(col([box("a", { aspect_ratio })]) as never, DEFAULT_LIMITS, "").ok).toBe(false);
 });
 it("should treat basis 0 without grow as content size", () => {
  const rendered = frame(driver_of(200, 100).load(col(["a", "b"].map(id => ({ id, kind: "button", text: "abcd", ...(id === "a" ? { layout: { basis: 0 } } : {}) }) as unknown as NodeDefinition), {}, "row")));
  expect(node(rendered, "a").bounds.width).toBe(node(rendered, "b").bounds.width); expect(node(rendered, "a").bounds.width).toBeGreaterThan(0);
 });
 it("should still let basis 0 with grow share the free space equally", () => {
  const rendered = frame(driver_of(100, 40).load(col(["a", "b"].map(id => box(id, { basis: 0, grow: 1, height: 10 })), {}, "row")));
  expect(node(rendered, "a").bounds.width).toBe(50); expect(node(rendered, "b").bounds.width).toBe(50);
 });
 it("should not squeeze a scroll container below its declared size", () => {
  const tall = (id: string) => box(id, { width: 50, height: 80 });
  const scroller = { id: "sc", kind: "container", layout: { overflow: "scroll", height: 100, direction: "column" }, children: [tall("x"), tall("y")] } as unknown as NodeDefinition;
  const rendered = frame(driver_of(100, 100).load(col([scroller])));
  expect(node(rendered, "x").bounds.height).toBe(80); expect(node(rendered, "y").bounds.height).toBe(80);
 });
 it("should bind layout sizes to state", () => {
  const driver = driver_of(200, 100);
  const bound = { id: "a", kind: "container", layout: { width: 10, height: 10 }, bindings: { width: "screen.w" } } as unknown as NodeDefinition;
  const rendered = frame(driver.load(screen("b", [bound], { state_defaults: { w: 64 } } as never)));
  expect(node(rendered, "a").bounds.width).toBe(64);
 });
 it("should keep the authored size when the bound value is unknown, negative or not a number", () => {
  for (const state of [{}, { w: -4 }, { w: "wide" }]) {
   const bound = { id: "a", kind: "container", layout: { width: 10, height: 10 }, bindings: { width: "screen.w" } } as unknown as NodeDefinition;
   expect(node(frame(driver_of(200, 100).load(screen("b", [bound], { state_defaults: state } as never))), "a").bounds.width).toBe(10);
  }
 });
 it("should let a bound grow resize siblings (splitter pattern)", () => {
  const pane = (id: string, grow: string) => ({ id, kind: "container", layout: { basis: 0, grow: 1, height: 10 }, bindings: { grow } }) as unknown as NodeDefinition;
  const rendered = frame(driver_of(100, 40).load({ ...col([pane("a", "screen.ratio"), pane("b", "1 - screen.ratio")], {}, "row"), state_defaults: { ratio: 0.25 } } as never));
  expect(node(rendered, "a").bounds.width).toBe(25); expect(node(rendered, "b").bounds.width).toBe(75);
 });
});
