# Component library, draw vocabulary and expression extensions 0.1

Normative companion to `docs/superpowers/specs/2026-10-14-component-library-design.md` (sections 2 to 7). The TypeScript core
(`packages/core`) is the reference; the C++ core must reproduce every rule below bit for bit. Numbers are IEEE-754 binary64 in
TypeScript; the C++ mirror must use `double` and be built with floating-point contraction disabled (`-ffp-contract=off`, no
`-ffast-math`, no x87 excess precision) so that `a*b+c` is never fused. No libm transcendental function is ever called by the
reference: sin, cos, tan and atan2 are fixed series defined in section 2.4.

Snapping rule used everywhere: `snap(x) = floor(x * 64 + 0.5) / 64` (same as layout-and-input-v0.1.md).

## 1. Contract additions

| Where | Addition |
|---|---|
| `Limits` | `max_path_segments` 512, `max_repeat_count` 512, `max_group_depth` 8, `max_expanded_nodes` 512, `max_expansion_depth` 4, `max_svg_bytes` 16384, `max_draw_operations` 262144, `max_flattened_points` 2048. `max_draw_primitives` (4096) now bounds the OUTPUT of draw evaluation. Hard ceilings: 65536, 65536, 128, 65536, 16, 1048576, 16777216, 65536. Every value must be a positive safe integer; a host that predates a field gets the default (`validate_limits` fills it). |
| `PrimitiveKind` | `svg` joins the primitive kinds. Library kinds (registry) are never primitive kinds. |
| `LayoutDefinition` | `position` (`relative` default, `absolute`), `top right bottom left` (number or `{percent: -100..100}`), `z` (integer, -32768..32768), `overlay` (boolean). |
| `NodeDefinition` | `draw` (canvas, svg), `markup` (svg, authoring only), `view_box`, `fit`, `events.press/drag/release/adjust` (canvas, svg), `component` (decoder output only, see 5.6). |
| `A11y` | `role` (string). Written from the registry `a11y.role` onto the generated root during expansion unless the author set one. Authored `a11y.role` is accepted by the decoder on any node (free text, no validation beyond string) and is never overridden. |
| `Action set_state` | `value` may be `{expr: "<expression>"}`; stored as `value: null` plus `value_expr`. |
| `Action machine_request` | numeric intent fields (`jog.delta`, `jog.feed_rate`, `set_output.value`) may be `{expr: ...}`; stored in `expressions` beside `intent`. |
| `RenderNode` | `draw` (evaluated primitives, canvas and svg), `interactive` (true for svg with events), `a11y.role`. |
| `DrawPrimitive` | `arc` and `ring` angles are in DEGREES (contract change from radians; the browser `canvas_primitives.ts` renderer must convert). New `ring`, `ellipse`, `triangle`, `gradient_rect`, `text.anchor/baseline`, `line/polyline.closed` fields as typed in `content.ts`. |
| `ThemeTokens` | optional `components`, `ramps`; optional color tokens (section 6). |
| `RuntimeConfig` (`PackageConfig` removed with the package coordinator) | optional `registry: ComponentRegistry`. Absent or `{components:{}}` means no library kinds; the decoder then behaves exactly as before. |

## 2. Expression language

Scopes (`BindingScope`): `data` (bindings, visible_when, enabled_when), `draw` (draw items), `event` (action `{expr}` values).

String literals: `"..."` is a JSON string literal (JSON escapes); `'...'` allows only the escapes `\\` and `\'`; both must be Unicode-scalar text within `max_string_bytes`. Number literals are finite decimals, integers must be safe integers.

Grammar (lowest to highest precedence): `?:` (right associative, condition must be a boolean) , `??`, `||`, `&&`,
`== !=`, `< <= > >=`, `+ -`, `* / %`, unary `! -`, call / lookup / literal / parentheses. The existing formatters
`number() text() unit()` are unchanged. `a ? b : c` evaluates the condition first, then ONLY the chosen branch; an unknown or
non-boolean condition is unknown; an unknown chosen branch is unknown; the unchosen branch may be unknown without effect.

Roots: `screen session machine capabilities` in all scopes. `draw` adds `theme pointer component`. `event` adds `pointer`.
Identifiers (bare names, no dot): `draw`: `w h i j k n`; `event`: `w h delta`. An identifier without a value at evaluation
time is unknown (`unknown_value`). Using an identifier or root in a scope that does not define it is `invalid_binding` at parse
time.

- `w`, `h` in draw: view_box width/height when a view_box is set, else the node box. In events: the node box size at
  dispatch time. `i j k` are `repeat` loop variables (section 3.1, item 10). `n` is the zero-based draw item index.
- `component.focused|pressed|enabled|busy|unknown` (booleans) are available while drawing a node; `pointer.*` is available only
  while a `press`, `drag` or `release` of that node is dispatched; it is unknown in every other dispatch (including later
  dispatches, keyboard `activate` and `adjust`). `w`/`h` are available for every event of a canvas/svg node; `delta` only in `adjust`.
- `pointer.x pointer.y` node-local logical pixels (snapped, may lie outside the box while captured); `pointer.u pointer.v`
  `x/width y/height` clamped to 0..1 (0 when the box is empty); `pointer.dx pointer.dy` movement since the previous event of
  this capture (0 at press); `pointer.pressed` boolean (false at release/cancel). `delta` (adjust) is the signed step count.

### 2.1 Function table (closed)

Arity is checked at parse time (`invalid_binding`). Arguments are evaluated left to right; any unknown argument makes the call
unknown. `color functions` are draw scope only.

