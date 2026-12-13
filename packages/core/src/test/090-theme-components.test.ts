// External
import { describe, expect, it } from "bun:test";
// Ours
import type { NodeDefinition, RenderFrame, ThemeTokens } from "@smoothie-control/contracts";
import { part_style, resolve_color, theme_color } from "../index.ts";
import { THEME_NAMES, decode_nodes, entries, example_node, registry, render_node, themes, type Node } from "./components_helpers.ts";
import { required } from "./runtime_helpers.ts";

// Validation of the four shipped themes against the component registry (components-v0.1 section 6, design spec section 6):
// every override targets a real part, every color token the registry uses resolves, and the default look of every
// component meets WCAG contrast (4.5:1 for text, 3:1 for other parts) in all four themes.

const OPTIONAL_TOKENS = ["surface_variant", "outline", "info", "heat_cold", "heat_hot", "grid", "axis_x", "axis_y", "axis_z", "axis_e", "overlay", "scrim"] as const;
const RAMP_NAMES = ["heat", "viridis", "plasma", "diverging", "temperature"] as const;
const HEX = /^#[0-9a-f]{6}([0-9a-f]{2})?$/iu;
const TOKEN_NAME = /^[a-z][a-z0-9_]*$/u;
const kinds = [...entries.keys()].sort();

interface Rgba { readonly r: number; readonly g: number; readonly b: number; readonly a: number }
const parse = (color: string): Rgba | undefined => {
 const m = /^#([0-9a-f]{6})([0-9a-f]{2})?$/iu.exec(color);
 if (!m) return undefined;
 const n = parseInt(m[1] as string, 16);
 return { r: (n >> 16) & 255, g: (n >> 8) & 255, b: n & 255, a: m[2] ? parseInt(m[2], 16) / 255 : 1 };
};
const over = (top: Rgba, below: Rgba): Rgba => ({ r: top.r * top.a + below.r * (1 - top.a), g: top.g * top.a + below.g * (1 - top.a), b: top.b * top.a + below.b * (1 - top.a), a: 1 });
const luminance = (c: Rgba): number => {
 const lin = (v: number): number => { const s = v / 255; return s <= 0.04045 ? s / 12.92 : ((s + 0.055) / 1.055) ** 2.4; };
 return 0.2126 * lin(c.r) + 0.7152 * lin(c.g) + 0.0722 * lin(c.b);
};
/** WCAG 2 contrast ratio; a translucent foreground is composited over the background first. */
const contrast = (foreground: Rgba, background: Rgba): number => {
 const f = luminance(over(foreground, background)), b = luminance(background);
 return (Math.max(f, b) + 0.05) / (Math.min(f, b) + 0.05);
};
const solid = (color: string, base: Rgba): Rgba | undefined => { const c = parse(color); return c ? over(c, base) : undefined; };

