// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type ComponentRegistry, type NodeDefinition } from "@smoothie-control/contracts";
import { decode_screen_value, find_component, validate_registry } from "../index.ts";
import { Driver, frame, required, screen } from "./runtime_helpers.ts";

const registry = required(validate_registry(JSON.parse(await Bun.file(new URL("../../../../contracts/components/registry.json", import.meta.url)).text())));
const decode = (children: unknown[], options: { registry?: ComponentRegistry } = { registry }, limits = DEFAULT_LIMITS) => decode_screen_value(screen("e", children as NodeDefinition[]) as never, limits, "", options as never);
const ok = (children: unknown[]) => { const r = decode(children); if (!r.ok) throw new Error(`${r.error.code}: ${r.error.message}`); return r.value; };
const find = (node: NodeDefinition, id: string): NodeDefinition | undefined => node.id === id ? node : (node.children ?? []).map(c => find(c, id)).find(Boolean);
const kinds = (node: NodeDefinition): string[] => [node.kind, ...(node.children ?? []).flatMap(kinds)];

describe("registry loading", () => {
 it("should accept the generated registry and expose the seed components", () => {
  for (const kind of ["badge", "card", "chip", "divider", "label", "progress_circular"]) expect(Object.keys(registry.components)).toContain(kind);
  expect(find_component(registry, "chip")?.kind).toBe("chip");
  expect(find_component(registry, "container")).toBeUndefined();
  expect(find_component(registry, "__proto__")).toBeUndefined();
  expect(find_component(undefined, "chip")).toBeUndefined();
 });
 it("should reject registries that shadow primitives or contain forbidden keys", () => {
  expect(validate_registry({ components: { button: registry.components.chip } }).ok).toBe(false);
  expect(validate_registry({ components: { Chip: registry.components.chip } }).ok).toBe(false);
  expect(validate_registry(JSON.parse('{"components":{"x":{"__proto__":{},"kind":"x"}}}')).ok).toBe(false);
  expect(validate_registry({ components: { chip: { ...registry.components.chip, kind: "other" } } }).ok).toBe(false);
  expect(validate_registry({ components: { chip: { ...registry.components.chip, expand: [] } } }).ok).toBe(false);
  expect(validate_registry({ components: {}, schema_version: "9.9" }).ok).toBe(false);
  expect(validate_registry(null).ok).toBe(false);
 });
 it("should accept an empty registry and default to no library kinds", () => {
  expect(validate_registry({ components: {} }).ok).toBe(true);
 });
});

describe("unknown kinds", () => {
 it("should still fail for library kinds when no registry is supplied", () => {
  expect(decode([{ id: "c", kind: "chip", text: "PLA" }], {}).ok).toBe(false);
  expect(decode_screen_value(screen("e", [{ id: "c", kind: "chip", text: "PLA" } as never]) as never, DEFAULT_LIMITS).ok).toBe(false);
 });
 it("should fail for kinds that are in neither the primitives nor the registry", () => {
  expect(decode([{ id: "c", kind: "gizmo" }]).ok).toBe(false);
 });
 it("should treat a registry as inert for primitive kinds", () => {
  expect(decode([{ id: "b", kind: "button", text: "ok" }]).ok).toBe(true);
 });
});

