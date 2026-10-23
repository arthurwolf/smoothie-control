// Source cases of the shared component-library parity fixtures (contracts/fixtures/components/*.json).
// The TypeScript core is the reference: generate_component_fixtures.ts runs every case through it and stores the
// resulting RenderFrame JSON; the native harness (component_cases.cpp) must reproduce it exactly.
// Ours
import { WRAP_CASES } from "./wrap_cases.ts";
import type { JsonValue } from "../../../packages/contracts/src/index.ts";

/** One scripted input step; node-relative steps are resolved to absolute coordinates against the previous frame. */
export type Step =
 | { readonly label: string; readonly events: readonly Readonly<Record<string, JsonValue>>[] }
 | { readonly label: string; readonly tap: string }
 | { readonly label: string; readonly local: string; readonly phase: "down" | "move" | "up" | "cancel"; readonly x: number; readonly y: number }
 /** controls_changed core event (controls-and-indicators-v0.1 section 2). */
 | { readonly label: string; readonly controls: string }
 /** tick core event at an absolute runtime clock time in milliseconds; drives the scroll-more blip animation. */
 | { readonly label: string; readonly tick: number }
 /** machine_snapshot core event: the snapshot JSON is replayed natively field for field. */
 | { readonly label: string; readonly snapshot: Readonly<Record<string, JsonValue>> };
export interface ParityCase {
 readonly measurement?: "wrapped_cells";
 readonly name: string;
 readonly description: string;
 readonly viewport?: Readonly<Record<string, JsonValue>>;
 /** Repository-relative theme file (resolved into the fixture), default themes/light.yaml. */
 readonly theme?: string;
 /** Package theme layers merged over the base with resolve_theme (inline theme objects without extends). */
 readonly theme_layers?: readonly Readonly<Record<string, JsonValue>>[];
 readonly screen: Readonly<Record<string, JsonValue>>;
 readonly steps?: readonly Step[];
 /** Control scheme the runtime starts with (none, encoder, cross, two_button); default none. */
 readonly controls?: string;
}

const screen = (id: string, children: readonly JsonValue[], extra: Readonly<Record<string, JsonValue>> = {}): Record<string, JsonValue> => ({ schema_version: "0.1", id, root: { id: "root", kind: "container", layout: { direction: "column", gap: 6, padding: 6 }, children: [...children] }, ...extra });
const set = (key: string, value: JsonValue) => ({ kind: "set_state", scope: "screen", key, value });
const expr = (text: string): JsonValue => ({ expr: text });
const wide = { width: 320, height: 240, scale: 1, shape: "rect", density: 1, orientation: "landscape", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } } as const;
const round = { width: 240, height: 240, scale: 1, shape: "round", density: 1, orientation: "landscape", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } } as const;

const readouts = ["px", "py", "pu", "pv", "pdx", "pdy", "pp", "d", "w", "log"].map(key => ({ id: `r_${key}`, kind: "value", bindings: { value: `screen.${key}` } }));
const pad_state = { px: -1, py: -1, pu: -1, pv: -1, pdx: 0, pdy: 0, pp: false, d: 0, w: 0, log: "" };
const pad_events = {
 press: [set("px", expr("pointer.x")), set("py", expr("pointer.y")), set("pp", expr("pointer.pressed")), set("w", expr("w")), set("log", expr("concat(screen.log, 'P')"))],
 drag: [set("pu", expr("pointer.u")), set("pv", expr("pointer.v")), set("pdx", expr("pointer.dx")), set("pdy", expr("pointer.dy")), set("log", expr("concat(screen.log, 'D')"))],
 release: [set("pp", expr("pointer.pressed")), set("log", expr("concat(screen.log, 'R')"))],
 adjust: [set("d", expr("delta")), set("log", expr("concat(screen.log, 'A')"))],
 activate: [set("log", expr("concat(screen.log, 'T')"))],
};
const pad = (extra: Record<string, JsonValue> = {}, kind = "canvas", events: Record<string, JsonValue> = pad_events): Record<string, JsonValue> => ({ id: "pad", kind, layout: { width: 100, height: 50 }, draw: [{ kind: "rect", x: 0, y: 0, width: "=w", height: "=h", color: "accent" }], events, ...extra });
const down = (x: number, y: number) => ({ kind: "pointer_down", source: "pointer", timestamp: 0, repeat: false, id: 1, x, y });