describe("shipped themes: tokens, ramps and component overrides", () => {
 for (const name of THEME_NAMES) {
  const theme = themes[name] as ThemeTokens;
  it(`should decode ${name} with every optional color token and ramp defined`, () => {
   for (const token of OPTIONAL_TOKENS) expect(theme.colors[token], `${name} colors.${token}`).toMatch(HEX);
   for (const ramp of RAMP_NAMES) {
    const stops = theme.ramps?.[ramp];
    expect(stops, `${name} ramps.${ramp}`).toBeDefined();
    expect((stops as readonly string[]).length).toBeGreaterThanOrEqual(5);
   }
   expect(Object.keys(theme.components ?? {}).length).toBeGreaterThan(40);
  });
  it(`should give ${name} distinct values to the series and axis tokens that charts and machine views draw side by side`, () => {
   const distinct = (tokens: readonly string[]): void => {
    const values = tokens.map(token => (theme_color(theme, token) as string).toLowerCase());
    expect(new Set(values).size, `${name}: ${tokens.join(", ")} -> ${values.join(", ")}`).toBe(values.length);
   };
   distinct(["axis_x", "axis_y", "axis_z", "axis_e"]);
   distinct(["accent", "success", "warning", "info", "error", "heat_hot", "heat_cold", "outline"]);
  });
  it(`should keep every ramp stop of ${name} visible against its surface and its stops distinct`, () => {
   // A glass theme has a translucent surface: judge the ramp on it as it shows over the page color.
   const surface = solid(theme.colors.surface as string, parse(theme.colors.background as string) as Rgba) as Rgba;
   for (const [ramp, stops] of Object.entries(theme.ramps ?? {})) {
    stops.forEach((stop, index) => {
     expect(contrast(parse(stop) as Rgba, surface), `${name} ramps.${ramp}[${index}] ${stop} on surface`).toBeGreaterThanOrEqual(1.5);
     if (index > 0) expect(stop.toLowerCase(), `${name} ramps.${ramp} repeats a stop`).not.toBe((stops[index - 1] as string).toLowerCase());
    });
   }
  });
  it(`should target only kinds, parts and variants that exist in the registry (${name})`, () => {
   const problems: string[] = [];
   for (const [kind, parts] of Object.entries(theme.components ?? {})) {
    const definition = registry.components[kind];
    if (!definition) { problems.push(`unknown kind ${kind}`); continue; }
    for (const [part, style] of Object.entries(parts)) {
     if (!definition.parts || !Object.hasOwn(definition.parts, part)) { problems.push(`${kind}.${part}: part not in the registry`); continue; }
     const variant_names = Object.keys(definition.variants?.values ?? {});
     for (const variant of Object.keys(style.variants ?? {})) if (!variant_names.includes(variant)) problems.push(`${kind}.${part}: variant ${variant} not declared by ${kind}`);
    }
   }
   expect(problems).toEqual([]);
  });
  it(`should reference only color tokens that resolve in ${name}`, () => {
   const unresolved: string[] = [];
   const check = (where: string, value: string | undefined): void => {
    if (value === undefined || HEX.test(value)) return;
    if (!TOKEN_NAME.test(value) || theme_color(theme, value) === undefined) unresolved.push(`${where}=${value}`);
   };
   for (const [kind, parts] of Object.entries(theme.components ?? {})) for (const [part, style] of Object.entries(parts)) {
    for (const field of ["background", "foreground", "border_color"] as const) check(`${kind}.${part}.${field}`, style[field]);
    for (const [variant, v] of Object.entries(style.variants ?? {})) for (const field of ["background", "foreground", "border_color"] as const) check(`${kind}.${part}.${variant}.${field}`, v[field]);
   }
   expect(unresolved).toEqual([]);
  });
 }
});

/** Color token names the registry uses in part defaults, part variants and value tables (placeholders excluded). */
function registry_color_tokens(): Map<string, string[]> {
 const used = new Map<string, string[]>();
 const note = (token: unknown, where: string): void => {
  if (typeof token !== "string" || token.includes("{{") || HEX.test(token) || !TOKEN_NAME.test(token)) return;
  used.set(token, [...(used.get(token) ?? []), where]);
 };
 for (const [kind, entry] of entries) {
  const parts = (entry as unknown as { parts?: Record<string, { defaults?: Record<string, unknown>; variants?: Record<string, Record<string, unknown>> }> }).parts ?? {};
  for (const [part, definition] of Object.entries(parts)) {
   for (const field of ["background", "foreground", "border_color"]) {
    note(definition.defaults?.[field], `${kind}.${part}`);
    for (const [variant, style] of Object.entries(definition.variants ?? {})) note(style[field], `${kind}.${part}.${variant}`);
   }
  }
  const props = (entry as unknown as { props?: Record<string, { type?: string; values?: unknown }> }).props ?? {};
  for (const [prop, definition] of Object.entries(props)) {
   const table = definition.values;
   if (typeof table !== "object" || table === null || Array.isArray(table)) continue;
   for (const [member, fields] of Object.entries(table as Record<string, unknown>)) {
    if (typeof fields !== "object" || fields === null) continue;
    for (const [field, value] of Object.entries(fields as Record<string, unknown>)) if (/(^|_)(color|on|tone)$/u.test(field)) note(value, `${kind}.${prop}.${member}.${field}`);
   }
  }
 }
 return used;
}

