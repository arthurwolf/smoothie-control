// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type ComponentRegistry, type NodeDefinition, type ThemeTokens } from "@smoothie-control/contracts";
import { decode_theme, resolve_theme } from "../index.ts";
import { Driver, encode, frame, required, screen, theme } from "./runtime_helpers.ts";

export const registry = JSON.parse(await Bun.file(new URL("../../../../contracts/components/registry.json", import.meta.url)).text()) as ComponentRegistry;
const yaml = (extra: string) => encode(`schema_version: "0.1"\nid: test\nextends: themes/light.yaml\ncolors:\n  background: "#101010"\n  surface: "#202020"\n  foreground: "#f0f0f0"\n  accent: "#3060ff"\n  error: "#ff3030"\n  disabled: "#808080"\ntext:\n  body: { size: 12, weight: 400, line_height: 1.2 }\nspacing: {}\nradii: {}\nborders: {}\nfocus: { color: "#ffffff", width: 2 }\nstates: { disabled_opacity: 0.5, busy_label: Busy, error_label: Error }\nsound: { enabled: false, volume: 0.5 }\n${extra}`);
const decode = (extra: string) => decode_theme(yaml(extra), DEFAULT_LIMITS);

describe("theme components and ramps", () => {
 it("should decode component part overrides with variants and ramps", () => {
  const t = required(decode("components:\n  chip:\n    root:\n      background: surface\n      radius: 4\n      variants:\n        outlined:\n          border_color: accent\nramps:\n  heat: [\"#0000ff\", \"#ff0000\"]\n"));
  expect(t.components?.chip?.root?.background).toBe("surface");
  expect(t.components?.chip?.root?.variants?.outlined?.border_color).toBe("accent");
  expect(t.ramps?.heat).toEqual(["#0000ff", "#ff0000"]);
 });
 it("should reject malformed component maps and ramps", () => {
  for (const bad of ["components:\n  Chip: {}\n", "components:\n  chip:\n    root:\n      shadow: 3\n", "components:\n  chip:\n    root:\n      opacity: 4\n", "components:\n  chip: 3\n", "components:\n  chip:\n    root:\n      background: \"not a color!\"\n", "ramps:\n  h: [\"#000000\"]\n", "ramps:\n  h: [\"#000000\", \"red\"]\n", "ramps:\n  H: [\"#000000\", \"#ffffff\"]\n"]) expect(decode(bad).ok).toBe(false);
 });
 it("should let a package theme component entry win over a parent theme entry", () => {
  const parent = { ...theme, components: { chip: { root: { background: "surface", radius: 4 } }, card: { root: { radius: 2 } } } } as unknown as ThemeTokens;
  const child = { ...theme, components: { chip: { root: { background: "accent" } } } } as unknown as ThemeTokens;
  const merged = resolve_theme({ base: theme, package_theme: child, parents: new Map([["themes/parent.yaml", parent]]), limits: DEFAULT_LIMITS });
  expect(merged.tokens.components?.chip?.root?.background).toBe("accent");
 });
 it("should let a chosen theme with primitive styles replace the package's component overrides", () => {
  const package_theme = { ...theme, components: { chip: { root: { background: "surface", radius: 4 } }, card: { root: { radius: 2 } } } } as unknown as ThemeTokens;
  const look = { ...theme, components: { chip: { root: { radius: 0 } } }, primitives: { button: { edges: [{ top_left: "#ffffff", bottom_right: "#000000", width: 1 }] } } } as unknown as ThemeTokens;
  const merged = resolve_theme({ base: theme, package_theme, user_override: look, limits: DEFAULT_LIMITS });
  expect(merged.diagnostics).toEqual([]);
  expect(merged.tokens.components?.chip?.root?.background).toBeUndefined();
  expect(merged.tokens.components?.chip?.root?.radius).toBe(0);
  expect(merged.tokens.components?.card).toBeUndefined();
  const plain = resolve_theme({ base: theme, package_theme, user_override: { ...theme, components: { chip: { root: { radius: 0 } } } } as unknown as ThemeTokens, limits: DEFAULT_LIMITS });
  expect(plain.tokens.components?.chip?.root?.background).toBe("surface");
 });
});

