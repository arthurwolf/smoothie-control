// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type NodeDefinition } from "@smoothie-control/contracts";
import { decode_screen_value, expansion_report, validate_registry } from "../index.ts";
import { lint_restricted_yaml } from "../../../../contracts/components/lib/yaml_io.ts";
import { required, screen } from "./runtime_helpers.ts";

/** Synthetic registry for the Wave 6 expander additions (components-v0.1 section 10.7 to 10.10). */
const registry = required(validate_registry({ schema_version: "0.1", components: {
 bars: { kind: "bars", props: { n: { type: "integer", default: 3 }, step: { type: "integer", default: 10 } },
  expand: { kind: "container", part: "root", children: [{ for: { count: "{{n}}", as: "i" }, kind: "text", part: "bar", text: "{{= i * step + 1}}" }] } },
 flagged: { kind: "flagged", props: { items: { type: "list<string>", max_items: 8, default: ["a", "b", "c"] } },
  expand: { kind: "container", part: "root", children: [{ for: { each: "items", as: "x" }, kind: "text", part: "item", text: "{{x}}:{{x.index}}:{{x.first}}:{{x.last}}:{{x.count}}" }] } },
 math: { kind: "math", props: { w: { type: "integer", default: 7 } },
  expand: { kind: "container", part: "root", layout: { width: "{{= w * 2 + 1}}", height: "{{= min(w, 3) + max(1, 2) + abs(0 - 4) + floor(2.5) + ceil(2.5) + round(2.5) + clamp(99, 0, 5)}}" }, children: [{ kind: "text", part: "t", text: "{{= if(w > 5, 'big', 'small')}}" }, { kind: "text", part: "u", text: "{{= 'n=' + w}}" }] } },
 tick: { kind: "tick", props: {},
  state: { open: { scope: "screen", default: false }, count: { scope: "session", default: 4 }, own: { scope: "screen", per_item: true, default: 1 } },
  expand: { kind: "container", part: "root", children: [{ kind: "text", part: "a", text: "x", bindings: { text: "{{state.open}}" } }, { for: { count: 2, as: "j" }, kind: "text", part: "cell", text: "{{state.own.key}}", bindings: { text: "{{state.own}}" } }] } },
 gate: { kind: "gate", props: {}, events: { go: {} },
  expand: { kind: "container", part: "root", children: [{ kind: "button", part: "b", text: "go", events: { activate: [{ emit: "go", if: "screen.armed == true" }, { kind: "back", if: "screen.other == 1" }] } }] } },
 named: { kind: "named", props: { key: { type: "state_key" } }, state: { v: { scope: "screen", key: "{{key|auto}}", default: 9 } },
  expand: { kind: "text", part: "root", text: "x", bindings: { text: "{{state.v}}" } } },
 fat: { kind: "fat", props: { rows: { type: "integer", default: 40 } },
  expand: { kind: "container", part: "root", children: [{ for: { count: "{{rows}}", as: "r" }, kind: "text", part: "row", text: "r" }] } },
} }));
const decode = (children: unknown[], limits = DEFAULT_LIMITS) => decode_screen_value(screen("w", children as NodeDefinition[]) as never, limits, "", { registry } as never);
const ok = (children: unknown[]) => { const r = decode(children); if (!r.ok) throw new Error(`${r.error.code}: ${r.error.message}`); return r.value; };
const find = (node: NodeDefinition, id: string): NodeDefinition | undefined => node.id === id ? node : (node.children ?? []).map(c => find(c, id)).find(Boolean);
const texts = (node: NodeDefinition): string[] => [...(node.kind === "text" && node.text !== undefined ? [node.text] : []), ...(node.children ?? []).flatMap(texts)];

describe("count loops and {{= expr}} folding", () => {
 it("should repeat a template node `count` times with the index as loop variable", () => {
  expect(texts(find(ok([{ id: "b", kind: "bars", n: 4 }]).root, "b") as NodeDefinition)).toEqual(["1", "11", "21", "31"]);
 });
 it("should fold arithmetic from props into numbers and keep the number type for a whole-string placeholder", () => {
  const m = find(ok([{ id: "m", kind: "math", w: 7 }]).root, "m") as NodeDefinition;
  expect(m.layout?.width).toBe(15);
  expect(m.layout?.height).toBe(3 + 2 + 4 + 2 + 3 + 3 + 5);
  expect(texts(m)).toEqual(["big", "n=7"]);
 });
 it("should accept a count of zero and produce no children", () => {
  expect(texts(find(ok([{ id: "b", kind: "bars", n: 0 }]).root, "b") as NodeDefinition)).toEqual([]);
 });
 it("should reject negative, fractional and oversized counts", () => {
  expect(decode([{ id: "b", kind: "bars", n: -1 }]).ok).toBe(false);
  expect(decode([{ id: "b", kind: "bars", n: 1.5 }]).ok).toBe(false);
  expect(decode([{ id: "b", kind: "bars", n: 100000 }]).ok).toBe(false);
 });
 it("should fail the expansion on division by zero and unknown functions", () => {
  const bad = (expr: string) => decode_screen_value(screen("w", [{ id: "m", kind: "z" } as never]) as never, DEFAULT_LIMITS, "", { registry: required(validate_registry({ schema_version: "0.1", components: { z: { kind: "z", props: {}, expand: { kind: "text", part: "root", text: `{{= ${expr}}}` } } } })) } as never);
  expect(bad("1 / 0").ok).toBe(false);
  expect(bad("5 % 0").ok).toBe(false);
  expect(bad("nope(1)").ok).toBe(false);
  expect(bad("1 +").ok).toBe(false);
  expect(bad("(1 + 2").ok).toBe(false);
  expect(bad("'a' < 1").ok).toBe(false);
  expect(bad("2 + 3 * 4").ok).toBe(true);
 });
 it("should nest at most 16 parentheses in a fold", () => {
  const deep = (n: number) => `${"(".repeat(n)}1${")".repeat(n)}`;
  const run = (expr: string) => decode_screen_value(screen("w", [{ id: "m", kind: "z" } as never]) as never, DEFAULT_LIMITS, "", { registry: required(validate_registry({ schema_version: "0.1", components: { z: { kind: "z", props: {}, expand: { kind: "text", part: "root", text: `{{= ${expr}}}` } } } })) } as never);
  expect(run(deep(10)).ok).toBe(true);
  expect(run(deep(40)).ok).toBe(false);
 });
});