describe("color tokens used by the registry", () => {
 const used = registry_color_tokens();
 it("should only use tokens that a theme defines or the core derives", () => {
  // A token is known when the engine resolves it in the light theme: its own colours plus the derived fallbacks.
  const is_known = (token: string): boolean => theme_color(themes.light as ThemeTokens, token) !== undefined;
  const strange = [...used].filter(([token]) => !is_known(token)).map(([token, where]) => `${token} (${where.slice(0, 3).join(", ")})`);
  expect(strange).toEqual([]);
 });
 it("should resolve every used token in every shipped theme", () => {
  expect(used.size).toBeGreaterThan(15);
  const unresolved: string[] = [];
  for (const name of THEME_NAMES) for (const token of used.keys()) if (theme_color(themes[name] as ThemeTokens, token) === undefined) unresolved.push(`${name}: ${token}`);
  expect(unresolved).toEqual([]);
 });
 it("should resolve to opaque hex colors in the rendered examples of every kind in every theme", () => {
  const bad: string[] = [];
  for (const name of THEME_NAMES) for (const kind of kinds) {
   const rendered = render_node(example_node(kind, "complete"), { theme: name, viewport: "desktop" });
   for (const node of rendered.frame.nodes) for (const field of ["foreground", "background", "border_color"] as const) {
    const value = node.style[field];
    if (value !== undefined && !HEX.test(value)) bad.push(`${name}/${kind}/${node.id}.${field}=${value}`);
   }
  }
  expect(bad).toEqual([]);
 }, 900_000);
});

// Contrast of the default look, part by part. Each generated node knows its component origin, so the style a part really
// gets (registry default, theme override, theme variant) is read with the same part_style() the renderer uses.
type DecodedNode = NodeDefinition & { readonly children?: readonly DecodedNode[] };
function* walk(node: DecodedNode): Generator<DecodedNode> { yield node; for (const child of node.children ?? []) yield* walk(child); }
const TEXT_KINDS = new Set(["text", "button", "value", "number_input", "text_input"]);

/** Instances to inspect for a kind: the minimal example at its default variant, the complete example, and one minimal per tone. */
function instances(kind: string): Node[] {
 const out: Node[] = [];
 const minimal = example_node(kind, "minimal");
 delete (minimal as Record<string, unknown>).variant;
 out.push(minimal);
 out.push(example_node(kind, "complete"));
 const tone = entries.get(kind)?.props?.tone as { values?: unknown } | undefined;
 const tones = tone && typeof tone.values === "object" && tone.values !== null ? (Array.isArray(tone.values) ? tone.values : Object.keys(tone.values)) : [];
 for (const value of tones) { const node = example_node(kind, "minimal"); delete (node as Record<string, unknown>).variant; (node as Record<string, unknown>).tone = value; out.push(node); }
 return out;
}

/** Part-level contrast failures of one kind in one theme (text parts need 4.5:1, other parts with both colors 3:1). */
export function part_contrast_problems(kind: string, theme_name: string): string[] {
 const theme = themes[theme_name] as ThemeTokens;
 const default_variant = registry.components[kind]?.variants?.default;
 const problems = new Set<string>();
 for (const node of instances(kind)) {
  const decoded = decode_nodes([node]);
  const root = required(decoded).root as unknown as DecodedNode;
  for (const item of walk(root)) {
   const origin = item.component;
   if (!origin || origin.kind !== kind) continue;
   if (origin.variant !== undefined && origin.variant !== default_variant) continue;
   const style = part_style(origin, theme);
   const is_text = style.text_role !== undefined || TEXT_KINDS.has(item.kind);
   if (style.background === undefined || (style.opacity ?? 1) < 1) continue;
   const foreground = style.foreground ?? (is_text ? "foreground" : undefined);
   if (foreground === undefined) continue;
   const background = parse(resolve_color(theme, style.background));
   const fg = parse(resolve_color(theme, foreground));
   if (!background || !fg || background.a < 0.99) continue;
   const needed = is_text ? 4.5 : 3;
   const ratio = contrast(fg, background);
   if (ratio < needed) problems.add(`${kind}.${origin.part}${origin.variant ? `/${origin.variant}` : ""} ${foreground} on ${style.background}: ${ratio.toFixed(2)} < ${needed}`);
  }
 }
 return [...problems];
}

