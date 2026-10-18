# Component library design (2026-10-14)

Goal: a proper, documented *component set* for the screen/panel YAML format: ~120 library components
(Vuetify/PrimeVue-class widgets plus CNC / 3D-printer / laser machine widgets), an `svg` component, an extended
`canvas`, per-component theme tokens, identical behavior in the browser runtime (`packages/core`, TypeScript)
and the ESP32 runtime (`native/core`, C++). Autonomous run: assumptions are recorded here instead of asked.

## 1. Architecture decision

Today 12 kinds are hand-listed in ~7 places across 3 languages. Adding 120 the same way fails. Instead:

* **Primitives** (kept, renderers draw them): `container text image icon button value progress toggle number_input text_input list canvas` + new `svg`.
  The canvas gains a richer draw vocabulary (section 3) and expression-valued fields (section 4).
* **Library components** (everything else): declared once in a **registry** `contracts/components/*.yaml`
  (props, variants, sizes, theme slots, events, a11y, doc text, expansion template). Both cores implement the
  *same small expander*; a library component is expanded at screen decode time into primitives
  (`container/text/icon/button/canvas/...`). Layout, input, rendering, firmware and browser then need **no per-component code**:
  "supported on ESP32 and web" follows from the two expanders plus the primitive renderers.
* A generator `contracts/components/build.ts` (Bun) validates the registry and emits:
  `contracts/components/registry.json` (canonical bundle), `packages/contracts/src/component_registry.ts`
  (typed, loaded by the TS core), `contracts/native/include/smoothie_control/component_registry.inc` (C++ raw-string
  bundle, lazily parsed per kind on ESP32), the `kind` enum section of `contracts/schema/screen.schema.json`
  (one generic library-component variant + per-kind prop schemas under `$defs/components`), and the docs reference
  pages `docs/ui-manual/pages/components/<kind>.md` (props/variants/events/theme tokens tables) plus the
  navigation entries and the component gallery.
* `kind:` stays the discriminator. All existing screens/demos validate unchanged.

## 2. Registry entry

```yaml
kind: slider                    # unique, snake_case, never one of the primitives
title: Slider
category: input                 # layout|display|input|navigation|feedback|data|machine
summary: One-line purpose.
description: |                  # authored prose (Markdown) used in the docs page
props:                          # every authored option; unknown props are rejected
  value:    {type: number, bindable: true, default: 0, doc: Current value.}
  min:      {type: number, default: 0}
  variant:  {type: enum, values: [filled, tonal, outlined, text], default: filled, doc: ...}
  items:    {type: list<item>, ...}          # lists of {key,text,icon,value}
  bind:     {type: state_key}                # screen./session. key written by the component
common: [id, layout, style, a11y, visible_when, enabled_when, bindings, events, extensions, variant, size, density, color]
sizes:  {small: ..., medium: ..., large: ...}   # numeric scale used by templates as {{size_px}}
parts:  [track, thumb, label]                    # theme slots (see §6)
events: [change, commit]                          # which component events are exposed
a11y:   {role: slider, label_required: true}
state:  {value: {scope: screen, key: "{{bind|auto}}", default: "{{value}}"}}   # injected into state_defaults
expand:                          # template, section 5
  - kind: canvas
    ...
```

Prop types: `number integer boolean string text enum color length state_key asset icon expression action actions
list<T> object`. `bindable: true` props may be supplied through the node's `bindings` map and stay live
(runtime). Non-bindable props (variant, size, orientation, counts that shape the tree) are decode-time constants.

## 3. Extended canvas / draw vocabulary (shared by `canvas`, `svg`, templates)

Existing: `rect rounded_rect line polyline circle arc text image`. Added:
`ellipse`, `polygon`, `path` (d string; M L H V C S Q T A Z, absolute+relative; flattened by the core to polylines
with bounded segment counts), `group` (nesting + `transform {translate:[x,y], rotate:deg, scale:s|[sx,sy]}`
+ `clip: {x,y,width,height}`), `repeat` (see §4), `triangle` (alias polygon with 3 points), `gradient_rect`
(`from`,`to`,`direction: horizontal|vertical`; linear 2-stop), `ring` (donut segment: `x y radius thickness start_angle end_angle`).
Common styling fields on every primitive: `fill` (color|none), `stroke` (color|none), `stroke_width`, `opacity` (0..1),
`dash` `[on,off]`, `cap: butt|round|square`, `join: miter|round|bevel`. Legacy `color`/`width` keep their meaning
(fill for solid shapes, stroke for lines). `text` gains `anchor: start|middle|end`, `baseline: top|middle|bottom|alphabetic`,
`size` (role-based only: `text_role` token; no free px size). `canvas` gains `view_box: [x,y,w,h]` and `fit: meet|slice|stretch`
(default none = 1 unit = 1 px). Angles are degrees, 0 = +x, clockwise (screen space).