describe("component style precedence in the scene", () => {
 const chip = (style?: Record<string, unknown>): NodeDefinition => ({ id: "c", kind: "chip", text: "PLA", ...(style ? { style } : {}) }) as unknown as NodeDefinition;
 const render = (themed: ThemeTokens, node: NodeDefinition) => {
  const driver = new Driver({ registry, theme: themed });
  return frame(driver.load(screen("t", [node])));
 };
 it("should use the registry default when the theme and node are silent", () => {
  const r = render(theme, chip());
  expect(r.nodes.find(n => n.id === "c")?.style.background).toBe(theme.colors.raised);
 });
 it("should let the theme override the registry default", () => {
  const themed = { ...theme, components: { chip: { root: { background: "accent" } } } } as unknown as ThemeTokens;
  expect(render(themed, chip()).nodes.find(n => n.id === "c")?.style.background).toBe(themed.colors.accent);
 });
 it("should let the node style override the theme", () => {
  const themed = { ...theme, components: { chip: { root: { background: "accent" } } } } as unknown as ThemeTokens;
  expect(render(themed, chip({ background: "#123456" })).nodes.find(n => n.id === "c")?.style.background).toBe("#123456");
 });
 it("should apply variant overrides from the theme", () => {
  const themed = { ...theme, components: { chip: { root: { variants: { tonal: { background: "#abcdef" } } } } } } as unknown as ThemeTokens;
  expect(render(themed, chip()).nodes.find(n => n.id === "c")?.style.background).toBe("#abcdef");
 });
});

it("shows unavailable accent buttons with the ordinary disabled palette", async () => {
 for (const name of ["light", "material-dark", "cyberpunk-dark", "blueprint-dark"]) {
  const source = Bun.file(new URL(`../../../../themes/${name}.yaml`, import.meta.url));
  const themed = required(decode_theme(new Uint8Array(await source.arrayBuffer()), DEFAULT_LIMITS));
  const accent = { background: "accent", foreground: "on_accent" };
  const ordinary = { background: "raised", foreground: "foreground" };
  const nodes: NodeDefinition[] = [
   { id: "available", kind: "button", text: "Available", style: accent },
   { id: "unavailable", kind: "button", text: "Unavailable", style: accent, enabled_when: "false" },
   { id: "ordinary", kind: "button", text: "Ordinary", style: ordinary, enabled_when: "false" },
  ];
  const result = frame(new Driver({ theme: themed }).load(screen("disabled_accent", nodes)));
  const available = result.nodes.find(node => node.id === "available")!;
  const unavailable = result.nodes.find(node => node.id === "unavailable")!;
  const disabled = result.nodes.find(node => node.id === "ordinary")!;
  expect(available.style.background).toBe(themed.colors.accent);
  expect(unavailable.interaction.enabled).toBe(false);
  expect(unavailable.style.background).toBe(disabled.style.background);
  expect(unavailable.style.foreground).toBe(disabled.style.foreground);
  expect(unavailable.style.opacity).toBe(disabled.style.opacity);
 }
});