| Function | Args | Result |
|---|---|---|
| `min max` | 2..8 numbers | smallest / largest |
| `clamp(x, lo, hi)` | 3 | `min(max(x,lo),hi)`; `lo > hi` is `arithmetic_error` |
| `abs floor ceil trunc` | 1 | as named |
| `round` | 1 | `floor(x + 0.5)` (half up: `round(-2.5) = -2`) |
| `sign` | 1 | -1, 0, 1 |
| `sqrt` | 1 | negative argument is `arithmetic_error` |
| `pow(x, n)` | 2 | integer `n` in -64..64 by repeated squaring (`n<0`: `1 / pow(x,-n)`); other `n`, or `0` to a negative power, is `arithmetic_error` |
| `mod(a, b)` | 2 | floored: `a - b * floor(a / b)`; `b = 0` is `arithmetic_error` |
| `mix(a, b, t)` | 3 | `a + (b - a) * t` (t not clamped) |
| `map(x, a, b, c, d)` | 5 | `(x - a) * (d - c) / (b - a) + c`; `a = b` is `arithmetic_error` |
| `lerp_angle(a, b, t)` | 3 | `a + (mod(b - a + 180, 360) - 180) * t` (result not wrapped) |
| `sin cos tan atan2` | 1, 1, 1, 2 | degrees; section 2.4; `tan` where `cos = 0` is `arithmetic_error`; `atan2(0,0) = 0` |
| `pi()` | 0 | 3.141592653589793 |
| `len(x)` | 1 | Unicode scalar count of text, or list length |
| `at(x, i)` | 2 | Text scalar/list element at non-negative integer index, or own mapping value at a non-empty string key. Missing entries and invalid indices/keys are unknown; `__proto__`, `prototype`, and `constructor` are forbidden. Keys are bounded by `max_string_bytes`. |
| `fmt(x)`, `fmt(x, p)` | 1..2 | text of a scalar; with `p` (integer 0..6) fixed decimals of a number using the existing number formatter |
| `file_rows(entries, order, width, history?)` | 3..4 | Controller or host program records projected to unique key/text rows. Card retains input order. Name and Size keep Up and directories first. Recent intersects the history with the current files. Width is a character budget from 12 to 256. Only the displayed name is shortened. |
| `file_size(bytes)` | 1 | Format a nonnegative decimal integer in SI units with at most one decimal place (14000 → 14kB). Missing or invalid sizes display —. |
| `file_history(previous, path)` | 2 | Prepend a reviewed path, omit its old occurrence and retain up to eight paths. An empty string initializes the list. |
| `concat(a, ...)` | 1..16 | texts of the scalar arguments joined; result over `max_string_bytes` is `limit_exceeded` |
| `color(name)` | 1 | normalized lowercase hex of a literal hex or theme color token (`transparent` = `#00000000`) |
| `token(name)` | 1 | like `color` but the name must be a theme color token (or `transparent`) |
| `alpha(color, a)` | 2 | color with alpha byte `floor(clamp(a,0,1)*255 + 0.5)` |
| `mix_color(a, b, t)` | 3 | per-channel `floor(ca + (cb - ca) * clamp(t,0,1) + 0.5)` on bytes r,g,b,a |
| `ramp(name, t)` | 2 | theme ramp sampled at `t` clamped to 0..1: `pos = t*(n-1)`, segment `min(floor(pos), n-2)`, `mix_color` of its two stops |

All numeric results follow the existing arithmetic rule: non-finite or non-safe integer results are `arithmetic_error`; negative
zero is normalized to zero. Authors cannot call anything outside the table (`evil(1)` is `invalid_binding`).

### 2.2 Unknown propagation

Unknown values never become zero or empty. In draw items an unknown field omits that primitive, appends the diagnostic
`unknown_value` (path `<node id>.<draw path>`), and marks the node unknown (`interaction.unknown`). In events an action with
an unknown or non-numeric `{expr}` is skipped with a diagnostic effect; the other actions of the event still run.

### 2.3 Operation budget

Every evaluation charges against `max_binding_operations`; each draw `=` expression additionally charges one draw operation
(`max_draw_operations`).

### 2.4 Transcendental definitions (bit-exact)

`reduce(d) = d - 360*floor(d/360)` (then `+360` if negative, `-360` if `>= 360`). `q = floor((r + 45)/90)`, `t = r - 90*q`
(`|t| <= 45`), with `x = t * 0.017453292519943295`, `x2 = x*x`:

- `sin_small = x*(1 + x2*(-1/6 + x2*(1/120 + x2*(-1/5040 + x2*(1/362880 + x2*(-1/39916800 + x2*(1/6227020800 + x2*(-1/1307674368000))))))))`
- `cos_small = 1 + x2*(-1/2 + x2*(1/24 + x2*(-1/720 + x2*(1/40320 + x2*(-1/3628800 + x2*(1/479001600 + x2*(-1/87178291200)))))))`
- `sin(d)`: quadrant `q mod 4` = 0: `sin_small`, 1: `cos_small`, 2: `-sin_small`, 3: `-cos_small`. `cos(d)`: 0: `cos_small`, 1: `-sin_small`, 2: `-cos_small`, 3: `sin_small`.
- `tan = sin / cos`.
- `atan_series(u) = u * S` where `S` is Horner over k = 23..0 of `(k even ? 1 : -1)/(2k+1) + u2*S`, `u2 = u*u`. `atan_unit(t)` for `t` in [0,1]: `t <= 0.41421356237309503 ? atan_series(t) : pi/4 - atan_series((1-t)/(1+t))`.
- `atan2(y, x)`: `a = |y|, b = |x|`; `deg = (a <= b ? atan_unit(a/b) : pi/2 - atan_unit(b/a)) * 57.29577951308232`; `x < 0` gives `180 - deg`; `y < 0` negates; zero normalized.

The constants `1/N` are computed as the correctly rounded double of the rational (a divide in C++ as well).

## 3. Draw vocabulary

A draw list is a list of items; each item is a mapping with `kind` and the fields below. A field value is a number / text /
boolean literal, or a string starting with `=` which is an expression in draw scope (parsed at decode time; syntax errors are
decode failures located by pointer). A literal string that must start with `=` is written with `concat`. Unknown kinds and fields
are decode errors (`invalid_content`, `unknown_field`); required fields are checked at decode time.

| Kind | Required | Optional |
|---|---|---|
| `rect` | x y width height | color fill stroke stroke_width opacity dash cap join |
| `rounded_rect` | x y width height | radius + the rect options |
| `line`, `polyline` | points (2+) | width (alias of stroke_width) color stroke stroke_width opacity dash cap join |
| `polygon`, `triangle` | points (3+, triangle exactly 3) | fill options |
| `circle` | x y radius | fill options |
| `ellipse` | x y rx ry | fill options |
| `arc` | x y radius start_angle end_angle | fill options (degrees, clockwise from +x in screen space) |
| `ring` | x y radius thickness | start_angle end_angle + fill options |
| `path` | d | fill options; `d` is static SVG path data (validated at decode time) or an expression |
| `text` | x y text | text_role color fill anchor (start/middle/end) baseline (top/middle/bottom/alphabetic) opacity |
| `image` | x y width height asset | opacity |
| `gradient_rect` | x y width height from to | direction (horizontal/vertical) opacity |
| `group` | draw | transform {translate [x,y], rotate deg, scale n or [sx,sy]} clip {x y width height} opacity |
| `repeat` | count items | var (i, j or k; default by nesting depth) |

Every item also accepts `if` (boolean, number, or `=` expression; false or 0 skips the item).

