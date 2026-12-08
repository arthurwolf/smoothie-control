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