describe("expansion output", () => {
 it("should expand a chip into container, label and generated ids", () => {
  const root = ok([{ id: "material", kind: "chip", text: "PLA" }]).root;
  const chip = find(root, "material") as NodeDefinition;
  expect(chip.kind).toBe("container");
  expect(find(chip, "material.label")?.text).toBe("PLA");
  expect(chip.component).toMatchObject({ kind: "chip", part: "root" });
  expect(find(chip, "material.label")?.component).toMatchObject({ kind: "chip", part: "label" });
  expect(chip.a11y?.role).toBe("group");
 });
 it("should add the close button only when closable and wire the dismissed state", () => {
  const plain = ok([{ id: "a", kind: "chip", text: "x" }]);
  expect(find(plain.root, "a.close")).toBeUndefined();
  const closable = ok([{ id: "b", kind: "chip", text: "x", closable: true, events: { close: [{ kind: "set_state", scope: "session", key: "closed", value: true }] } }]);
  const button = find(closable.root, "b.close") as NodeDefinition;
  expect(button.kind).toBe("button");
  expect(button.events?.activate?.map(a => a.kind)).toEqual(["set_state", "set_state"]);
  expect(closable.state_defaults).toEqual({ "b.dismissed": false });
  expect((find(closable.root, "b") as NodeDefinition).bindings?.visible).toBe("!screen.b.dismissed");
 });
 it("should hide a dismissed chip at runtime when its close control is activated", () => {
  const driver = new Driver({ registry });
  const first = frame(driver.load(screen("chips", [{ id: "f", kind: "chip", text: "PLA", closable: true } as never], { initial_focus: "f.close" })));
  expect(first.nodes.some(n => n.id === "f")).toBe(true);
  const after = frame(driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } }));
  expect(after.nodes.some(n => n.id === "f")).toBe(false);
 });
 it("should splice authored children into the card slot and keep their ids", () => {
  const root = ok([{ id: "c", kind: "card", title: "Hotend", children: [{ id: "inner", kind: "text", text: "200" }] }]).root;
  const inner = find(root, "inner");
  expect(inner?.text).toBe("200");
  expect(find(root, "c.title")?.text).toBe("Hotend");
  expect((find(root, "c") as NodeDefinition).a11y?.label).toBe("Hotend");
 });
 it("should expand library components nested inside library components", () => {
  const root = ok([{ id: "c", kind: "card", title: "t", children: [{ id: "chip1", kind: "chip", text: "PLA" }] }]).root;
  expect(find(root, "chip1.label")?.text).toBe("PLA");
  expect(kinds(root).includes("chip")).toBe(false);
 });
 it("should keep a bound prop as a binding instead of a literal", () => {
  const root = ok([{ id: "t", kind: "chip", bindings: { text: "screen.name" } }]).root;
  expect(find(root, "t.label")?.bindings?.text).toBe("screen.name");
 });
 it("should expand progress_circular into a canvas that requires an accessible label", () => {
  expect(decode([{ id: "p", kind: "progress_circular", value: 40 }]).ok).toBe(false);
  const root = ok([{ id: "p", kind: "progress_circular", value: 40, a11y: { label: "Heating" } }]).root;
  const p = find(root, "p") as NodeDefinition;
  expect(p.a11y?.role).toBe("progressbar");
  expect(kinds(p)).toContain("canvas");
 });
 it("should render a progress_circular into drawn primitives", () => {
  const driver = new Driver({ registry });
  const r = frame(driver.load(screen("pc", [{ id: "p", kind: "progress_circular", value: 40, a11y: { label: "Heating" }, layout: { width: 48, height: 48 } } as never])));
  const canvas = r.nodes.find(n => n.kind === "canvas");
  expect(canvas?.draw?.length).toBeGreaterThan(0);
 });
 it("should produce deterministic output for repeated expansion", () => {
  const a = JSON.stringify(ok([{ id: "x", kind: "chip", text: "PLA", closable: true }]));
  const b = JSON.stringify(ok([{ id: "x", kind: "chip", text: "PLA", closable: true }]));
  expect(a).toBe(b);
 });
});

