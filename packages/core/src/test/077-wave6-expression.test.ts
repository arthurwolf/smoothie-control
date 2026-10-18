// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { parse_binding } from "../state/binding_parser.ts";
import { evaluate_binding } from "../state/binding_evaluator.ts";
import { theme } from "./runtime_helpers.ts";

/** Components-v0.1 section 10.4: the `time` root, member access, aggregates, text helpers, lazy `??`, colors in data scope. */
const snapshot = {
 screen: { x: 3, list: [3, 1, 2], names: ["a", "b"], rows: [{ w: 2 }, { w: 5 }], empty: [], rec: { a: 1 } },
 session: { y: 4 },
 machine: { alarms: [{ code: "c1", message: "m1" }, { code: "c2", message: "m2" }], job: { percent: { value: 12.5 } }, fans: [{ id: "p", percent: { value: 50 } }] },
 capabilities: { motion: true },
 time: { ms: 1500, s: 1.5, frame: 3 },
} as never;
function run(text: string, scope: "data" | "draw" | "event" = "data", with_time = true) {
 const parsed = parse_binding(text, DEFAULT_LIMITS, scope);
 if (!parsed.ok) return { parse: parsed.error.code } as const;
 const subject = with_time ? snapshot : { ...(snapshot as object), time: undefined } as never;
 const result = evaluate_binding(parsed.value, subject, DEFAULT_LIMITS, { theme, locals: {} });
 return result.known ? { value: result.value } as const : { unknown: result.reason.message } as const;
}
const value = (text: string) => { const r = run(text); return "value" in r ? r.value : r; };

describe("time root", () => {
 it("should expose milliseconds, seconds and the frame counter", () => {
  expect(value("time.ms")).toBe(1500);
  expect(value("time.s")).toBe(1.5);
  expect(value("time.frame")).toBe(3);
  expect(value("time.ms % 1000 < 500")).toBe(false);
  expect(value("floor(time.s) % 2 == 0")).toBe(false);
 });
 it("should be unknown rather than zero when the host provides no clock", () => {
  expect(run("time.ms", "data", false)).toMatchObject({ unknown: expect.any(String) });
  expect(run("time.ms ?? 0", "data", false)).toEqual({ value: 0 });
 });
 it("should reject an unknown member and a bare root", () => {
  expect(run("time.nope")).toMatchObject({ unknown: expect.any(String) });
  expect(run("time")).toEqual({ parse: "invalid_binding" });
 });
 it("should be readable in every scope that reads data", () => {
  for (const scope of ["data", "draw", "event"] as const) expect(run("time.frame", scope)).toEqual({ value: 3 });
 });
});

describe("member access and lists", () => {
 it("should walk records and list indexes through lookup paths", () => {
  expect(value("machine.alarms.0.code")).toBe("c1");
  expect(value("machine.alarms.1.message")).toBe("m2");
  expect(value("machine.job.percent.value")).toBe(12.5);
  expect(value("machine.fans.0.percent.value")).toBe(50);
 });
 it("should address a computed list entry with at() and member after a call", () => {
  expect(value("at(screen.rows, 1).w")).toBe(5);
  expect(value("(screen.rows).0.w")).toBe(2);
  expect(value("len(machine.alarms)")).toBe(2);
 });
 it("should be unknown for missing indexes, members and prototype names", () => {
  expect(run("machine.alarms.9.code")).toMatchObject({ unknown: expect.any(String) });
  expect(run("machine.alarms.0.nope")).toMatchObject({ unknown: expect.any(String) });
  expect(run("at(screen.rows, 0).constructor")).toEqual({ parse: "invalid_binding" });
  expect(run("at(screen.rows, 0).__proto__")).toEqual({ parse: "invalid_binding" });
 });
});

describe("aggregates", () => {
 it("should reduce numeric lists", () => {
  expect(value("sum(screen.list)")).toBe(6);
  expect(value("min_of(screen.list)")).toBe(1);
  expect(value("max_of(screen.list)")).toBe(3);
  expect(value("avg(screen.list)")).toBe(2);
 });
 it("should read a numeric field of each record", () => {
  expect(value("sum(screen.rows, 'w')")).toBe(7);
  expect(value("max_of(screen.rows, 'w')")).toBe(5);
  expect(value("avg(screen.rows, 'w')")).toBe(3.5);
 });
 it("should define the empty list: sum is zero, the others are unknown", () => {
  expect(value("sum(screen.empty)")).toBe(0);
  for (const name of ["min_of", "max_of", "avg"]) expect(run(`${name}(screen.empty)`)).toMatchObject({ unknown: expect.any(String) });
 });
 it("should reject non-lists, non-numeric entries and a missing field", () => {
  expect(run("sum(5)")).toMatchObject({ unknown: expect.any(String) });
  expect(run("sum(screen.names)")).toMatchObject({ unknown: expect.any(String) });
  expect(run("sum(screen.rows, 'nope')")).toMatchObject({ unknown: expect.any(String) });
  expect(run("sum(screen.rows, 3)")).toMatchObject({ unknown: expect.any(String) });
 });
});