const all_draw: JsonValue[] = [
 { kind: "rect", x: 2, y: 2, width: 20, height: 10, color: "#ff0000" },
 { kind: "rect", x: 24, y: 2, width: 20, height: 10, fill: "accent", stroke: "foreground", stroke_width: 2 },
 { kind: "rounded_rect", x: 46, y: 2, width: 20, height: 10, radius: 3, color: "success" },
 { kind: "line", points: [{ x: 2, y: 16 }, { x: 40, y: 20 }], width: 2, color: "#00ff00", cap: "round" },
 { kind: "polyline", points: [{ x: 2, y: 24 }, { x: 10, y: 30 }, { x: 18, y: 24 }], width: 1.5, color: "warning", dash: [3, 2] },
 { kind: "polygon", points: [{ x: 50, y: 16 }, { x: 70, y: 16 }, { x: 60, y: 30 }], color: "#336699" },
 { kind: "triangle", points: [{ x: 72, y: 16 }, { x: 90, y: 16 }, { x: 81, y: 30 }], fill: "error" },
 { kind: "circle", x: 12, y: 44, radius: 8, color: "#abcdef" },
 { kind: "circle", x: 34, y: 44, radius: 8, stroke: "#ffffff", stroke_width: 3 },
 { kind: "ellipse", x: 58, y: 44, rx: 10, ry: 5, color: "#fedcba", opacity: 0.5 },
 { kind: "arc", x: 82, y: 44, radius: 9, start_angle: 0, end_angle: 270, color: "#ff8800" },
 { kind: "ring", x: 12, y: 70, radius: 9, thickness: 3, start_angle: 90, end_angle: 360, color: "accent" },
 { kind: "ring", x: 34, y: 70, radius: 9, thickness: 2, color: "#00ffff" },
 { kind: "path", d: "M50 62 L70 62 L60 78 Z", fill: "#778899" },
 { kind: "path", d: "M74 62 Q84 56 94 62 T94 78 C90 80 80 80 76 76", stroke: "#ffffff", stroke_width: 1 },
 { kind: "text", x: 2, y: 90, text: "Hello", text_role: "caption", color: "foreground", anchor: "start", baseline: "alphabetic" },
 { kind: "text", x: 50, y: 90, text: "Mid", anchor: "middle", baseline: "middle", color: "#ffffff" },
 { kind: "image", x: 70, y: 84, width: 16, height: 16, asset: "assets/dot.png", opacity: 0.75 },
 { kind: "gradient_rect", x: 2, y: 100, width: 40, height: 8, from: "#000000", to: "#ffffff", direction: "horizontal" },
 { kind: "gradient_rect", x: 46, y: 100, width: 8, height: 20, from: "accent", to: "error", direction: "vertical" },
];

/** Controls and indicators (controls-and-indicators-v0.1) helpers. */
const key_grid = (rows: string[][]): JsonValue[] => rows.map((row, r) => ({ id: `row${r}`, kind: "container", layout: { direction: "row", gap: 6, height: 40 }, children: row.map(id => ({ id, kind: "button", text: id.toUpperCase(), style: { foreground: "#112233" }, layout: { grow: 1 } })) }));
const menu_buttons = (): JsonValue[] => ["a", "b", "c", "d"].map(id => ({ id, kind: "button", text: id.toUpperCase(), style: { foreground: "#112233" }, layout: { height: 30 } }));
const move = (direction: string): Record<string, JsonValue> => ({ kind: "focus_move", source: "button", timestamp: 0, repeat: false, direction });
const rotate = (kind: "focus_next" | "focus_previous"): Record<string, JsonValue> => ({ kind, source: "encoder", timestamp: 0, repeat: false });
const scroll = (node_id: string, dx: number, dy: number): Record<string, JsonValue> => ({ kind: "scroll", source: "pointer", timestamp: 0, repeat: false, node_id, dx, dy });
const pointer_at = (kind: string, x: number, y: number): Record<string, JsonValue> => ({ kind, source: "pointer", timestamp: 0, repeat: false, id: 1, x, y });