describe("theme drop shadows", () => {
 const raised = "primitives:\n  button:\n    background: surface\n    shadows: [{y: 3, blur: 1, spread: -2, color: \"#00000033\"}, {y: 2, blur: 2, color: accent}]\n    states:\n      disabled: {shadows: []}\n";
 it("should decode shadows and default the missing offsets to zero", () => {
  const t = required(decode(raised));
  const shadows = t.primitives?.button?.shadows ?? [];
  expect(shadows.length).toBe(2);
  expect(shadows[0]).toMatchObject({ y: 3, blur: 1, spread: -2, color: "#00000033" });
  expect(shadows[1]?.x ?? 0).toBe(0);
  expect(t.primitives?.button?.states?.disabled?.shadows).toEqual([]);
 });
 it("should reject out-of-range, malformed and too many shadows", () => {
  const bad = [
   "primitives:\n  button:\n    shadows: [{y: 40, color: \"#000000\"}]\n",
   "primitives:\n  button:\n    shadows: [{blur: -1, color: \"#000000\"}]\n",
   "primitives:\n  button:\n    shadows: [{blur: 65, color: \"#000000\"}]\n",
   "primitives:\n  button:\n    shadows: [{y: 1}]\n",
   "primitives:\n  button:\n    shadows: [{y: 1, color: \"not a color!\"}]\n",
   "primitives:\n  button:\n    shadows: [{y: 1, depth: 2, color: \"#000000\"}]\n",
   "primitives:\n  button:\n    shadows: {y: 1, color: \"#000000\"}\n",
   `primitives:\n  button:\n    shadows: [${Array.from({ length: 5 }, () => "{y: 1, color: \"#000000\"}").join(", ")}]\n`,
  ];
  for (const extra of bad) expect(decode(extra).ok).toBe(false);
 });
 it("should give painted buttons resolved shadows and a shadow clip, and drop them when disabled", () => {
  const themed = required(decode(raised));
  const nodes: NodeDefinition[] = [
   { id: "go", kind: "button", text: "Go" },
   { id: "off", kind: "button", text: "Off", enabled_when: "false" },
  ];
  const result = frame(new Driver({ theme: themed }).load(screen("shadows", nodes)));
  const go = result.nodes.find(node => node.id === "go")!;
  if (!themed.colors.accent) throw new Error("Missing theme accent");
  expect(go.style.shadows?.map(s => s.color)).toEqual(["#00000033", themed.colors.accent]);
  expect(go.shadow_clip).toBeDefined();
  const clip = go.shadow_clip!;
  expect(clip.y + clip.height).toBeGreaterThan(go.bounds.y + go.bounds.height);
  expect(clip.x).toBeLessThanOrEqual(go.bounds.x);
  const off = result.nodes.find(node => node.id === "off")!;
  expect(off.style.shadows ?? []).toEqual([]);
  expect(off.shadow_clip).toBeUndefined();
 });
 it("should let a shadow spill out of a tight parent like CSS, but not out of a scrolling container", () => {
  const themed = required(decode(raised));
  const nodes = [
   { id: "row", kind: "container", children: [{ id: "tight", kind: "button", text: "Tight" }] },
   { id: "pane", kind: "container", layout: { overflow: "scroll" }, children: [{ id: "inner", kind: "button", text: "Inner" }] },
  ] as unknown as NodeDefinition[];
  const result = frame(new Driver({ theme: themed }).load(screen("spill", nodes)));
  const find = (id: string) => result.nodes.find(node => node.id === id)!;
  const row = find("row"), tight = find("tight"), pane = find("pane"), inner = find("inner");
  expect(tight.bounds.y + tight.bounds.height).toBe(row.bounds.y + row.bounds.height);
  expect(tight.shadow_clip!.y + tight.shadow_clip!.height).toBeGreaterThan(row.bounds.y + row.bounds.height);
  expect(inner.shadow_clip!.y + inner.shadow_clip!.height).toBeLessThanOrEqual(pane.bounds.y + pane.bounds.height);
 });
 it("should give the botify buttons elevation 2 shadows", async () => {
  const source = Bun.file(new URL("../../../../themes/botify.yaml", import.meta.url));
  const themed = required(decode_theme(new Uint8Array(await source.arrayBuffer()), DEFAULT_LIMITS));
  const result = frame(new Driver({ theme: themed }).load(screen("botify", [{ id: "go", kind: "button", text: "Go" } as NodeDefinition])));
  const go = result.nodes.find(node => node.id === "go")!;
  expect(go.style.shadows?.length).toBe(3);
  expect(go.style.radius).toBe(4);
 });
});