Hard limits (added to `Limits`): max draw primitives per node 4096 (existing), `max_path_segments` 512,
`max_repeat_count` 512, `max_group_depth` 8, `max_expanded_nodes` per screen 512 (firmware may lower it).
ESP32 note: LVGL 9 has no filled-path rasterizer in our build; filled polygons/paths are decomposed by the core
(ear clipping; convex fast path) into `triangle` fills. Strokes use `lv_draw_line` with width; round caps approximated with discs.

### 3.1 `svg` component (primitive)
`kind: svg`, fields `markup` (inline SVG text, bounded 16 KiB), `fit`, `label`. The core parses a **basic subset**:
`svg(viewBox,width,height)`, `g(transform)`, `rect(rx,ry)`, `circle`, `ellipse`, `line`, `polyline`, `polygon`, `path`, `text`
(x,y,text-anchor, theme text role via `data-role`), attributes `fill stroke stroke-width opacity fill-opacity stroke-opacity
stroke-linecap stroke-linejoin stroke-dasharray transform(translate/scale/rotate/matrix)`, colors as `#rgb #rrggbb`, `none`, `currentColor`
(= node foreground) and theme tokens via `fill="token:accent"`. **Rejected with a diagnostic**: `image`, `use`, `defs`/`style`
CSS, filters, gradients (except `<linearGradient>` is *not* supported; use `gradient_rect`), masks, clipPath, scripts, foreignObject, external refs,
entities. Output is a canvas draw list in viewBox space with `view_box` + `fit`; no new renderer code.

## 4. Expressions in drawing and actions

The existing binding grammar is extended (same Pratt parser, both cores): ternary `a ? b : c`; calls to a fixed
function table `min max clamp abs floor ceil round trunc sqrt pow sin cos tan atan2 pi mix map sign mod len at fmt concat
color alpha mix_color ramp token lerp_angle`; identifiers `w h i j k n` (node box width/height; repeat counters;
template locals); lookup roots `screen session machine capabilities theme pointer component`.
Numbers are IEEE doubles; trig in degrees; results snapped to 1/64 px like layout. Unknown inputs propagate as `unknown`
(never as 0) and the drawing is replaced by the component's `unknown` representation (hatch/“--”).
Any numeric/color/string draw field may be an expression written as a string beginning with `=` (e.g. `x: "=w/2"`, `color: "=ramp('heat',v)"`).
`repeat: {var: i, count: <expr>, items: [...]}` and `if: <expr>` (on any draw item) are allowed; both are bounded.
Action `set_state.value` and numeric intent fields accept `{expr: "..."}` evaluated at event time with
`pointer.{x,y,u,v,dx,dy,pressed}` (u,v = 0..1 inside the node box), `delta` (adjust events) and normal lookups.
Canvas gains events `press drag release adjust activate`. `set_state` writes still follow existing state rules.

## 5. Template expansion

Template nodes are ordinary primitive node definitions with `{{prop}}` interpolation.
* In plain fields: literal props are substituted; a *bound* prop (present in node `bindings`) is moved to the generated node's `bindings`
  (field name mapping declared by the registry: `text`, `value`, `visible`, `enabled`, `selected_key`).
* Inside `=` expressions: literal -> literal text; bound -> `(<binding expression>)` textual substitution, evaluated live.
* `for: {each: items, as: item}` (decode-time repeat over list props, index `{{item.index}}`), `if: "{{prop}} == 'x'"` (decode-time, non-bindable props only).
* Ids: generated node id = `<author id>.<part>[.<index>]`; author id is required (existing rule), generated ids are unique by construction.
* `state:` entries create `state_defaults` keys named `<id>.<name>` unless the author sets `bind`.
* `events:` exposed by the component map to generated nodes' event lists; author actions are inserted verbatim.
* Source locations of generated nodes map to the author's node (diagnostics point at the YAML the author wrote).
* Limits: expansion depth 4 (components may use other library components), `max_expanded_nodes`.

## 6. Theme integration