export const CASES: readonly ParityCase[] = [
 {name:"configured-entry-list",description:"Bound entries share key selection and validated invocation",screen:screen("configured_entries",[
  {id:"entries",kind:"configurable_entry_list",bindings:{source:"session.entries"},height:120},
 ],{initial_focus:"entries",session_defaults:{entries:[{key:"first",text:"First shortcut",value:{kind:"none"}},{key:"second",text:"Second shortcut",value:{kind:"none"}}]}}),steps:[
  {label:"select_second",events:[{kind:"adjust",delta:1,source:"button",timestamp:0,repeat:false}]},
  {label:"invoke_selected",events:[{kind:"activate",source:"button",timestamp:1,repeat:false}]},
 ]},
 {name:"configured-entry-duplicates",description:"Duplicate keys disable the list and clear stale choices",screen:screen("duplicate_entries",[
  {id:"entries",kind:"list",layout:{width:200,height:100},items:[{key:"stale",text:"Stale"}],bindings:{items:"session.entries",enabled:"true"}},
 ],{session_defaults:{entries:[{key:"same",text:"First"},{key:"same",text:"Second"}]}})},
 ...WRAP_CASES,
 // Seed components: every registry kind expands to the same primitive tree.
 { name: "seed-label", description: "label component roles, tones, bound text and icon", screen: screen("seed_label", [
   { id: "l1", kind: "label", text: "Plain body" },
   { id: "l2", kind: "label", text: "Title", role: "title", tone: "accent" },
   { id: "l3", kind: "label", text: "Caption", role: "caption", tone: "muted" },
   { id: "l4", kind: "label", bindings: { text: "screen.name" } },
   { id: "l5", kind: "label", text: "Warn", tone: "warning", icon: "icons/flame.png" },
   { id: "l6", kind: "label", text: "Err", role: "metric", tone: "error", a11y: { label: "Error metric" } },
  ], { state_defaults: { name: "Bound text" } }) },
 { name: "seed-badge", description: "badge tones, dot variant and bound value", screen: screen("seed_badge", [
   { id: "b1", kind: "badge", value: "3" },
   { id: "b2", kind: "badge", value: "ERR", tone: "error" },
   { id: "b3", kind: "badge", value: "OK", tone: "success" },
   { id: "b4", kind: "badge", dot: true, tone: "warning" },
   { id: "b5", kind: "badge", bindings: { value: "screen.count" }, tone: "neutral" },
  ], { state_defaults: { count: "12" } }) },
 { name: "seed-card", description: "card with title, subtitle, icon, children and action slot", screen: screen("seed_card", [
   { id: "c1", kind: "card", title: "Heater", subtitle: "Bed", padding: "large", icon: "icons/flame.png", children: [{ id: "t1", kind: "text", text: "190" }, { id: "t2", kind: "text", text: "200" }], actions: [{ id: "go", kind: "button", text: "Go" }] },
   { id: "c2", kind: "card", title: "Small", padding: "small" },
   { id: "c3", kind: "card", title: "Bound", bindings: { subtitle: "screen.sub" } },
  ], { state_defaults: { sub: "dynamic" } }) },
 { name: "seed-chip", description: "chip tones, closable state and close event expansion", screen: screen("seed_chip", [
   { id: "k1", kind: "chip", text: "PLA" },
   { id: "k2", kind: "chip", text: "Hot", tone: "error", icon: "icons/flame.png" },
   { id: "k3", kind: "chip", text: "Closable", tone: "accent", closable: true, events: { close: [set("closed", true)] } },
   { id: "flag", kind: "value", bindings: { value: "screen.closed" } },
  ], { state_defaults: { closed: false } }), steps: [{ label: "tap close", tap: "k3.close" }] },
 { name: "seed-divider", description: "horizontal, vertical and labelled dividers", screen: screen("seed_divider", [
   { id: "d1", kind: "divider" },
   { id: "d2", kind: "divider", label: "Section" },
   { id: "row", kind: "container", layout: { direction: "row", height: 40 }, children: [{ id: "a", kind: "text", text: "A" }, { id: "d3", kind: "divider", orientation: "vertical" }, { id: "b", kind: "text", text: "B" }] },
  ]) },
 { name: "seed-progress_circular", description: "circular progress with range, label and tones", screen: screen("seed_progress", [
   { id: "p0", kind: "progress_circular", a11y: { label: "Progress" }, value: 0 },
   { id: "p1", kind: "progress_circular", a11y: { label: "Progress" }, value: 50, tone: "success", label: "50%" },
   { id: "p2", kind: "progress_circular", a11y: { label: "Progress" }, value: 100, tone: "error", show_label: false },
   { id: "p3", kind: "progress_circular", a11y: { label: "Progress" }, bindings: { value: "screen.pct" }, min: 0, max: 200, tone: "warning" },
  ], { state_defaults: { pct: 150 } }) },
 { name: "seed-all-round", description: "all seed components on a round viewport", viewport: round, screen: screen("seed_round", [
   { id: "l", kind: "label", text: "Round" }, { id: "b", kind: "badge", value: "1" }, { id: "k", kind: "chip", text: "Chip" }, { id: "p", kind: "progress_circular", a11y: { label: "Progress" }, value: 33 }, { id: "d", kind: "divider" },
  ]) },
 // Draw vocabulary and evaluation.
 { name: "draw-vocabulary", description: "every static draw primitive kind on a canvas", screen: screen("draw_all", [{ id: "cv", kind: "canvas", layout: { width: 120, height: 124 }, draw: all_draw }]) },
 { name: "draw-expressions", description: "expressions with node box identifiers, repeat, group transforms, if and theme color functions", screen: screen("draw_expr", [{ id: "cv", kind: "canvas", layout: { width: 160, height: 80 }, draw: [
   { kind: "rect", x: 0, y: 0, width: "=w / 2", height: "=h", color: "=mix_color('#000000', '#ffffff', 0.25)" },
   { kind: "rect", x: "=w / 2", y: 0, width: "=w / 2", height: "=h / 2", color: "=alpha('#ff0000', 0.5)" },
   { kind: "repeat", var: "i", count: 5, items: [{ kind: "rect", x: "=i * 12 + 2", y: "=h - 4 - i * 6", width: 8, height: "=4 + i * 6", color: "=token('accent')" }] },
   { kind: "group", transform: { translate: [80, 40], rotate: 45, scale: 1.5 }, draw: [{ kind: "rect", x: -5, y: -5, width: 10, height: 10, color: "#ffffff", opacity: 0.8 }] },
   { kind: "rect", if: "=screen.n > 5", x: 0, y: 0, width: 4, height: 4, color: "#ffffff" },
   { kind: "rect", if: "=screen.n > 1", x: 0, y: 0, width: 4, height: 4, color: "#ff00ff" },
   { kind: "text", x: "=w / 2", y: 12, text: "=concat('n=', screen.n, ' w=', w)", anchor: "middle", color: "foreground" },
   { kind: "arc", x: 140, y: 60, radius: 10, start_angle: 0, end_angle: "=screen.n * 90", color: "#00ff00" },
  ]}], { state_defaults: { n: 3 } }) },
 { name: "draw-diagnostics", description: "unknown expressions omit primitives and report diagnostics; repeat is bounded", screen: screen("draw_diag", [{ id: "cv", kind: "canvas", layout: { width: 60, height: 40 }, draw: [
   { kind: "rect", x: 0, y: 0, width: "=screen.missing", height: 5, color: "#ffffff" },
   { kind: "rect", x: 1, y: 1, width: 2, height: 2, color: "#ffffff" },
   { kind: "rect", x: 0, y: 0, width: "=sqrt(-1)", height: 5, color: "#00ff00" },
   { kind: "repeat", var: "i", count: "=screen.big", items: [{ kind: "rect", x: 0, y: 0, width: 1, height: 1, color: "#ffffff" }] },
  ]}], { state_defaults: { big: 100000 } }) },
 { name: "draw-view-box", description: "canvas view box with meet, slice and stretch fit", screen: screen("draw_fit", [
   { id: "meet", kind: "canvas", layout: { width: 100, height: 50 }, view_box: [0, 0, 10, 10], fit: "meet", draw: [{ kind: "rect", x: 0, y: 0, width: 10, height: 10, color: "#ffffff" }] },
   { id: "slice", kind: "canvas", layout: { width: 100, height: 50 }, view_box: [0, 0, 10, 10], fit: "slice", draw: [{ kind: "rect", x: 0, y: 0, width: 10, height: 10, color: "#ffffff" }] },
   { id: "stretch", kind: "canvas", layout: { width: 100, height: 50 }, view_box: [0, 0, 10, 10], fit: "stretch", draw: [{ kind: "circle", x: 5, y: 5, radius: 4, color: "#ffffff" }] },
  ]) },
 { name: "draw-part-colors", description: "canvas draw colors resolved from a library component part", screen: screen("draw_parts", [
   { id: "k", kind: "chip", text: "Tone", tone: "success" },
   { id: "p", kind: "progress_circular", a11y: { label: "Progress" }, value: 40, tone: "warning" },
  ]) },
 // Svg.
 { name: "svg-icon", description: "svg markup converted to draw items with view box and transforms", screen: screen("svg_icon", [
   { id: "s1", kind: "svg", layout: { width: 48, height: 48 }, markup: '<svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="10" fill="none" stroke="#ff0000" stroke-width="2"/><path d="M4 4 L20 20" stroke="#00ff00"/><rect x="1" y="1" width="5" height="5" fill="#0000ff"/></svg>' },
   { id: "s2", kind: "svg", layout: { width: 60, height: 30 }, markup: '<svg viewBox="0 0 20 10" preserveAspectRatio="xMidYMid slice"><g transform="translate(2 1) scale(0.5)" fill="#ff8800" opacity="0.5"><ellipse cx="10" cy="5" rx="8" ry="4"/><polyline points="0,0 5,5 10,0" stroke="#ffffff" fill="none"/></g><polygon points="12,1 18,1 15,8" fill="#112233"/><text x="1" y="9" text-anchor="start">Hi</text></svg>' },
   { id: "s3", kind: "svg", markup: '<svg viewBox="0 0 8 8"><rect x="0" y="0" width="8" height="8" fill="currentColor" stroke="token:accent"/></svg>' },
  ]) },
 { name: "svg-interactive", description: "svg with events is focusable and delivers pointer events", screen: screen("svg_events", [
   { id: "pad", kind: "svg", layout: { width: 100, height: 50 }, markup: '<svg viewBox="0 0 10 5"><rect x="0" y="0" width="10" height="5" fill="#336699"/></svg>', events: pad_events },
   ...readouts,
  ], { initial_focus: "pad", state_defaults: pad_state }), steps: [
   { label: "press", local: "pad", phase: "down", x: 30, y: 20 }, { label: "drag", local: "pad", phase: "move", x: 60, y: 30 }, { label: "release", local: "pad", phase: "up", x: 60, y: 30 },
  ] },
 // Layout additions.
 { name: "layout-absolute", description: "absolute children leave the flow, snap, stretch between insets and paint by z", screen: screen("abs", [
   { id: "a", kind: "container", layout: { height: 20 } },
   { id: "float", kind: "container", layout: { position: "absolute", top: 5, left: 7, width: 30, height: 30 } },
   { id: "corner", kind: "container", layout: { position: "absolute", right: 10, bottom: 4, width: 20, height: 12 } },
   { id: "band", kind: "container", layout: { position: "absolute", left: 10, right: 30, top: 0, height: 8 } },
   { id: "pct", kind: "container", layout: { position: "absolute", left: { percent: 25 }, top: { percent: 10 }, width: 10, height: 10 } },
   { id: "odd", kind: "container", layout: { position: "absolute", left: 0.001, top: 0.3333, width: 10, height: 10 } },
   { id: "low", kind: "container", layout: { position: "absolute", left: 0, top: 100, width: 10, height: 10, z: 5 } },
   { id: "high", kind: "container", layout: { position: "absolute", left: 0, top: 100, width: 10, height: 10, z: 9 } },
   { id: "zero", kind: "container", layout: { position: "absolute", left: 0, top: 100, width: 10, height: 10 } },
   { id: "b", kind: "container", layout: { height: 20 } },
   { id: "wrap", kind: "container", layout: { direction: "column", align: "start" }, children: [{ id: "fixed", kind: "container", layout: { height: 10, width: 20 } }, { id: "far", kind: "container", layout: { position: "absolute", top: 100, left: 100, width: 80, height: 80 } }] },
  ]) },
 { name: "layout-overlay", description: "overlay nodes lift to the safe area, ignore clipping parents and paint last by z", viewport: { ...wide, safe_insets: { top: 8, right: 4, bottom: 6, left: 6 } }, screen: screen("overlay", [
   { id: "col", kind: "container", layout: { direction: "column", width: 50, height: 50, overflow: "scroll" }, children: [
     { id: "popup", kind: "container", layout: { overlay: true, position: "absolute", left: 0, top: 0, width: 40, height: 40, z: 2 }, children: [{ id: "inner", kind: "text", text: "Pop" }] },
     { id: "toast", kind: "container", layout: { overlay: true, position: "absolute", right: 0, bottom: 0, width: 60, height: 20, z: 1 } },
     { id: "under", kind: "text", text: "under" },
   ] },
   { id: "after", kind: "container", layout: { height: 10 } },
  ]) },
 { name: "layout-flow", description: "flex flow, wrap, grow and shrink with absolute siblings", screen: screen("flow", [
   { id: "row", kind: "container", layout: { direction: "row", gap: 3, height: 30, justify: "space_between" }, children: [{ id: "x1", kind: "container", layout: { width: 40, grow: 1 } }, { id: "x2", kind: "container", layout: { width: 40 } }, { id: "x3", kind: "container", layout: { position: "absolute", left: 1, top: 1, width: 4, height: 4 } }, { id: "x4", kind: "container", layout: { width: 40, shrink: 2 } }] },
   { id: "wrap", kind: "container", layout: { direction: "row", wrap: true, gap: 2, width: 100 }, children: [{ id: "w1", kind: "container", layout: { width: 60, height: 10 } }, { id: "w2", kind: "container", layout: { width: 60, height: 12 } }, { id: "w3", kind: "container", layout: { width: 30, height: 8 } }] },
   { id: "scroller", kind: "container", layout: { direction: "column", height: 30, overflow: "scroll" }, children: [{ id: "s1", kind: "container", layout: { height: 25 } }, { id: "s2", kind: "container", layout: { height: 25 } }, { id: "pin", kind: "container", layout: { position: "absolute", right: 0, top: 0, width: 6, height: 6 } }] },
  ]) },
 { name: "layout-square-480", description: "480x480 square panel (Waveshare C6 AMOLED): flow, wrap, grow, scroll and an absolute corner node on a non-round viewport", viewport: { width: 480, height: 480, scale: 1, shape: "rect", density: 1, orientation: "portrait", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } }, screen: screen("square", [
   { id: "row", kind: "container", layout: { direction: "row", gap: 4, height: 48, justify: "space_between" }, children: [{ id: "q1", kind: "container", layout: { width: 90, grow: 1 } }, { id: "q2", kind: "container", layout: { width: 90 } }, { id: "q3", kind: "container", layout: { width: 90, grow: 2 } }] },
   { id: "wrap", kind: "container", layout: { direction: "row", wrap: true, gap: 6, width: 300 }, children: [{ id: "w1", kind: "container", layout: { width: 140, height: 20 } }, { id: "w2", kind: "container", layout: { width: 140, height: 24 } }, { id: "w3", kind: "container", layout: { width: 140, height: 22 } }] },
   { id: "scroller", kind: "container", layout: { direction: "column", height: 60, overflow: "scroll" }, children: [{ id: "s1", kind: "container", layout: { height: 40 } }, { id: "s2", kind: "container", layout: { height: 40 } }, { id: "s3", kind: "container", layout: { height: 40 } }] },
  ]) },
 // Canvas events.
 { name: "canvas-events", description: "press, drag, release, adjust and tap activation of a canvas with pointer expressions", screen: screen("pad", [pad(), ...readouts], { initial_focus: "pad", state_defaults: pad_state }), steps: [
   { label: "press", local: "pad", phase: "down", x: 10, y: 10 },
   { label: "drag small", local: "pad", phase: "move", x: 14, y: 12 },
   { label: "drag outside", local: "pad", phase: "move", x: 160, y: 80 },
   { label: "release outside", local: "pad", phase: "up", x: 160, y: 80 },
   { label: "tap activates", tap: "pad" },
   { label: "adjust", events: [{ kind: "adjust", source: "encoder", timestamp: 0, repeat: false, delta: 3 }] },
   { label: "cancel press", local: "pad", phase: "down", x: 20, y: 20 },
   { label: "cancel", local: "pad", phase: "cancel", x: 20, y: 20 },
  ] },
 { name: "canvas-drag-suppresses-tap", description: "movement beyond the drag threshold suppresses the tap activation", screen: screen("pad2", [pad(), ...readouts], { initial_focus: "pad", state_defaults: pad_state }), steps: [
   { label: "press", local: "pad", phase: "down", x: 10, y: 10 }, { label: "far move", local: "pad", phase: "move", x: 40, y: 10 }, { label: "release", local: "pad", phase: "up", x: 40, y: 10 },
  ] },
 { name: "canvas-machine-expressions", description: "machine intent fields and set_state values evaluated at event time, unknown values skip with a diagnostic", screen: screen("jog", [
   pad({}, "canvas", {
    adjust: [{ kind: "machine_request", intent: { kind: "jog", axis: "x", delta: expr("delta * 0.5"), feed_rate: 1000 } }, set("d", expr("delta"))],
    press: [set("w", expr("pointer.nope")), set("px", expr("pointer.x"))],
    drag: [{ kind: "machine_request", intent: { kind: "jog", axis: "y", delta: expr("pointer.dy"), feed_rate: expr("0 * pointer.dx") } }],
   }), ...readouts,
  ], { initial_focus: "pad", state_defaults: pad_state }), steps: [
   { label: "adjust", events: [{ kind: "adjust", source: "encoder", timestamp: 0, repeat: false, delta: 4 }] },
   { label: "press with unknown expression", local: "pad", phase: "down", x: 8, y: 8 },
   { label: "drag with invalid feed rate", local: "pad", phase: "move", x: 12, y: 20 },
  ] },
 // Theme resolution.
 { name: "theme-components", description: "theme component overrides, variants and ramps layered over the base theme", theme_layers: [
   { schema_version: "0.1", id: "layer_one", colors: { background: "#101010", surface: "#202020", foreground: "#f0f0f0", accent: "#3060ff", error: "#ff3030", disabled: "#808080", success: "#00aa00" }, text: { body: { size: 12, weight: 400, line_height: 1.2 } }, spacing: {}, radii: { pill: 9 }, borders: {}, focus: { color: "#ffffff", width: 2 }, states: { disabled_opacity: 0.4, busy_label: "Busy", error_label: "Error" }, sound: { enabled: false, volume: 0.5 },
     components: { chip: { root: { background: "surface", radius: "pill", variants: { outlined: { border_color: "accent", border_width: 2 } } }, label: { foreground: "success" } }, badge: { root: { opacity: 0.9 } } }, ramps: { heat: ["#0000ff", "#ff0000"], cool: ["#ffffff", "#0000ff", "#000000"] } },
   { schema_version: "0.1", id: "layer_two", colors: { background: "#101010", surface: "#202020", foreground: "#f0f0f0", accent: "#3060ff", error: "#ff3030", disabled: "#808080" }, text: { body: { size: 12, weight: 400, line_height: 1.2 } }, spacing: {}, radii: {}, borders: {}, focus: { color: "#ffffff", width: 2 }, states: { disabled_opacity: 0.4, busy_label: "Busy", error_label: "Error" }, sound: { enabled: false, volume: 0.5 },
     components: { chip: { root: { foreground: "accent", variants: { outlined: { radius: 2 } } } } }, ramps: { heat: ["#0000ff", "#00ff00", "#ff0000"] } },
  ], screen: screen("theme_comp", [
   { id: "k1", kind: "chip", text: "Plain" },
   { id: "k2", kind: "chip", text: "Outlined", variant: "outlined" },
   { id: "bd", kind: "badge", value: "7" },
   { id: "cv", kind: "canvas", layout: { width: 80, height: 20 }, draw: [{ kind: "rect", x: 0, y: 0, width: 80, height: 20, color: "=ramp('heat', 0.5)" }, { kind: "rect", x: 0, y: 0, width: 10, height: 10, color: "=token('success')" }] },
  ]) },
 { name: "theme-dark-library", description: "library components on the cyberpunk dark theme", theme: "themes/cyberpunk-dark.yaml", screen: screen("theme_dark", [
   { id: "l", kind: "label", text: "Dark", tone: "accent" }, { id: "k", kind: "chip", text: "Chip", tone: "error", closable: true }, { id: "p", kind: "progress_circular", a11y: { label: "Progress" }, value: 75 }, { id: "c", kind: "card", title: "Card", children: [{ id: "t", kind: "text", text: "Body" }] },
  ]) },

 // Controls and indicators (controls-and-indicators-v0.1): key hints per scheme, scroll-more indicators and the blip clock.
 { name: "controls-cross", description: "cross scheme: four-direction hints around the focused grid cell, focus_move routing, repeat gate and live scheme switches", controls: "cross", screen: screen("controls_cross", key_grid([["a", "b", "c"], ["d", "e", "f"], ["g", "h", "i"]]), { initial_focus: "e" }), steps: [
   { label: "right", events: [move("right")] },
   { label: "down", events: [move("down")] },
   { label: "left", events: [move("left")] },
   { label: "up to the middle", events: [move("up")] },
   { label: "up to the top row", events: [move("up")] },
   { label: "up with no node above keeps focus", events: [move("up")] },
   { label: "early repeat of the same direction is gated", events: [move("down"), { ...move("down"), repeat: true }] },
   { label: "early repeat of another direction is gated", events: [{ ...move("left"), repeat: true }] },
   { label: "switch to encoder", controls: "encoder" },
   { label: "switch to none", controls: "none" },
   { label: "switch back to cross", controls: "cross" },
  ] },
 { name: "controls-cross-unfocused", description: "cross scheme without focus: down and right target the first node, up and left the last; disabled controls are never targets", controls: "cross", screen: screen("controls_unfocused", [
   { id: "a", kind: "button", text: "A", style: { foreground: "#112233" }, layout: { height: 30 } },
   { id: "off", kind: "button", text: "Off", style: { foreground: "#112233" }, enabled_when: "screen.on", layout: { height: 30 } },
   { id: "c", kind: "button", text: "C", style: { foreground: "#112233" }, layout: { height: 30 } },
  ], { state_defaults: { on: false } }), steps: [
   { label: "down from nothing", events: [move("down")] },
   { label: "up from the first node", events: [move("up")] },
  ] },
 { name: "controls-encoder", description: "encoder scheme: clockwise and counterclockwise hints, wrapping focus_next and focus_previous", controls: "encoder", screen: screen("controls_encoder", menu_buttons(), { initial_focus: "b" }), steps: [
   { label: "next", events: [rotate("focus_next")] },
   { label: "next", events: [rotate("focus_next")] },
   { label: "wrap to the first", events: [rotate("focus_next")] },
   { label: "previous wraps to the last", events: [rotate("focus_previous")] },
   { label: "switch to two_button", controls: "two_button" },
  ] },
 { name: "controls-two_button", description: "two-button scheme: a next hint on the following node, focus_next from buttons", controls: "two_button", screen: screen("controls_two_button", menu_buttons(), { initial_focus: "b" }), steps: [
   { label: "next", events: [{ ...rotate("focus_next"), source: "button" }] },
   { label: "next", events: [{ ...rotate("focus_next"), source: "button" }] },
   { label: "wrap", events: [{ ...rotate("focus_next"), source: "button" }] },
   { label: "switch to cross", controls: "cross" },
   { label: "down", events: [move("down")] },
  ] },
 { name: "controls-scroll-container", description: "scroll containers show indicators on hidden sides; the pill blips at phases 0, 125, 250 and 375 ms of the 500 ms period; scrolling and clamping update the sides", screen: screen("controls_scroll", [
   { id: "sc", kind: "container", style: { foreground: "#112233" }, layout: { direction: "column", height: 60, overflow: "scroll" }, children: [1, 2, 3, 4, 5].map(i => ({ id: `v${i}`, kind: "button", text: `V${i}`, style: { foreground: "#112233" }, layout: { height: 30 } })) },
   { id: "sr", kind: "container", style: { foreground: "#112233" }, layout: { direction: "row", height: 40, overflow: "scroll" }, children: [1, 2, 3, 4, 5, 6].map(i => ({ id: `h${i}`, kind: "button", text: `H${i}`, style: { foreground: "#112233" }, layout: { width: 80 } })) },
  ]), steps: [
   { label: "phase 0 ms", tick: 500 },
   { label: "phase 125 ms", tick: 625 },
   { label: "phase 250 ms", tick: 750 },
   { label: "phase 375 ms", tick: 875 },
   { label: "tick inside the frame interval is skipped", tick: 900 },
   { label: "scroll the column to the middle", events: [scroll("sc", 0, 40)] },
   { label: "scroll the column past the end", events: [scroll("sc", 0, 500)] },
   { label: "scroll the row to the middle", events: [scroll("sr", 100, 0)] },
   { label: "scroll the row past the end", events: [scroll("sr", 1000, 0)] },
   { label: "scroll the column back to the start", events: [scroll("sc", 0, -500)] },
   { label: "blip after scrolling", tick: 1125 },
  ] },
 { name: "controls-scroll-list", description: "a windowed list marks hidden items above and below; selection moves the window; an encoder hint is drawn on the button below", controls: "encoder", screen: screen("controls_list", [
   { id: "list", kind: "list", style: { foreground: "#112233" }, items: Array.from({ length: 10 }, (_, i) => ({ key: `k${i}`, text: `Item ${i}` })), window_size: 4, window_start: 3, selected_key: "k4", layout: { height: 80 } },
   { id: "after", kind: "button", text: "After", style: { foreground: "#112233" }, layout: { height: 30 } },
  ], { initial_focus: "list" }), steps: [
   { label: "phase 0 ms", tick: 500 },
   { label: "phase 125 ms", tick: 625 },
   { label: "phase 250 ms", tick: 750 },
   { label: "phase 375 ms", tick: 875 },
   { label: "select the next item", events: [{ kind: "adjust", source: "encoder", timestamp: 0, repeat: false, delta: 1 }] },
   { label: "select down to the window end", events: [{ kind: "adjust", source: "encoder", timestamp: 0, repeat: false, delta: 1 }, { kind: "adjust", source: "encoder", timestamp: 0, repeat: false, delta: 1 }] },
   { label: "select the last item", events: [{ kind: "adjust", source: "encoder", timestamp: 0, repeat: false, delta: 1 }, { kind: "adjust", source: "encoder", timestamp: 0, repeat: false, delta: 1 }] },
   { label: "focus the button", events: [rotate("focus_next")] },
  ] },
 { name: "controls-round-chord", description: "round viewport with chord layout: pointer region is the full circle, indicators clip to the chord rows, hints follow the scheme", controls: "cross", viewport: round, screen: screen("controls_round", [
   { id: "r1", kind: "button", text: "One", style: { foreground: "#112233" }, layout: { height: 36 } },
   { id: "r2", kind: "button", text: "Two", style: { foreground: "#112233" }, layout: { height: 36 }, events: { activate: [set("hit", "two")] } },
   { id: "r3", kind: "button", text: "Three", style: { foreground: "#112233" }, layout: { height: 36 } },
   { id: "sc", kind: "container", style: { foreground: "#112233" }, layout: { direction: "column", height: 40, overflow: "scroll" }, children: [1, 2, 3].map(i => ({ id: `q${i}`, kind: "text", text: `Q${i}`, layout: { height: 30 } })) },
  ], { initial_focus: "r2", state_defaults: { hit: "none" } }), steps: [
   { label: "tick", tick: 600 },
   { label: "tap inside the circle but outside the safe square", events: [pointer_at("pointer_down", 220, 120), pointer_at("pointer_up", 220, 120)] },
   { label: "tap the circle corner", events: [pointer_at("pointer_down", 12, 12), pointer_at("pointer_up", 12, 12)] },
   { label: "focus moves down", events: [move("down")] },
  ] },
 { name: "slot-defaults", description: "Slot defaults fill unset child fields per kind with a * fallback; author values (layout.shrink 2) win and layout merges key-wise.", screen: screen("sd1", [
   { id: "sdcard", kind: "card", title: "Defaults", actions: [{ id: "sd_a", kind: "button", text: "Cancel" }, { id: "sd_b", kind: "button", text: "Save", layout: { shrink: 2 } }, { id: "sd_c", kind: "icon_button", icon: "icons/flame.png", label: "Heat" }] },
   { id: "sdbar", kind: "toolbar", a11y: { label: "Tools" }, children: [{ id: "sd_t", kind: "text", text: "Step" }, { id: "sd_ib", kind: "icon_button", icon: "icons/flame.png", label: "Heat" }, { id: "sd_btn", kind: "button", text: "10" }] },
  ]) },
];