Limits at decode time: total items <= `max_draw_primitives`, group nesting <= `max_group_depth`, literal `repeat.count` in
0..`max_repeat_count`, static path data within `max_path_segments` / `max_flattened_points`.

### 3.1 Evaluation

1. Base transform = view transform of the node box (section 3.2); identity without a view_box.
2. Items evaluate in order. Each item charges one draw operation; `max_draw_operations` exhausted stops evaluation with one
   `limit_exceeded` diagnostic.
3. `color` words: literal hex (only `#rrggbb` / `#rrggbbaa`; the 3-digit form is rejected), theme token (with the derived fallbacks of section 6),
   `current` (the node's resolved foreground), `none` (no fill/stroke), `part:<name>[.<background|foreground|border_color>]`
   (component part style, default property `foreground`, resolved through registry default < theme part < theme variant),
   or an expression producing one of these.
4. Fill/stroke selection: solid shapes: `fill` else legacy `color` else (when neither `fill` nor `stroke` is set) the node
   foreground; `line`/`polyline` strokes use `stroke` else `color`; `text` uses `fill` else `color` else foreground.
5. `opacity` multiplies with the inherited group opacity (clamped 0..1) and is folded into the alpha byte
   `floor(alpha * opacity + 0.5)`; there is no layer compositing.
6. A group applies `translate`, then `rotate`, then `scale` (matrix `T * R * S`); `clip` is a rectangle in group-local space.
   Reflection and skew are not representable (scale components must be > 0).
7. Output coordinates are `snap`ped at emission, in node-local logical pixels. `text` rotation and scale are ignored.
8. Output primitives: filled axis-aligned rect -> `rect`/`rounded_rect`; unclipped circle -> `circle`; stroked circle without
   dash -> `ring` with `radius = r*s + sw/2` and `thickness = sw` (stroke centered on the circle); flat `arc` is a filled pie
   (`arc` primitive); `ring` primitive keeps degrees; everything else is tessellated to `triangle`, `line`, `polyline` (closed
   polylines carry `closed:true`). `gradient_rect` is emitted natively when axis aligned, else as 16 slice quads.
   Circle/arc segment counts: `circle_segments(r) = 4 * clamp(ceil(sqrt(r) * 1.5), 3, 24)`, `arc_segments = max(1, ceil(full * |sweep|/360))`.
9. The number of OUTPUT primitives is bounded by `max_draw_primitives` (4096). The first overflow stops evaluation and appends
   one `limit_exceeded` diagnostic; the primitives already emitted remain.
10. `repeat` runs `min(count, max_repeat_count)` iterations (a larger runtime count appends a diagnostic and clamps).
    Nested repeats multiply; the operation and output budgets above bound them.
11. Polygon fills use ear-clipping with a budget of `max_draw_operations`; path fills are per subpath without holes.

### 3.2 View box and fit

`view_box: [x, y, w, h]` (w,h > 0). `fit`: `meet` (default; uniform scale `min(kx, ky)`, centered), `slice` (`max`), `stretch`
(independent), `none` (translate only). Pointer coordinates are mapped back to node-local pixels, not view-box space.

### 3.3 Diagnostics

`ScError { code, message, retryable:false, path:"<node id>.<draw path>" }`, at most 16 per node per evaluation.

## 4. Canvas / svg events and hit testing

Node events `press drag release adjust activate` are accepted on `canvas` and `svg`. An `svg` node is focusable and
hit-testable only when it declares at least one event (`RenderNode.interactive = true`); a plain svg is inert.

- Pointer down on the topmost enabled interactive node captures the pointer for that instance. `press` runs with `pointer.pressed = true`.
- While captured, every `pointer_move` of the same pointer id runs `drag` for the captured node regardless of hit position
  (`pointer.x/y` may be outside the box; `u/v` clamp to 0..1). Moves are never delivered without a capture.
- `pointer_up` runs `release` (`pointer.pressed = false`) and clears the capture. `pointer_cancel` also runs `release` at the
  last known position and clears the capture.
- Movement of more than 8 logical pixels from the press point in either axis (`DRAG_THRESHOLD`) marks the gesture as a drag
  and suppresses the tap activation on release. Otherwise the existing tap rule (same enabled target, same instance,
  < 600 ms, not repeat) additionally runs `activate`.
- Keyboard `activate` on a focused canvas/svg runs `activate`. The `adjust` input (encoder or step) on a focused canvas/svg
  runs `adjust` with `delta` = signed step count; number_input / toggle / list behavior is unchanged.
- Event expressions use scope `event` (section 2). The pointer record is the same for every action of one event dispatch.
  `set_state.value_expr` stores the evaluated JSON value; numeric machine intent fields must evaluate to finite numbers
  (`feed_rate > 0`); anything else skips that action with a diagnostic. Actions of an event run in order, bounded by
  `max_actions_per_dispatch`.

## 5. Library components

### 5.1 Registry format (read by core)

Documented in `contracts/components/README.md` and enforced by `contracts/components/registry.schema.json`. The core validates
only the shape it consumes (`validate_registry`): `{components: {<kind>: Component}}`, `schema_version` 0.1 if present; kinds
match `[a-z][a-z0-9_]*`, are not primitive kind names and equal their key; `expand` is ONE mapping with a `kind`; `props`
entries have a known `type` (`number integer boolean string text enum color length state_key asset icon expression action actions object any`
or `list<T>` with `max_items` 0..1024), enums have `values`; `variants`/`sizes` need a `default` that is one of their values;
`state` entries need scope `screen` or `session`. Prototype keys, non-JSON values, depth > 48 or > 2,000,000 nodes are rejected
(`invalid_config`). At most 512 components.

### 5.2 Expansion API

```
validate_registry(value): Result<ComponentRegistry>
find_component(registry | undefined, kind): ComponentDefinition | undefined   // primitives always win
create_expansion_state(registry, limits): ExpansionState                       // one per screen decode
expand_component(use, pointer, level, state): Result<Obj>                      // author node of a registry kind -> template tree
decode_screen(bytes, limits, path, {registry}) / decode_screen_value(value, limits, path, {registry})
RuntimeConfig.registry                                                         // injected, validated once at create
```

Expansion runs inside the screen decoder, before node validation: the generated container tree is decoded like authored
nodes (all primitive checks apply), library nodes produced by templates expand recursively at `level + 1`
(`max_expansion_depth`, default 4, counts template nesting, not author nesting). The node budgets: authored plus generated nodes
<= `max_nodes`; generated nodes <= `max_expanded_nodes` per screen.

### 5.3 Props

Library props are authored flat beside `kind`/`id`. Common fields (`layout style a11y visible_when enabled_when bindings events extensions`)
are merged onto the generated root: author `layout` over template layout, `style` unsupported on template nodes, `a11y` merged
(`label_from` copies a text prop to `a11y.label`; `label_required` demands an explicit label; the registry `a11y.role` is
written to `a11y.role` unless authored), `bindings` keys may be bindable props or `visible`/`enabled`
(`visible`/`enabled` combine with `&&` with template bindings). A prop that is both set and bound, an unknown field, a wrong
type, an enum member outside `values`, a `list` longer than `max_items`, or a binding on a prop that is not `bindable` fails
with `invalid_content`/`unknown_field` and `details.content_pointer` of the author node. Asset props are normalized content
paths. `variant` and `size` select the registry tables; `{{<prop>_<field>}}`, `{{variant_<field>}}`, `{{size_<field>}}` read table rows.

### 5.4 Template language

- Placeholders `{{name}}`, `{{a.b}}`, filter `|auto` (typed pass-through is automatic when a whole string is one placeholder).
  A whole-string placeholder substitutes the typed JSON value (number stays number); inside a longer string it substitutes the
  plain text. Text taken from author props is never rescanned (no double expansion).
- Locals: `id variant size color density` plus table fields. `{{state.x}}` expands to the lookup expression
  `screen.<key>` or `session.<key>`; `.key` / `.scope` give the key and scope. Screen-scoped keys default to `<id>.<name>` and
  their defaults are added to the screen `state_defaults` (authored `state_defaults` win). The key may contain a dot; the
  evaluator resolves dotted state keys by longest-key match (`flat_lookup`).
- `if:` on template nodes and `when:` on draw items use the decode-time condition grammar: placeholders, `'str'`, numbers,
  `true false unset`, `== != < <= > >= && || ! ( )`; a bound prop may only be compared with `unset`. Lookups are not allowed.
  `for: {each: <list prop>, as: x}` repeats a node (<= 3 nested); generated ids gain the loop indices.
- Slots: `{slot: children}` splices the author's `children`; any other slot name is an author array of the same name.
- Events: a template action `{emit: <event>}` is replaced by the author's actions for that declared event.
- Ids: `<id>.<part>[.<indices>]`. Duplicate ids (also between authored and generated nodes) are `invalid_content`.

### 5.5 Style resolution

Order (first match wins per field): node `style` > `theme.components.<kind>.<part>` (variant entries over part entries) >
registry part default (variant over default) > core colors. Generated library nodes default to a transparent background
(`#00000000`) instead of the theme surface. Canvases reach the same resolution through `part:` colors.

### 5.6 Component origin on nodes

Generated nodes carry `component: {kind, part, variant?, parts}` where `parts` holds the registry part defaults for the whole
instance after placeholder substitution (so renderers/theme resolution need no registry). `component` is a decoder output only:
an authored `component` field is `unknown_field`. The C++ `NodeDefinition` needs the same optional field.

### 5.7 Error codes

`invalid_content`, `unknown_field` (shape), `limit_exceeded` (depth, node budget, loops), `expansion_error` (a template
that does not produce exactly one root, malformed condition/placeholder, unknown placeholder). All carry
`details.content_pointer`, the JSON pointer of the author node (or of the offending slot child); svg markup errors add
`details.markup_line`, `details.markup_column` and the pointer ends in `/markup`.

## 6. Theme

New optional color tokens; when absent the first present fallback (left to right) is used and finally the core
default: `surface_variant` (raised, surface), `outline` (border, foreground), `on_accent` (background), `success warning info`
(accent), `heat_cold` (info, accent), `heat_hot` (error), `grid` (border, outline), `axis_x` (error), `axis_y` (success, accent),
`axis_z` (info, accent), `axis_e` (warning, accent), `overlay` (surface), `scrim` (background).

`components`: `{<kind>: {<part>: PartStyle}}` where `PartStyle` allows `background foreground border_color` (token or hex),
`border_width radius` (pixels or token name), `text_role`, `opacity` (0..1) and `variants: {<variant>: PartStyle without variants}`.
Deviation from the design wording: variant overrides nest under the part (`components.chip.root.variants.outlined`) so that a
theme override of a part and of its variants merge predictably. Limits: <= 256 kinds, <= 32 parts per kind, names `[a-z][a-z0-9_]{0,39}`.

`ramps`: `{<name>: [hex, ...]}` with 2..64 literal `#rrggbb[aa]` stops, <= 32 ramps, used by `ramp(name, t)`.

Theme resolution (`resolve_theme`) merges `components` and `ramps` key by key: package theme over parent, user override over
package theme. `contracts/schema/theme.schema.json` describes both.

## 7. Layout additions

- `position: absolute` removes the child from flow: it does not take part in main-axis sizing, auto-size measurement
  (`measure`), alignment or `gap`. Its rectangle is resolved against the PARENT'S content-box bounds after the parent is laid out:
  `left`/`right`/`top`/`bottom` insets in pixels or `{percent}` of the parent axis; with both opposite insets and an auto size
  the box stretches; otherwise a fixed `width`/`height` (or the natural size) is placed at the start inset, or at the
  end inset when only `right`/`bottom` is given; with no inset on an axis it sits at the start. Results are `snap`ped. Absolute
  children are clipped to the parent bounds and do not scroll with it. Insets without `position: absolute` (or `overlay: true`)
  are `invalid_content`.
- `z` (integer) orders paint and hit-test order among siblings; a stable sort keeps source order for equal `z`; all-zero
  trees behave exactly as before.
- `overlay: true` lifts the node (with its subtree) out of its parent and lays it out against the outer SAFE rectangle
  (viewport minus safe insets, round-aware) after the main layout; overlays are painted last and hit-tested first, ordered by
  `z` then discovery order (pre-order, nested overlays after their parent). `overlay` conflicts with `position: relative`.
- `svg` with a `view_box` has the natural size `w x h` for measurement (like an image).
- Round displays: `round_geometry` rows exclude absolute root children; absolute root children lay out on the full viewport
  after the rows, z-sorted.

## 8. Shared fixtures added (`contracts/fixtures/runtime-v0.1.jsonl`)

All use `op: "binding"` in the data scope with the harness snapshot (`screen.x = 3`, `session.y = 4`) and are fully
deterministic. 66 cases, ids prefixed `binding-fn-`.

- Ternary: `true ? 1 : 2` = 1, `false ? 1 : 2` = 2, lookup condition, nested then-branch, right associativity (20), lazy branch (`false ? screen.missing : 1` = 1), precedence below `>`.
- Functions: `min/max` variadic, `clamp` high/low, `abs`, `floor/ceil/trunc` negative, `round` half-up (3, -2, 0), `sign`, `sqrt(16)`, `pow(2,10)`, `pow(2,-2)`, floored `mod` both signs, `mix`, `map`.
- Degree trigonometry: `round(sin(30)*1000)` = 500, cos(60), sin(90), cos(180), sin(-90), tan(45) = 1000, `atan2` diagonal/up/third quadrant/origin, `round(pi()*1000)` = 3142.
- Text: `len('héllo')` = 5, `concat('a',1,true)` = `a1true`, `fmt(3.14159,2)` = `3.14`, `fmt(2,3)` = `2.000`, `fmt(true)`, `at('abc',1)` = `b`, `-pow(2,3)` = -8.
- `error: "unknown"` cases: non-boolean/unknown ternary conditions (`null ? 1 : 2`, `1 ? 2 : 3`), unknown chosen branch, `clamp(5,10,0)`, `sqrt(-1)`, `pow(0,-1)`, `pow(2,0.5)`, `pow(2,65)`, `mod(7,0)`, `map(5,1,1,0,1)`, `tan(90)`, `fmt(1,7)`, `at('abc',3)`, `abs('x')`.
- `error: "invalid_binding"` cases: `color('red')`, `min(1)`, `max()`, `clamp(1,2)`, bare `w`, `theme.colors.accent`, `pointer.x` (data scope).

Draw, svg, expander, layout and event behavior are covered by TypeScript tests (`packages/core/src/test/070-075`); they define
the cases a C++ mirror should port first, but no deterministic cross-implementation fixture format exists for them yet.

## 9. Notes for the C++ mirror (`native/core`) and renderers

1. Mirror `Limits`, `A11y.role`, `RenderNode.draw/interactive/a11y.role`, `NodeDefinition.draw/markup->draw/view_box/fit/component`,
   the layout fields and the `events.press|drag|release|adjust` names. `contracts/native/include/smoothie_control/*.hpp`
   are generated or hand-written headers owned by the C++ mirror: they are intentionally NOT edited here.
2. `RuntimeConfig.registry`: the C++ side loads the generated `component_registry.inc` (same projection as the TS
   `component_registry.ts`; prose stripped).
3. Arcs are degrees now. Browser `canvas_primitives.ts` and the ESP32 renderer convert at paint time.
4. Pointer routing: new `PointerRoute` output of the input router (`press|drag|release`, node-local x y u v dx dy, node width/height);
   `surface_adjust` for `adjust` on canvas/svg. The runtime places `pointer` and `w h delta` into the event environment.
5. Do not substitute libm. Compile with `-ffp-contract=off`; keep add, subtract, multiply, divide, sqrt, floor as the only
   floating-point operations in the expression and draw paths (as in the reference).
6. Svg markup is decoded to draw items by the decoder (the node stores `draw`, `view_box`, `fit`; `markup` is dropped).
   Supported subset: `svg(viewBox, preserveAspectRatio) g rect circle ellipse line polyline polygon path text title desc`;
   attributes `fill stroke stroke-width fill-opacity stroke-opacity stroke-linecap stroke-linejoin stroke-dasharray opacity
   transform(translate scale rotate matrix) text-anchor fill-rule(nonzero) data-role`; entities `&amp; &lt; &gt; &quot; &apos; &#N; &#xN;`.
   Rejected with a located error: scripts, style, defs/use/image/foreignObject/mask/clipPath/gradients, event attributes, DOCTYPE, CDATA,
   namespaces, nested svg, `style=`, evenodd, skew/reflection matrices, depth > 32, markup over `max_svg_bytes`. Default
   fill is `current` (deviation from SVG black) so icons follow theme foreground. Error location: 1-based line and column.
7. Open items for other owners: `contracts/schema/screen.schema.json` still lacks the a11y `role` property and the new layout /
   svg / event fields beyond the registry agent's library defs; `docs/ui-manual` pages for draw, svg and events are not written.

## 10. Wave 6 additions (2026-10-15)

Closes language and runtime gaps found while authoring the library components (140 when this section was written, 150 now). Everything is additive: no existing screen,
registry entry or fixture changes meaning (the 070-085 TypeScript tests are the regression harness). The reference is the
TypeScript core; the C++ mirror ports each rule below in the order of section 10.13. Disposition of every reported gap:
`contracts/spec/components-gaps-disposition.md`. Machine additions are in 10.11 (details in `docs/implementation/05-machine-services.md`).

### 10.1 Time, animation and timers

- Expression root `time` (all scopes): `time.ms` (integer milliseconds of the dispatching event's `now_ms`, monotonic, origin chosen
  by the host), `time.s` (`time.ms / 1000`, a binary64 quotient, not rounded), `time.frame` (the frame revision, which increments
  once per produced frame). The runtime freezes the three values for the whole transaction, so one frame never sees two clocks. A
  snapshot without `time` (fixtures, hosts that supply none) makes the three paths unknown (`time.ms ?? 0` works). `time` has no other
  members; bare `time` is `invalid_binding`.
- Nothing is rebuilt merely because time passes. `animate: {fps}` on the screen or on any node opts in: `fps` is an integer 1..60;
  the effective rate is `min(max fps over screen and nodes, limits.max_animation_fps)` (default 10). The runtime rebuilds and renders
  the frame on a `tick` event when `now_ms - last_frame_ms >= floor(1000 / fps)` (whole milliseconds, same integer rule everywhere).
  Cost note: every animated frame re-evaluates bindings and diffs the scene; on the ESP32 it also keeps the display refresh and the
  CPU awake, so use it only for blink, shimmer and progress effects and prefer small `fps` values.
- `start_timer {key, delay_ms, repeat?, then?, if?}` and `cancel_timer {key, if?}` actions. `key` matches `^[A-Za-z_][A-Za-z0-9_.]{0,63}$` (1..64 characters, no hyphen); `delay_ms` is an integer 1..86400000; `then` is an action list (at most
  two nested timer levels). Timers belong to the top screen instance. Restarting an existing key replaces it (new due time, new
  `then`); cancelling an unknown key is a no-op. At most `limits.max_timers` (8) distinct keys per screen: starting a ninth key fails the ENTIRE input dispatch with
  `limit_exceeded` and the transaction is rolled back (state writes made earlier in the same action chain are discarded, no
  timers from that chain remain); restarting an existing key is always allowed. Plugin-owned views may not start timers (`permission_denied`).
- Firing: only on a `tick` event, for every timer of the TOP screen with `due_ms <= now_ms`, ordered by `(due_ms, key)` bytewise.
  A one-shot timer is removed before its actions run. A `repeat` timer moves to `due_ms + delay_ms * (floor((now_ms - due_ms) /
  delay_ms) + 1)`: a late tick skips missed intervals and never fires a burst. Covered screens (a pushed screen above them) are
  frozen: their timers keep their absolute due times and fire on the first tick after they are on top again if overdue. Leaving
  a screen (`back`, `replace`) discards its timers. The actions run under the normal per-dispatch action budget.
- `get_snapshot().next_deadline_ms` is the earliest of the timer due times and the next animation frame, or absent when there is none.
  A host that sleeps between events (the ESP32 main loop, a browser rAF scheduler) must wake at that time and send `tick`; a host that
  ticks at a fixed rate may ignore it.

### 10.2 Text: wrap, lines, overflow, alignment

Node fields on `text`, `button`, `value` and `toggle` nodes (library templates may set them on their text parts):

| Field | Values | Meaning |
| --- | --- | --- |
| `wrap` | `true`/`"word"`, `"char"`, `false`/`"none"` (absent = legacy) | `word`: greedy break at spaces, a word longer than the width breaks by scalar; `char`: break at any scalar; `none`: one unbounded line |
| `max_lines` | integer 1..`limits.max_text_lines` (16) | clamp the line count; the node height never exceeds `max_lines * line_height` |
| `overflow` | `clip` (default), `ellipsis` | what the renderer shows for text cut by `max_lines` or the width: `ellipsis` replaces the last visible characters of the last line with `...` (three ASCII periods) |
| `text_align` | `start` (default), `center`, `end` | horizontal alignment of every line inside the node's content box (mirrored for right-to-left locales is NOT defined yet) |

- A literal line feed (the two characters `\n` inside a quoted expression literal, or LF in authored text) is a hard line break for
  every `wrap` value except `none`.
- The core asks the platform to measure. `TextMeasureRequest` now carries `wrap?: "none"|"word"|"char"` and `max_lines?`; `max_width`
  is `min(inner width, layout.max_width - padding)` for `word` and `char` (the node's inner width is its authored or available
  width minus padding), 16777216 for `none`, and the node's inner width alone when `wrap` is absent (legacy request, no `wrap` field). `TextMetrics` returns `width`, `height`, `baseline` for the laid-out block and MAY return `lines` (all
  lines the text needs at that width, before `max_lines`) and `line_height`. When both are present and `lines > max_lines` the core
  clamps `height` to `max_lines * line_height` itself, so ports that ignore `max_lines` still obey it. Text is measured once per
  layout pass at its available width; the measured height is the flex basis, there is no second measure after shrink or stretch
  (round layouts remeasure per band, as before).
