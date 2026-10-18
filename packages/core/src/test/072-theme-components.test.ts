// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type ComponentRegistry, type NodeDefinition, type ThemeTokens } from "@smoothie-control/contracts";
import { decode_theme, resolve_theme } from "../index.ts";
import { parse_binding } from "../state/binding_parser.ts";
import { evaluate_draw } from "../render/draw_eval.ts";
import { part_color, part_style, theme_color } from "../render/part_style.ts";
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
 it("should accept the new optional color tokens and fall back when they are absent", () => {
  const t = required(decode(""));
  expect(theme_color(t, "on_accent")).toBeDefined();
  expect(theme_color(t, "success")).toBe(theme_color(t, "accent"));
  const with_tokens = { ...t, colors: { ...t.colors, success: "#00ff00" } } as ThemeTokens;
  expect(theme_color(with_tokens, "success")).toBe("#00ff00");
  expect(theme_color(with_tokens, "heat_hot")).toBe(with_tokens.colors.error);
 });
 it("should layer registry default < theme part < theme variant", () => {
  const origin = { kind: "chip", part: "root", variant: "outlined", parts: { root: { background: "raised", radius: 16 } } };
  const base = { ...theme, components: { chip: { root: { background: "surface", variants: { outlined: { border_color: "accent" } } } } } } as unknown as ThemeTokens;
  expect(part_style(origin as never, base)).toMatchObject({ background: "surface", radius: 16, border_color: "accent" });
  expect(part_style(origin as never, theme)).toMatchObject({ background: "raised", radius: 16 });
  expect(part_color(origin as never, base, "part:root.background")).toBe(theme_color(base, "surface"));
  expect(part_color(origin as never, base, "part:missing")).toBeUndefined();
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
  expect(r.nodes.find(n => n.id === "c")?.style.background).toBe(theme_color(theme, "raised"));
 });
 it("should let the theme override the registry default", () => {
  const themed = { ...theme, components: { chip: { root: { background: "accent" } } } } as unknown as ThemeTokens;
  expect(render(themed, chip()).nodes.find(n => n.id === "c")?.style.background).toBe(theme_color(themed, "accent"));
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

describe("draw colors from the theme", () => {
 const themed = { ...theme, ramps: { heat: ["#0000ff", "#ff0000"] }, components: { chip: { label: { foreground: "#00ff00" } } } } as unknown as ThemeTokens;
 const env = (extra: Record<string, unknown> = {}) => ({ limits: DEFAULT_LIMITS, theme: themed, snapshot: { screen: {}, session: {}, machine: {}, capabilities: {} } as never, box: { width: 10, height: 10 }, foreground: "#010203", node_id: "n", parse: (text: string) => parse_binding(text, DEFAULT_LIMITS, "draw"), ...extra });
 const color_of = (items: unknown, extra: Record<string, unknown> = {}) => (evaluate_draw(items as never, env(extra) as never).primitives[0] as { color: string }).color;
 it("should sample ramps by position and clamp outside 0..1", () => {
  expect(color_of([{ kind: "rect", x: 0, y: 0, width: 1, height: 1, color: "=ramp('heat', 0.5)" }])).toBe("#800080");
  expect(color_of([{ kind: "rect", x: 0, y: 0, width: 1, height: 1, color: "=ramp('heat', 7)" }])).toBe("#ff0000");
 });
 it("should resolve part references through the component origin and the theme", () => {
  const component = { kind: "chip", part: "root", parts: { label: { foreground: "accent" } } };
  expect(color_of([{ kind: "rect", x: 0, y: 0, width: 1, height: 1, color: "part:label" }], { component })).toBe("#00ff00");
 });
 it("should use the node foreground for current and omit unknown part references with a diagnostic", () => {
  expect(color_of([{ kind: "rect", x: 0, y: 0, width: 1, height: 1, color: "current" }])).toBe("#010203");
  const out = evaluate_draw([{ kind: "rect", x: 0, y: 0, width: 1, height: 1, color: "part:nothing" }] as never, env() as never);
  expect(out.primitives.length === 0 || out.diagnostics.length > 0).toBe(true);
 });
 it("should expose component state to draw expressions", () => {
  const items = [{ kind: "rect", x: 0, y: 0, width: 1, height: 1, color: "=component.focused ? '#ffffff' : '#000000'" }];
  expect(color_of(items, { component_state: { focused: true } })).toBe("#ffffff");
  expect(color_of(items, { component_state: { focused: false } })).toBe("#000000");
 });
});