describe("text helpers", () => {
 it("should join, substring and split on Unicode scalars", () => {
  expect(value("join(screen.names, ', ')")).toBe("a, b");
  expect(value("join(screen.names)")).toBe("ab");
  expect(value("substr('héllo', 1, 2)")).toBe("él");
  expect(value("split('a,b,c', ',').2")).toBe("c");
  expect(value("len(split('a,,b', ','))")).toBe(3);
 });
 it("should reject a negative start and an empty separator", () => {
  expect(run("substr('abc', -1)")).toMatchObject({ unknown: expect.any(String) });
  expect(run("split('abc', '')")).toMatchObject({ unknown: expect.any(String) });
 });
 it("should change ASCII letter case only", () => { expect(value("upper('abcé')")).toBe("ABCé"); expect(value("lower('ABC')")).toBe("abc"); });
 it("should turn the two-character \\n escape into one line feed", () => { expect(value("'a\\nb'")).toBe("a\nb"); expect(value("len('a\\nb')")).toBe(3); });
 it("should bound a joined result by the text limit", () => {
  const long = { ...(snapshot as object), screen: { names: Array.from({ length: 300 }, () => "x".repeat(300)) } } as never;
  const parsed = parse_binding("join(screen.names)", DEFAULT_LIMITS, "data"); expect(parsed.ok).toBe(true);
  if (parsed.ok) expect(evaluate_binding(parsed.value, long, DEFAULT_LIMITS, { theme, locals: {} }).known).toBe(false);
 });
});

describe("lazy right-associative ??", () => {
 it("should fall through only unknown values", () => {
  expect(value("screen.missing ?? 5")).toBe(5);
  expect(value("0 ?? 5")).toBe(0);
  expect(value("'' ?? 5")).toBe("");
  expect(value("screen.missing ?? screen.other ?? 7")).toBe(7);
 });
 it("should not evaluate the right side when the left is known", () => {
  expect(value("screen.x ?? screen.missing.deep.path")).toBe(3);
  expect(value("screen.x ?? 1 / 0")).toBe(3);
 });
 it("should bind weaker than arithmetic and stronger than the conditional", () => {
  expect(value("screen.missing ?? screen.x + 1")).toBe(4);
  expect(value("(screen.missing ?? 2) * 3")).toBe(6);
  expect(value("true ? screen.missing ?? 1 : 2")).toBe(1);
 });
 it("should stay unknown when every alternative is unknown", () => { expect(run("screen.a ?? screen.b")).toMatchObject({ unknown: expect.any(String) }); });
});

describe("color functions outside draw scope", () => {
 it("should resolve color, alpha and mix_color in data scope", () => {
  expect(value("color('#FF0000')")).toBe("#ff0000");
  expect(value("alpha('#ff0000', 0.5)")).toBe("#ff000080");
  expect(value("mix_color('#000000', '#ffffff', 0.5)")).toMatch(/^#[0-9a-f]{6}$/);
 });
 it("should still keep draw-only roots out of data scope", () => {
  expect(run("theme.colors.accent")).toEqual({ parse: "invalid_binding" });
  expect(run("pointer.x")).toEqual({ parse: "invalid_binding" });
 });
});

describe("expression limits", () => {
 it("should refuse numeric overflow and division by zero", () => {
  expect(run("screen.x / 0")).toMatchObject({ unknown: expect.any(String) });
  expect(run("screen.x % 0")).toMatchObject({ unknown: expect.any(String) });
  expect(run("pow(10, 64) * pow(10, 64)")).toMatchObject({ unknown: expect.any(String) });
 });
 it("should refuse over-deep expressions at parse time", () => {
  expect(run("(".repeat(200) + "1" + ")".repeat(200))).toEqual({ parse: "invalid_binding" });
  expect(run("1" + " + 1".repeat(5000))).toEqual({ parse: "limit_exceeded" });
 });
});