- `RenderNode` gains `text_wrap`, `text_max_lines`, `text_overflow`, `text_align` (each present only when authored) so a renderer
  can break and paint the same lines the platform measured. A renderer MUST use the same breaking algorithm as its measurement port,
  honor the clamp and the ellipsis, and break at `\n`. Rendering text beyond the node box is clipping (existing rule).
- Canvas `text` draw items are unchanged (static anchor, single line); see the deferred list.

### 10.3 Layout additions

- `margin`: number (all sides) or `{top,right,bottom,left}` (all four required). Margins are outside the box, add to the child's
  outer size on both axes, never collapse, and are included in line packing, `gap` and `justify` free-space computation. A margin on
  an `absolute` child is ignored. Round (band) layouts ignore margins (limitation).
- `min_width`, `max_width`, `min_height`, `max_height` accept `{percent: 0..100}` besides a number. A percent is of the parent's
  content size on that axis when it is definite, and is ignored (treated as absent: 0 for min, unbounded for max) when the parent axis
  is auto. Results are `snap`ped like other sizes.
- `aspect_ratio` (number > 0, at most 1024) = width / height. At measurement the definite axis wins: a definite `width` gives
  `height = width / ratio`, a definite `height` gives `width = height * ratio`; with neither definite the measured content width
  gives `height = width / ratio`; with both definite it is ignored. A child whose main length is auto, with no `basis` and no
  `grow`, and whose cross size is stretched by the parent takes its main size from the stretched cross size through the ratio.
  Min/max clamps apply afterwards.