`theme.schema.json` gains optional `components: { <kind>: { <part>: { background, foreground, border_color, border_width, radius, text_role, opacity, size, ... }, variants: {...} } }`
plus global new color tokens (additive, all optional with derived defaults): `surface_variant outline on_accent success warning info
heat_cold heat_hot grid axis_x axis_y axis_z axis_e overlay scrim`, ramps `ramps: {heat: [..stops..], viridis: [...]}`.
Resolution order for a part property: node `style`/props (`color`, `variant`) > `theme.components.<kind>.<part>` > registry default
(expressed in core tokens: e.g. `slider.thumb -> accent`) > core colors. Resolution happens in the core (both twins) so ESP32 and browser agree;
renderers keep drawing resolved colors. Firmware: remove the kind-gated background and hard-coded fallback colors in `render.cpp`; use resolved style for every kind.
All four shipped themes get explicit `components` overrides for flavor (light flat, Material tonal elevation, cyberpunk neon outlines, blueprint line-art).

## 7. Layout additions

`layout.position: "absolute"` with `top/right/bottom/left` (insets inside parent, or percent), `layout.z`, and `layout.overlay: true`
(attach to the screen root so menus/select popups/snackbars/tooltips/bottom sheets can float; painted last, hit-tested first, clipped to the viewport safe area).
`layout.aspect_ratio` and `layout.grid {columns, rows, ...}` shorthand are *not* added (grid = container wrap rows; documented).

## 8. Inventory (registry kinds)

Exclusions (documented in `components.md`): hover-only tooltips/hover cards (touch panels) -> provided as tap/long-press `tooltip`;
file/image upload, rich-text editor, video/audio players, web-only dropzone, captcha, full calendar/date-range (date_picker provided,
time_picker provided), QR generation (exceeds budget; may arrive as plugin), virtual scrollers beyond bounded list windows.

**Layout/structure (18):** `card panel section fieldset toolbar app_bar bottom_nav navigation_rail drawer sheet bottom_sheet divider spacer
scroll_area splitter footer status_bar stack`
**Display (22):** `label heading badge chip tag avatar alert banner toast snackbar kbd code skeleton empty_state
status_led rating_display meter progress_circular gauge sparkline stat key_value`
**Input (28):** `icon_button toggle_button button_group segmented_control fab checkbox radio radio_group switch slider range_slider
knob stepper_input select combobox listbox menu dropdown_button password_input search_input textarea color_picker pin_input numeric_keypad
keyboard time_picker hold_button slide_to_confirm tag_input`
**Navigation (10):** `tabs accordion stepper breadcrumbs pagination carousel timeline tree_view wizard page_indicator`
**Data (10):** `data_table table definition_list line_chart bar_chart pie_chart donut_chart histogram progress_steps timeline_chart`
**Machine (40):** `temperature_view temperature_control temperature_graph heater_card axis_position axis_control axis_pad xy_pad z_control
jog_pad jog_cluster joystick step_selector feed_override speed_override flow_override spindle_control spindle_gauge laser_control
laser_test_fire fan_control extruder_control filament_control babystep_control z_offset_control leveling_heatmap bed_view
probe_status endstop_status job_progress print_status layer_progress time_remaining machine_state_badge alarm_banner emergency_stop
home_buttons tool_selector work_offset_selector macro_grid console_log gcode_preview toolpath_view light_control coolant_control
io_status door_status network_status sd_status wifi_status power_status clock`

(~125 kinds; the registry is authoritative, this list is the plan.)

## 9. Safety and machine components

Machine components never gain authority: actuating controls emit the existing `machine_request` intents and pass the existing
authorization port. Laser fire / test fire, spindle start, emergency stop, and jog with large steps require `hold`/`confirm`
affordances expressed in the template (hold_button / slide_to_confirm) and are documented. Defaults are conservative (steps 0.1/1/10, power 0%).

## 10. Work breakdown and gates

1. Foundation TS core: expression extension, draw vocabulary, canvas events, overlay layout, registry loader+expander, theme `components`, limits, tests.
2. Foundation C++ core mirror + parity fixtures (extend `contracts/fixtures/runtime-v0.1.jsonl`, trace).
3. Renderers: browser (`packages/browser-platform/src/render`) and ESP32 (`firmware/.../display/render.cpp`) draw the new vocabulary; themable everywhere.
4. Registry generator + schema + docs generator; migrate nothing (primitives stay hand-written); component lab example.
5. Component batches (registry YAML + parity fixture + docs prose + lab screen), ~10-25 per batch by category.
6. Themes: `components` overrides in all four themes. Docs: manual pages, gallery, reference.
7. Remote qualification (ni-build): native core, TS core, browser, firmware host + idf; browser rendering of the gallery at desktop and 390 px and round 466 px.
Gate: each phase's suites (`native/core/qualification/run_remote.py`, `bun test`, `firmware/tools/remote_validate.py host`) stay green before the next phase starts.