describe("expansion validation", () => {
 const bad = (use: Record<string, unknown>) => { const r = decode([{ id: "u", ...use }]); return r.ok ? "ok" : r.error.code; };
 it("should report missing required props with the author pointer", () => {
  const r = decode([{ id: "u", kind: "chip" }]);
  expect(r.ok).toBe(false);
  if (!r.ok) expect(JSON.stringify(r.error.details)).toContain("/root/children/0");
 });
 it("should reject unknown props, wrong types and bad enum members", () => {
  expect(bad({ kind: "chip", text: "x", bogus: 1 })).not.toBe("ok");
  expect(bad({ kind: "chip", text: 5 })).not.toBe("ok");
  expect(bad({ kind: "chip", text: "x", closable: "yes" })).not.toBe("ok");
  expect(bad({ kind: "chip", text: "x", tone: "plaid" })).not.toBe("ok");
  expect(bad({ kind: "chip", text: "x", variant: "plaid" })).not.toBe("ok");
  expect(bad({ kind: "chip", text: "x", size: "huge" })).not.toBe("ok");
  expect(bad({ kind: "progress_circular", value: "high", a11y: { label: "x" } })).not.toBe("ok");
  expect(bad({ kind: "divider", orientation: "diagonal" })).not.toBe("ok");
 });
 it("should reject bindings for props that are not bindable", () => {
  expect(bad({ kind: "chip", text: "x", bindings: { tone: "screen.t" } })).not.toBe("ok");
  expect(bad({ kind: "chip", bindings: { text: "screen.t" } })).toBe("ok");
  expect(bad({ kind: "chip", text: "x", bindings: { text: "screen.t" } })).not.toBe("ok");
 });
 it("should reject events the component does not declare and bad assets", () => {
  expect(bad({ kind: "chip", text: "x", events: { activate: [] } })).not.toBe("ok");
  expect(bad({ kind: "chip", text: "x", icon: "../escape.png" })).not.toBe("ok");
  expect(bad({ kind: "chip", text: "x", icon: "icons/ok.png" })).toBe("ok");
 });
 it("should reject duplicate ids between authored and generated nodes", () => {
  const r = decode([{ id: "a", kind: "chip", text: "x" }, { id: "a.label", kind: "text", text: "clash" }]);
  expect(r.ok).toBe(false);
 });
 it("should reject a library node whose id would be reserved or empty", () => {
  expect(decode([{ kind: "chip", text: "x" }]).ok).toBe(false);
  expect(decode([{ id: "", kind: "chip", text: "x" }]).ok).toBe(false);
 });
 it("should reject a registry-supplied expansion that exceeds the node budget", () => {
  const many = Array.from({ length: 700 }, (_, i) => ({ id: `c${i}`, kind: "chip", text: "x", closable: true }));
  const r = decode(many);
  expect(r.ok).toBe(false);
  if (!r.ok) expect(["limit_exceeded"]).toContain(r.error.code);
 });
 it("should enforce the expanded-node limit separately from the authored node limit", () => {
  const tight = { ...DEFAULT_LIMITS, max_expanded_nodes: 2 };
  expect(decode([{ id: "a", kind: "chip", text: "x", closable: true }], { registry }, tight).ok).toBe(false);
  expect(decode([{ id: "a", kind: "label", text: "x" }], { registry }, { ...DEFAULT_LIMITS, max_expanded_nodes: 4 }).ok).toBe(true);
 });
 it("should enforce the expansion depth limit for nested library components", () => {
  // A synthetic chain n0 -> n1 -> ... -> n5 -> text, each template containing the next library kind.
  const chain: Record<string, unknown> = {};
  for (let i = 0; i < 6; i++) chain[`n${i}`] = { kind: `n${i}`, expand: { kind: "container", part: "root", children: [i === 5 ? { kind: "text", part: "leaf", text: "x" } : { kind: `n${i + 1}`, part: "inner" }] } };
  const deep = required(validate_registry({ components: chain }));
  expect(decode([{ id: "top", kind: "n0" }], { registry: deep }, { ...DEFAULT_LIMITS, max_expansion_depth: 4 }).ok).toBe(false);
  expect(decode([{ id: "top", kind: "n0" }], { registry: deep }, { ...DEFAULT_LIMITS, max_expansion_depth: 8 }).ok).toBe(true);
 });
 it("should not let placeholder-looking author text be expanded a second time", () => {
  const root = ok([{ id: "p", kind: "chip", text: "{{id}} {{state.dismissed}}" }]).root;
  expect(find(root, "p.label")?.text).toBe("{{id}} {{state.dismissed}}");
 });
 it("should not carry the component origin into authored children of a slot", () => {
  const root = ok([{ id: "c", kind: "card", title: "t", children: [{ id: "inner", kind: "text", text: "x" }] }]).root;
  expect(find(root, "inner")?.component).toBeUndefined();
 });
 it("should reject an authored component field", () => {
  expect(decode([{ id: "a", kind: "text", text: "x", component: { kind: "chip", part: "root" } }]).ok).toBe(false);
 });
});