/** Invalid library usages: decoding must fail with the same code, message and content pointer in both cores. */
export interface ErrorCase { readonly name: string; readonly screen: Readonly<Record<string, JsonValue>> }
const many = (count: number): JsonValue[] => Array.from({ length: count }, (_, index) => ({ id: `m${index}`, kind: "text", text: "x" }));
export const ERROR_CASES: readonly ErrorCase[] = [
 { name: "unknown-kind", screen: screen("e1", [{ id: "g", kind: "gizmo" }]) },
 { name: "unknown-prop", screen: screen("e2", [{ id: "c", kind: "chip", text: "x", bogus: 1 }]) },
 { name: "missing-required", screen: screen("e3", [{ id: "c", kind: "chip" }]) },
 { name: "wrong-type", screen: screen("e4", [{ id: "c", kind: "chip", text: 5 }]) },
 { name: "enum-outside", screen: screen("e5", [{ id: "c", kind: "chip", text: "x", tone: "purple" }]) },
 { name: "bound-not-bindable", screen: screen("e6", [{ id: "c", kind: "chip", text: "x", bindings: { tone: "screen.x" } }]) },
 { name: "set-and-bound", screen: screen("e7", [{ id: "c", kind: "label", text: "x", bindings: { text: "screen.x" } }]) },
 { name: "text-too-long", screen: screen("e8", [{ id: "c", kind: "badge", value: "123456789" }]) },
 { name: "duplicate-id", screen: screen("e9", [{ id: "c", kind: "chip", text: "x" }, { id: "c.label", kind: "text", text: "y" }]) },
 { name: "authored-component", screen: screen("e10", [{ id: "c", kind: "container", component: { kind: "chip", part: "root", parts: {} } }]) },
 { name: "slot-overflow", screen: screen("e11", [{ id: "c", kind: "card", title: "t", children: many(33) }]) },
 { name: "nested-pointer", screen: screen("e12", [{ id: "wrap", kind: "container", children: [{ id: "c", kind: "label", text: "ok" }, { id: "d", kind: "label" }] }]) },
 { name: "bad-draw-expression", screen: screen("e13", [{ id: "cv", kind: "canvas", draw: [{ kind: "rect", x: "=1 +", y: 0, width: 1, height: 1 }] }]) },
 { name: "bad-svg", screen: screen("e14", [{ id: "s", kind: "svg", markup: '<svg viewBox="0 0 1 1"><script>x</script></svg>' }]) },
 { name: "inset-without-absolute", screen: screen("e15", [{ id: "b", kind: "container", layout: { top: 1 } }]) },
];