- Non-CSS rules (deliberate): (1) `basis: 0` WITHOUT `grow` is treated as `basis: auto` (CSS would collapse the node to zero main
  size; the previous behavior produced invisible nodes). `basis: 0` with `grow > 0` is unchanged and shares free space by weight.
  (2) A container with `overflow: scroll` has default `shrink` 0 for its children on the scroll axis, so content scrolls instead of
  being squeezed; an explicit `shrink` on a child still wins.
- Bindable layout sizes, see 10.5.

### 10.4 Expression additions (data, draw and event scopes)

All functions are in the closed table (section 2.1) with the unknown-propagation rule of 2.2.

| Form | Result |
| --- | --- |
| `time.ms`, `time.s`, `time.frame` | see 10.1 |
| `a ?? b` | `a` when known, else `b`. Right associative, lazy (`b` is evaluated only when `a` is unknown). Lowest binary precedence (below `\|\|`), above the ternary: `x ?? y + 1` is `x ?? (y + 1)`, `a ?? b \|\| c` is `a ?? (b \|\| c)`, and `true ? x ?? 1 : 2` parses. Known falsy values (`0`, `''`, `false`) are known and are kept. If every alternative is unknown the result is unknown |
| `base.0.code`, `(expr).0.code`, `at(list, i).field` | member access: after a lookup path or a parenthesised expression or call, `.name` selects a record member and `.<digits>` selects a list element. Missing or non-record/non-list is unknown. Names `__proto__`, `constructor`, `prototype` are `invalid_binding`. Lookup paths (`machine.alarms.0.code`, `machine.job.percent.value`) resolve through the same walk |
| `len(x)` | Unicode scalar count of text, or length of a list |
| `sum(list[, field])`, `min_of`, `max_of`, `avg` | list of numbers, or list of records read at text `field`. Sequential left-to-right binary64 sum; `avg = sum / count`. Empty list: `sum` = 0, the others unknown. Non-list, a non-number entry or a missing field is unknown. The result must be finite and within +-16777216 |
| `join(list[, sep])` | scalar entries converted as `concat` does, separated by `sep` (default empty). Result over `max_string_bytes` is `limit_exceeded` |
| `substr(text, start[, length])` | Unicode scalars; `start`, `length` integers >= 0 (negative or fractional is unknown); a start past the end gives `""` |
| `split(text, sep)` | list of text, `sep` non-empty exact match, `"a,,b"` has an empty middle part, `""` splits to `[""]`; at most `max_sequence_items` parts |
| `contains(text, text)`, `contains(list, scalar)` | substring test, or strict equality with any element |
| `lower(text)`, `upper(text)` | change ASCII letters only, other scalars untouched (bit-identical in C++) |
| `color(...)`, `alpha(...)`, `mix_color(...)`, `ramp(...)`, `token(...)` | now allowed in the data and event scopes (previously draw only). Theme resolution uses the screen's theme; a literal hex argument needs no theme |