/** Text drawn in a rendered frame against what is actually behind it (container fills in paint order, then canvas fills). */
export function text_contrast_problems(frame: RenderFrame, theme: ThemeTokens): string[] {
 const out: string[] = [];
 const page = parse(theme.colors.background as string) as Rgba;
 const nodes = frame.nodes;
 const background_at = (index: number, x: number, y: number, draw_limit: number): Rgba => {
  let below = page;
  for (let i = 0; i <= index; i++) {
   const node = nodes[i] as RenderFrame["nodes"][number];
   const fill = parse(node.style.background ?? "");
   const b = node.bounds;
   if (fill && fill.a > 0 && x >= b.x && x <= b.x + b.width && y >= b.y && y <= b.y + b.height) below = over({ ...fill, a: fill.a * (node.style.opacity ?? 1) }, below);
   const limit = i === index ? draw_limit : node.draw?.length ?? 0;
   for (let j = 0; j < limit; j++) {
    const primitive = node.draw?.[j] as unknown as { kind: string; x: number; y: number; width: number; height: number; radius: number; color?: string };
    const color = parse(primitive.color ?? "");
    if (!color || color.a <= 0) continue;
    if ((primitive.kind === "rect" || primitive.kind === "rounded_rect") && x >= b.x + primitive.x && x <= b.x + primitive.x + primitive.width && y >= b.y + primitive.y && y <= b.y + primitive.y + primitive.height) below = over(color, below);
    else if (primitive.kind === "circle" && (x - b.x - primitive.x) ** 2 + (y - b.y - primitive.y) ** 2 <= primitive.radius ** 2) below = over(color, below);
   }
  }
  return below;
 };
 nodes.forEach((node, index) => {
  if ((node.style.opacity ?? 1) < 1) return;
  const check = (label: string, color: string | undefined, x: number, y: number, draw_limit: number): void => {
   const fg = parse(color ?? "");
   if (!fg || fg.a === 0) return;
   const below = background_at(index, x, y, draw_limit);
   const ratio = contrast(fg, below);
   if (ratio < 4.5) out.push(`${node.id} "${label.slice(0, 24)}" ${color} on ${solid("#000000", below) ? "#" + [below.r, below.g, below.b].map(v => Math.round(v).toString(16).padStart(2, "0")).join("") : "?"}: ${ratio.toFixed(2)}`);
  };
  if (node.text !== undefined && node.text !== "" && node.bounds.width > 1 && node.bounds.height > 1) check(node.text, node.style.foreground, node.bounds.x + node.bounds.width / 2, node.bounds.y + node.bounds.height / 2, 0);
  (node.draw ?? []).forEach((primitive, j) => {
   const text = primitive as unknown as { kind: string; text?: string; color?: string; x: number; y: number };
   if (text.kind === "text" && text.text) check(text.text, text.color, node.bounds.x + text.x, node.bounds.y + text.y, j);
  });
 });
 return out;
}

/**
 * Component defaults that fail contrast in a theme regardless of what the theme chooses. They are reported in the
 * wave notes for the component authors; the list only shrinks. Format: `<theme>/<kind>/<example>: <first node id suffix>`.
 */
const KNOWN_COMPONENT_DEFAULT_FAILURES: readonly string[] = [];

describe("contrast of the default look: parts", () => {
 for (const kind of kinds) {
  it(`should give ${kind} readable parts in all four themes`, () => {
   const problems: string[] = [];
   for (const name of THEME_NAMES) for (const problem of part_contrast_problems(kind, name)) problems.push(`[${name}] ${problem}`);
   expect(problems).toEqual([]);
  }, 60_000); // every colour lookup is one engine call that re-validates the theme
 }
});

describe("contrast of the default look: rendered text", () => {
 for (const kind of kinds) {
  it(`should render the examples of ${kind} with readable text in all four themes`, () => {
   const problems: string[] = [];
   for (const name of THEME_NAMES) for (const which of ["minimal", "complete"] as const) {
    const rendered = render_node(example_node(kind, which), { theme: name, viewport: "desktop" });
    for (const problem of text_contrast_problems(rendered.frame, themes[name] as ThemeTokens)) {
     const key = `${name}/${kind}/${which}: ${problem}`;
     if (!KNOWN_COMPONENT_DEFAULT_FAILURES.some(known => key.startsWith(known))) problems.push(key);
    }
   }
   expect(problems).toEqual([]);
  });
 }
});