describe("loop flags", () => {
 it("should expose index, first, last and count on each-loops", () => {
  expect(texts(find(ok([{ id: "f", kind: "flagged" }]).root, "f") as NodeDefinition)).toEqual(["a:0:true:false:3", "b:1:false:false:3", "c:2:false:true:3"]);
 });
});

describe("state seeding and per-item state", () => {
 it("should seed screen and session defaults and keep an author-named key's registry default", () => {
  const r = ok([{ id: "t", kind: "tick" }]);
  expect(r.state_defaults!["t.open"]).toBe(false);
  expect(r.session_defaults?.["t.count"]).toBe(4);
 });
 it("should give per_item state one key per loop position", () => {
  const r = ok([{ id: "t", kind: "tick" }]);
  expect(Object.keys(r.state_defaults!).filter(k => k.startsWith("t.own."))).toEqual(["t.own.0", "t.own.1"]);
  const cell = find(r.root, "t.cell.1") ?? find(r.root, "t.cell.0");
  expect(cell).toBeDefined();
 });
});

describe("named state keys", () => {
 it("should still seed the registry default when the author names the key", () => {
  const r = ok([{ id: "n", kind: "named", key: "mine" }]);
  expect(r.state_defaults!.mine).toBe(9);
  expect(ok([{ id: "n", kind: "named" }]).state_defaults!["n.v"]).toBe(9);
 });
 it("should let a screen-level default override the registry default", () => {
  const r = decode_screen_value({ ...screen("w", [{ id: "n", kind: "named", key: "mine" } as never]), state_defaults: { mine: 1 } } as never, DEFAULT_LIMITS, "", { registry } as never);
  expect(r.ok && r.value.state_defaults?.mine).toBe(1);
 });
});

describe("conditional actions", () => {
 it("should AND-combine an emit condition into the spliced author actions", () => {
  const r = ok([{ id: "g", kind: "gate", events: { go: [{ kind: "back" }, { kind: "back", if: "screen.z == 2" }] } }]);
  const b = find(r.root, "g.b") as NodeDefinition;
  const acts = b.events?.activate ?? [];
  expect(acts.length).toBe(3);
  expect((acts[0] as { if?: string }).if).toBe("screen.armed == true");
  expect((acts[1] as { if?: string }).if).toBe("(screen.armed == true) && (screen.z == 2)");
  expect((acts[2] as { if?: string }).if).toBe("screen.other == 1");
 });
});

describe("expansion budget", () => {
 it("should report per-component node counts for the screen", () => {
  const r = ok([{ id: "b", kind: "bars", n: 4 }, { id: "c", kind: "bars", n: 1 }]);
  const report = expansion_report(r);
  expect(report?.limit).toBe(DEFAULT_LIMITS.max_expanded_nodes);
  expect(report?.components[0]).toEqual({ id: "b", kind: "bars", nodes: 5 });
  expect(report?.components[1]).toEqual({ id: "c", kind: "bars", nodes: 2 });
  expect(report?.used).toBe(7);
 });
 it("should name the largest contributors when the budget is exceeded", () => {
  const limits = { ...DEFAULT_LIMITS, max_expanded_nodes: 50 };
  const r = decode([{ id: "a", kind: "fat", rows: 40 }, { id: "b", kind: "fat", rows: 30 }], limits);
  expect(r.ok).toBe(false);
  if (!r.ok) { expect(r.error.code).toBe("limit_exceeded"); expect(r.error.message).toContain("b (fat)"); expect(r.error.message).toContain("a (fat) 41"); }
 });
});

describe("registry YAML lint (gap: quoted ` : !(`)", () => {
 it("should accept a negation inside a double-quoted expression after a ternary colon", () => {
  expect(lint_restricted_yaml('a:\n  - {expr: "(a) == true ? true : !((b) == true)"}\n')).toEqual([]);
  expect(lint_restricted_yaml("a: 'x : !(y)'\n")).toEqual([]);
 });
 it("should still reject real anchors, aliases and tags", () => {
  for (const text of ["a: &x 1\n", "a: *x\n", "a: !tag 1\n", "- !tag 1\n", "<<: {a: 1}\n"]) expect(lint_restricted_yaml(text).length).toBeGreaterThan(0);
 });
});