The numeric blend is `mix` (section 2.1); the color blend is `mix_color`. There is no `if(...)` function and no `.length`; use the ternary and
`len()`. The expression text `'a\nb'` contains one line feed (the only added string escape).

### 10.5 Actions, intent fields, bindable layout sizes

- Every action accepts `if: <expression>` (event scope). The action runs only when the expression is boolean `true`; false or
  unknown skips it silently. `if` works on `set_state`, `machine_request`, `navigate`, timers and
  the rest.
- `{expr: ...}` is accepted in these intent fields in addition to `jog.delta/feed_rate` and `set_output.value`: `console_command.text`,
  `job_select.path`, `home.axes` (a list or an expression yielding a list of axis names), `query.query_kind`, `set_override.percent`,
  `set_babystep.axis`, `set_babystep.delta`, `set_z_offset.value`, `set_tool.tool`, `set_work_offset.index`. An expression that is unknown or of the wrong
  type skips that action with an `unknown_value` diagnostic effect and the remaining actions still run (the same as for `jog`). Literals are validated at decode time, expressions when
  the action runs.
- New intents in `machine_request`: `set_override {target: feed|speed|flow, percent}`, `set_babystep {axis, delta}`,
  `set_z_offset {value}`, `set_tool {tool}`, `set_work_offset {index, zero_axes?}` (10.11).
  The optional `zero_axes` field accepts an event-time expression that must resolve to an axis identifier array.
- Bindable layout sizes: `bindings.<key>` for `<key>` in `grow shrink basis width height min_width max_width min_height max_height gap`
  evaluates a data-scope expression and overrides the authored layout value when the result is a finite number >= 0 or text of the
  form `NN%` / `NN.N%` (a percent). Unknown or invalid results keep the authored value (no diagnostic is raised, the layout stays
  stable while a value is missing).

### 10.6 Session defaults

Screen field `session_defaults: {key: value}` (same value rules as `state_defaults`, counted against `max_mapping_properties`). When a
screen is committed, before `on_enter` runs, every key whose session value is currently absent is written; existing session values
are never overwritten. Library components may declare `state.<name>: {scope: session, default: ...}`; their defaults are collected
into the screen's `session_defaults` (author entries win).

### 10.7 Decode-time arithmetic `{{= expr}}`

In registry templates a string field whose whole value is `{{= expr}}`, or a fragment inside a longer string, is folded to a
constant while the screen is decoded. The result is a number, text or boolean; a whole-field fold keeps its type, a fragment is
converted to text. Grammar:

    or      := and ('||' and)*          and  := eq ('&&' eq)*        eq := rel (('=='|'!=') rel)*
    rel     := add (('<'|'<='|'>'|'>=') add)*      add := mul (('+'|'-') mul)*      mul := unary (('*'|'/'|'%') unary)*
    unary   := ('-'|'!') unary | primary
    primary := number | 'text' | "text" | true | false | unset | name | fn '(' args ')' | len '(' name ')'
             | if '(' cond ',' a ',' b ')' | '(' or ')'
    fn      := min(2..8) | max(2..8) | abs | floor | ceil | round (half up) | clamp(v, lo, hi)

`name` resolves like a placeholder (prop, `{{size_*}}` local, loop variable and its `.index/.first/.last/.count`, dotted object
field). A bound prop or state lookup is an error (use a runtime expression for those). `+` concatenates when either side is text.
Numbers stay finite and within +-16777216, division and modulo by zero are errors, nesting at most 16 levels, expression at most 256
characters. `if(c, a, b)` exists only here (not in runtime expressions). Errors are `invalid_content` with the field path. This
removes the need for fixed counts and size tables ("columns", "rating_display", "skeleton lines").

### 10.8 Component state: defaults and per-item state

- A component's `state.<name>` registry default now seeds the state key even when the author names the key with a `state_key`
  prop (before, a named key suppressed the default). The first component to declare a key wins; the screen's own `state_defaults`
  override everything. Setting the key explicitly from an action always wins at runtime.
- `state.<name>.per_item: true` gives each iteration of an enclosing `for` its own key `<key>.<i>` (nested loops `<key>.<i>.<j>`),
  each seeded with the default. `{{state.<name>}}` and `{{state.<name>.key}}` inside the loop resolve to the iteration's key.
  Outside a loop a `per_item` entry behaves like a normal entry.

### 10.9 Loops and conditional emit

- `for: {count: N, as: v, max?: M}`: N is a non-negative integer prop, literal or `{{= }}` result; `v` is the 0-based index (as a number);
  `max` is a decode-time guard (N above it is `invalid_content`). `for.each` and `for.count` iterate at most `max_sequence_items`
  and the worst-case node budget (512 per component) still applies.
- Loop variables for `for.each` and `for.count`: `{{v.index}}`, `{{v.first}}`, `{{v.last}}`, `{{v.count}}` (the iteration count).
- Conditional emit: a template action `{emit: name, if: <expression>}` splices the author's actions for `name` with the condition AND
  combined into the `if` of every spliced action (`(<cond>) && (<author if>)`), so a part event can emit only in some states.

### 10.10 Limits and the expansion report

| Limit | Before | Now |
| --- | --- | --- |
| Theme `parts` per registry kind | 24 | 48 |
| `state` entries per kind | 8 | 16 |
| `limits.max_animation_fps` | - | 10 |
| `limits.max_timers` | - | 8 |
| `limits.max_text_lines` | - | 16 |

`expansion_report(definition)` (TypeScript, `@smoothie-control/core`) returns `{limit, used, components: [{id, kind, nodes}]}` for a decoded screen
(author component id, kind and expanded node count), sorted by `nodes` descending then `id`; `summarize_expansion(state)` builds it
from the expander state and `attach_expansion_report` stores it on the decoded definition. The `limit_exceeded` message of an
over-budget screen names the three largest contributors as `<id> (<kind>) <nodes>`. The runtime budget is still `limits.max_expanded_nodes`.

### 10.11 Machine additions (TypeScript machine service; C++ not yet extended)

- Intents and encodings: see `docs/implementation/05-machine-services.md`, "Wave 6 additions". Summary: `set_override feed -> M220 S<n>`,
  `flow -> M221 S<n>`, `speed -> M221 S<n>` (laser power scale; a profile may claim speed or flow, not both), `set_babystep -> G43.2`,
  `set_z_offset -> M206 Z<mm>`, `set_tool -> T<n>`, `set_work_offset -> G54..G59` or `G10 L20 P<n> X0 ...`. All are mutating, host
  authorized, need a `true` profile capability (`override.feed|speed|flow`, `babystep`, `z_offset`, `tool`, `work_offset`) and
  validate bounds before encoding. Query `job_time` (capability `query.job_time`, command `progress`).
- `machine.*` lookup paths added (all optional, absent until observed, `validity` as for existing measurements): `machine.targets.<id>`,
  `machine.overrides.feed|speed|flow`, `machine.spindle.speed`, `machine.laser.power`, `machine.tool`, `machine.work_offset`,
  `machine.job.{state,path,progress,total,percent,elapsed_s,remaining_s,layer,layer_count}`, `machine.probe`, `machine.door`,
  `machine.sd_present`, `machine.power.{state,voltage,current}`, `machine.network.{connected,ssid,ip,rssi}`, `machine.coolant`,
  `machine.light`, `machine.fans.<i>.{id,percent,rpm}`. Existing paths (`state`, `position`, `temperatures`, `alarms`, ...) are unchanged.
  `machine.alarms.0.code` and list lengths (`len(machine.alarms)`) now work through member access (10.4).
- Facts the Smoothie wire protocol does not carry (door, SD, power, probe, wifi, coolant, light, fans, tool, layer, flow/speed
  override) arrive as `{kind: "host_observation", now_ms, observation}` events, validated with closed keys and ranges.
- Plugin policy: `set_babystep` needs `machine.movement`; the other four new intents need `machine.output`.
- Marlin (`M220/M221/M290`) and GRBL (real-time override bytes) adapters are NOT mapped (deferred).

### 10.12 Fixtures

`contracts/fixtures/runtime-v0.1.jsonl` gains 25 `op: "binding"` cases with ids prefixed `binding-w6-` (data scope, harness snapshot with
`screen.x = 3`; the harness snapshot has no `time` and no `machine`, so only machine-independent behavior is fixed here):

- Text helpers: `substr` basic, Unicode scalar positions, past-end, no length; `split` + `join`, member access `.1` of a split, `len(split)`,
  empty fields, empty text; `join` default separator; `contains` true/false; `lower`, `upper` (ASCII only).
- `??`: missing, chain, present, `0` and `''` kept, precedence versus `+`.
- Newline: `'a\nb'` yields a line feed and `len` 3.
- `error: "unknown"`: `split('abc', '')`, `substr('abc', -1)`, `sum(5)`.

Time, timers, text wrapping, layout, expander and machine behavior are covered by TypeScript tests `packages/core/src/test/076` to `079`
and `packages/machine/src/test/060`; no cross-implementation fixture format exists for them yet.

### 10.13 Notes for the C++ mirror and renderers

1. Port in this order: parser (`??`, member access, `time`), evaluator functions of 10.4, action `if`, new intents, timers and
   `next_deadline_ms`, screen `session_defaults`, `animate`, text and layout fields, then the expander additions (`{{= }}`, count
   loops, flags, per_item state, conditional emit, 48/16 limits). Keep `-ffp-contract=off`; `sum/avg` use sequential binary64.
2. Renderers MUST implement text wrapping, `\n`, `max_lines`, `ellipsis` and `text_align` exactly as the node's measurement port does
   (the layout was computed with those lines); a renderer without wrapping support must at least clip and break at `\n`.
3. Platform measurement ports receive `wrap` and `max_lines` and should return `lines` and `line_height`; ports that only return a
   single-line size keep working (the legacy path).
4. A host that sleeps must honor `next_deadline_ms`. Unknown/absent `time` in a snapshot is allowed.
5. Load `limits.max_animation_fps`, `max_timers`, `max_text_lines`; the registry loader accepts 48 parts and 16 state entries and
   the `per_item` state flag. Regenerate `component_registry.inc` with `bun run components:build` after registry edits.
6. `contracts/schema/screen.schema.json` was extended for the Wave 6 node/layout/action/intent/screen fields; the Marlin/GRBL override adapters and the C++ machine service remain open.

### 10.14 Known limitations

- No implicit minimum text size in flex (a long unwrapped text can still overflow its box); wrapping needs `wrap` on the node.
- Margins are ignored by non-wrapping round band layouts; there is no negative or `auto` margin. Child flex wrapping is specified in [flex-wrap-v0.1.md](flex-wrap-v0.1.md); wrapped round roots use the safe square, and wrapped groups honor margins inside their assigned band.
- Canvas `text` has no wrap or alignment; node-level `text_align` does not affect canvas text.
- Right-to-left text and bidirectional alignment are not defined.
- Animation re-renders the whole frame at the requested rate; no per-node dirty animation.

### Quarter-turn text captions

A `text` node can set `text_rotation` to `-90`, `0` or `90` degrees. A
quarter turn centers a single caption in the node's rectangle. The node's
height becomes the available line length. Its bounds, clipping and reading
order stay in screen coordinates. Give the node a narrow width and a height
that fits the caption along the side of the screen.

Automatic dimensions of a quarter-turn caption use its measured line height
as the width and its measured line length as the height. A button can set
`icon_stack: true` to center its asset above the label. Its automatic width
fits the larger of the icon and the measured label, with room on both sides. A button can also set
`text_rotation` to `-90` or `90`. Its upright 11 px icon leads the rotated
label in reading order, with a 4 px gap. The button's rectangle remains
the activation target. A rotated button uses this placement even when
`icon_stack` is set.

Packaged screens can opt into the shared short-display chrome with the
`smoothie-control:short-display-rail` extension. It takes an optional
package-relative Home target, an optional icon directory with a trailing
slash, a `machine_status` toggle and a `root` toggle. On a root screen
(`root: true`, the interface's home) that has no Back button, the rail shows
the screen's own footer actions (at most two) in place of Back and Home. At exactly 480 × 220 on rectangular
displays the engine adapts the matching authored layout at its existing
condition and density. Route aliases use the layout of their destination.
The Back and Stop controls keep their authored actions and guards.
