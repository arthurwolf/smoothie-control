---
title: "Canvas draw reference"
section: "Reference"
description: "Every draw item, field, color word, transform and pointer event of the canvas and svg nodes."
permalink: /pages/canvas/
---

A `canvas` node holds a **draw list**: an ordered list of items that the core turns into a bounded list of output shapes (`rect`, `circle`, `ring`, `arc`, `triangle`, `line`, `polyline`, `text`, `image`, `gradient_rect`, `ellipse` and similar) in node-local pixels. Both cores run the same evaluator, so both hosts get the same shapes; each host only paints them. Fonts and rasterisers differ, geometry does not. The [svg component](../svg/) lowers into the same output and shares everything below except the markup subset.

A draw list is not a JavaScript canvas context. There is no state machine of current path, no `save`/`restore`, and no pixel read-back.

## Node fields

| Field | Meaning |
| --- | --- |
| `draw` | The draw list. Up to `max_draw_primitives` (4096) items in total, counting items inside groups and repeats. |
| `view_box` | `[x, y, width, height]`, width and height above 0. Draw coordinates are then in view-box units instead of pixels. |
| `fit` | How the view box maps to the node box: `meet` (default, uniform scale, centred), `slice` (uniform, fills and crops), `stretch` (each axis independently), `none` (translate only). |
| `events` | `press`, `drag`, `release`, `adjust`, `activate`. See [Pointer events](#pointer-events). |
| `animate` | `{fps: 1..60}` re-evaluates the list on a schedule. See [Timers, animation and the time root](../timers-animation/). |

The usual common fields (`id`, `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `extensions`) apply. Give a canvas an `a11y.label`; its shapes are not separate accessible objects.

Pointer coordinates are always node-local pixels, never view-box units. Inside a view box, convert them with `pointer.u` and `pointer.v` (0..1 across the node) and scale yourself.

## Item kinds

Every item is a mapping with a `kind` and the fields below. Unknown kinds are `invalid_content`; unknown fields are `unknown_field`; missing required fields are `invalid_content`. All are located by a pointer such as `draw[3].radius`.

| Kind | Required | Optional |
| --- | --- | --- |
| `rect` | `x` `y` `width` `height` | the fill options |
| `rounded_rect` | `x` `y` `width` `height` | `radius` and the fill options |
| `line`, `polyline` | `points` (2 or more) | `width` (alias of `stroke_width`), `color`, `stroke`, `stroke_width`, `opacity`, `dash`, `cap`, `join` |
| `polygon` | `points` (3 or more) | the fill options |
| `triangle` | `points` (exactly 3) | the fill options |
| `circle` | `x` `y` `radius` | the fill options |
| `ellipse` | `x` `y` `rx` `ry` | the fill options |
| `arc` | `x` `y` `radius` `start_angle` `end_angle` | the fill options. Filled, it is a pie slice. |
| `ring` | `x` `y` `radius` `thickness` | `start_angle` (default 0), `end_angle` (default 360), the fill options |
| `path` | `d` | the fill options. `d` is SVG path data or an expression that produces it. |
| `text` | `x` `y` `text` | `text_role`, `color`, `fill`, `anchor`, `baseline`, `opacity` |
| `image` | `x` `y` `width` `height` `asset` | `opacity` |
| `gradient_rect` | `x` `y` `width` `height` `from` `to` | `direction` (`horizontal` default, `vertical`), `opacity` |
| `group` | `draw` | `transform`, `clip`, `opacity` |
| `repeat` | `count` `items` | `var` (`i`, `j` or `k`) |

Every item also accepts `if`.

**The fill options** are `color`, `fill`, `stroke`, `stroke_width` (default 1), `opacity`, `dash`, `cap`, `join`.

### Points

`points` is a list of mappings with exactly the keys `x` and `y`. Each coordinate may be an `=` expression.

```yaml
- kind: polyline
  points: [{x: 4, y: 40}, {x: 30, y: 12}, {x: "=w - 4", y: 20}]
  stroke: accent
  width: 2
```

A pair such as `[4, 40]` is not accepted. `line` takes any number of points from 2; `polyline` and `line` never fill.

### Angles

Angles are in **degrees**, measured clockwise from the positive x axis in screen space (0 is three o'clock, 90 is six o'clock, 270 is twelve o'clock). A sweep from `start_angle` to `end_angle` runs clockwise. A negative sweep is wrapped to the equivalent positive one, and a difference of 360 or more draws the full circle. `ring` without angles is a full ring; its `thickness` is capped at the radius.

### Stroke style

| Field | Values |
| --- | --- |
| `stroke_width` | Non-negative number, default 1. |
| `dash` | `[on, off]`, with on above 0 and off 0 or more, in the same units as the coordinates. |
| `cap` | `butt` (default), `round`, `square`. |
| `join` | `miter` (default), `round`, `bevel`. |

On the ESP32 panel joins other than round are not reproduced; see [Browser and ESP32 differences](../host-differences/).

### Which of `color`, `fill`, `stroke` applies

- Solid shapes (`rect`, `rounded_rect`, `circle`, `ellipse`, `arc`, `ring`, `polygon`, `triangle`, `path`) fill with `fill`, else with the older `color`. When neither `fill` nor `stroke` is given they fill with the node's foreground. Add `stroke` to get an outline; set `fill: none` to get an outline only.
- `line` and `polyline` stroke with `stroke`, else `color`.
- `text` uses `fill`, else `color`, else the node foreground.
- `opacity` multiplies with the opacity of the groups around the item and is folded into the alpha byte. There is no layer compositing, so overlapping translucent shapes blend shape by shape.

### Color words

A color field accepts:

- `#rrggbb` or `#rrggbbaa`. The 3-digit `#rgb` form is rejected in a draw list (the [svg parser](../svg/) does accept it).
- A theme color token such as `accent`, `foreground`, `surface`, `error`, `disabled`, or an optional token with its fallback. See [Themes](../themes/).
- `current`, the node's resolved foreground.
- `none`, which turns that fill or stroke off.
- `part:<name>`, `part:<name>.background`, `part:<name>.foreground`, `part:<name>.border_color`: the resolved style of a part of the enclosing library component. This is how a theme recolors a needle or a chart line inside a component. It is meaningful only inside a component's expansion; elsewhere it is an unknown part color and the item is dropped with a diagnostic.
- An `=` expression that produces any of the above, for example `=ramp('heat', machine.temperatures.hotend.value / 300)`.

### Text

```yaml
- {kind: text, x: "=w / 2", y: "=h / 2", text: "=fmt(machine.axes.x.value, 1)", anchor: middle, baseline: middle, text_role: metric, fill: foreground}
```

`anchor` is `start` (default), `middle` or `end` and positions the text horizontally around `x`. `baseline` is `top`, `middle`, `bottom` or `alphabetic` and positions it around `y`. `text_role` names a text role of the theme; the font size comes from the role, not from a field. Rotation and scale of an enclosing group are ignored for text: text is always upright at the transformed anchor point. Canvas text has no wrapping, alignment inside a box or ellipsis; use a `text` node for that. A text item whose anchor falls outside the active clip is dropped.

### Image

`asset` is a normalised content path to a declared package asset, like the `image` primitive. It is drawn into the transformed bounding box of the rectangle; rotated images use their bounding box.

### Gradient

`gradient_rect` blends `from` to `to` along `direction`. An axis-aligned, unclipped gradient is emitted as one native gradient; any other case is emitted as 16 flat slices, so a very small gradient can look banded.

### Path data

`d` follows SVG path syntax: move, line, horizontal, vertical, cubic and quadratic curves (with smooth variants), elliptical arcs and close, in absolute or relative form. Static strings are validated when the screen is decoded, so a typo is a located error rather than a blank shape; an expression result is validated when it is evaluated. Limits: `max_path_segments` 512 and `max_flattened_points` 2048. Fills are per sub-path without holes, so draw a ring as a `ring`, not as a path with an inner contour.

## Groups, transforms and clips

```yaml
- kind: group
  transform: {translate: ["=w / 2", "=h / 2"], rotate: "=screen.angle ?? 0", scale: 1}
  clip: {x: -40, y: -40, width: 80, height: 40}
  opacity: 0.8
  draw:
    - {kind: line, points: [{x: 0, y: 0}, {x: 0, y: -36}], stroke: error, width: 3, cap: round}
```

- `transform` keys are `translate` (`[x, y]`), `rotate` (degrees, clockwise) and `scale` (one number or `[sx, sy]`). They apply in the order translate, then rotate, then scale (matrix `T*R*S`), so the group's children are scaled and rotated about the translated origin.
- Scale components must be above 0; reflection and skew cannot be expressed.
- `clip` is a rectangle in the group's own coordinates (after the transform). Clips nest by intersection. Shapes that straddle a clip edge are cut by the evaluator; text and images are kept or dropped whole.
- Groups nest to `max_group_depth` (8). Deeper nesting is a decode error.

## Repeat and the local identifiers

`repeat` draws its `items` `count` times. Inside, the variable named by `var` (default `i`) holds the index from 0, and `n` holds the count. Nest repeats with `var: j` and `var: k`, otherwise the inner loop hides `i`.

```yaml
- kind: repeat
  count: 12
  var: i
  items:
    - kind: group
      transform: {translate: ["=w / 2", "=h / 2"], rotate: "=i * 30"}
      draw:
        - {kind: line, points: [{x: 0, y: -44}, {x: 0, y: -40}], stroke: foreground, width: "=i % 3 == 0 ? 2 : 1"}
```

A literal `count` must be an integer from 0 to `max_repeat_count` (512). An expression count above that is clamped with a `limit_exceeded` diagnostic. Total output is bounded regardless: after 4096 output shapes (`max_draw_primitives`) evaluation stops, one `limit_exceeded` diagnostic is recorded and the shapes already produced stay.

## Expressions in draw fields

Any numeric, text or color field may be a string starting with `=`. The expression is parsed when the screen is decoded, so a syntax error is a located decode error. It is evaluated each time the canvas is rebuilt, in the **draw scope**:

- identifiers `w` and `h`: the view-box size when there is a `view_box`, otherwise the node size in pixels;
- `i`, `j`, `k` and `n` inside `repeat`;
- the roots `screen`, `session`, `machine`, `capabilities`, `time`, `theme` and `component`;
- every function of the [expression reference](../expressions/), including the color functions.

A string that must start with `=` as plain text is written with `concat("=", ...)`.

`if` accepts a boolean, a number (0 skips) or an `=` expression. A false or unknown `if` skips the item; an unknown `if` also records an `unknown_value` diagnostic.

**Unknown never becomes zero.** If any field of an item evaluates to unknown (a missing machine value, a bad lookup), the item is left out, a diagnostic `unknown_value` with the path `<node id>.draw[n].<field>` is recorded (at most 16 per node), and the canvas is marked unknown for accessibility. Design the list so a missing value shows a hatch or `--` through an `if` branch rather than a misleading full gauge.

An evaluation is charged against `max_draw_operations` (262144) and, per expression, `max_binding_operations`. Exceeding the budget stops evaluation with a `limit_exceeded` diagnostic.

### Snapping

Output coordinates are rounded to 1/64 of a pixel with `floor(x * 64 + 0.5) / 64` when a shape is emitted, in node-local pixels. Rounding happens once at emission, not between expressions, so intermediate arithmetic keeps full precision. Both cores use the same trigonometry (fixed series, no `libm`) so the numbers match to the last bit.

## A complete example: a temperature dial

```yaml
id: hotend_dial
kind: canvas
layout: {width: 120, height: 120}
view_box: [0, 0, 100, 100]
a11y: {label: Hotend temperature dial}
draw:
  - {kind: ring, x: 50, y: 50, radius: 44, thickness: 8, start_angle: 135, end_angle: 405, color: disabled}
  - kind: ring
    x: 50
    y: 50
    radius: 44
    thickness: 8
    start_angle: 135
    end_angle: "=135 + 270 * clamp(machine.temperatures.T.value / 300, 0, 1)"
    color: "=ramp('heat', machine.temperatures.T.value / 300)"
  - kind: text
    x: 50
    y: 50
    anchor: middle
    baseline: middle
    text_role: metric
    text: "=fmt(machine.temperatures.T.value, 0)"
    color: foreground
  - kind: text
    x: 50
    y: 50
    anchor: middle
    baseline: middle
    text: "--"
    color: disabled
    if: "=(machine.temperatures.T.value ?? -1) < 0"
```

`T` is the Smoothie hotend id in the machine snapshot; ids come from the machine profile, so check yours. When the hotend value is unknown, the coloured ring and the number are dropped (unknown propagates) and only the grey track and the dash remain, because the last item's `if` uses `??` to test for absence. See [Unknown values](../expressions/#unknown-values). The dial is an illustration of the vocabulary; it is bound to live machine data only when a machine is connected.

## Pointer events

A `canvas` (and an `svg` that declares at least one event) accepts these events under `events`:

| Event | When it runs |
| --- | --- |
| `press` | The pointer goes down on the topmost enabled interactive node. The node captures the pointer. |
| `drag` | Every pointer move while captured, even outside the node box. `pointer.x`/`pointer.y` may lie outside; `pointer.u`/`pointer.v` are clamped to 0..1. |
| `release` | The pointer goes up, or is cancelled (then at the last known position). The capture ends. |
| `adjust` | A step or encoder turn on the focused node. `delta` is the signed step count. |
| `activate` | A tap (released within 600 ms of the press, on the same target, without having moved more than 8 logical pixels) or the keyboard activate key on the focused node. |

A movement of more than 8 logical pixels in either axis marks the gesture as a drag and suppresses the tap `activate`. A `canvas` is always hit-testable and focusable. An `svg` is focusable and hit-testable only when it declares at least one event; a plain svg is inert.

Action values may be expressions in the **event scope**. In that scope the roots are `screen`, `session`, `machine`, `capabilities`, `time` and `pointer`; the identifiers are `w`, `h` (node size) and `delta` (for `adjust`). The pointer record has `x`, `y` (pixels), `u`, `v` (0..1), `dx`, `dy` (movement since the previous event of the gesture) and `pressed`. It exists only while a press, drag or release is being dispatched.

```yaml
id: level
kind: canvas
layout: {width: 200, height: 24}
a11y: {label: Target temperature slider}
events:
  press:
    - {kind: set_state, scope: screen, key: target, value: {expr: "round(pointer.u * 300)"}}
  drag:
    - {kind: set_state, scope: screen, key: target, value: {expr: "round(pointer.u * 300)"}}
  adjust:
    - {kind: set_state, scope: screen, key: target, value: {expr: "clamp((screen.target ?? 0) + delta * 5, 0, 300)"}}
draw:
  - {kind: rounded_rect, x: 0, y: 8, width: "=w", height: 8, radius: 4, color: disabled}
  - {kind: rounded_rect, x: 0, y: 8, width: "=w * clamp((screen.target ?? 0) / 300, 0, 1)", height: 8, radius: 4, color: accent}
```

The wrapper form is `{expr: "..."}` and is accepted for `set_state.value` and for the numeric and text fields of the machine intents; the full list is in [Actions](../actions/). An action whose `{expr}` is unknown or of the wrong type is skipped with a diagnostic while the other actions of the event still run. Every action also accepts an `if` expression in the same scope. Actions that change a machine still go through the host authorization port; a canvas can compute a jog distance but can never skip the permission check.

## Limits at a glance

| Limit | Default | What it bounds |
| --- | --- | --- |
| `max_draw_primitives` | 4096 | Items in a draw list, and output shapes after evaluation. |
| `max_draw_operations` | 262144 | Evaluation work per rebuild. |
| `max_group_depth` | 8 | Nested groups and repeats. |
| `max_repeat_count` | 512 | Iterations of one `repeat`. |
| `max_path_segments` | 512 | Segments of one path. |
| `max_flattened_points` | 2048 | Points after curves are flattened. |
| `max_animation_fps` | 10 core default; 20 in the browser and firmware builds | The rate at which `animate` can rebuild. |

## Portable limits

- Verify arcs, text baselines and image scaling on the intended native renderer before claiming pixel parity; the shapes are identical but the rasterisers are not.
- The ESP32 renderer cannot draw SVG paths, polygons, dashes, group transforms or per-shape opacity directly; the core lowers them to simple shapes first. Same-colour triangles may show seams. See [Browser and ESP32 differences](../host-differences/).
- Animation re-renders the whole canvas on each frame. A dirty-region repaint on the ESP32 reduces the cost only for consecutive frames of the same screen.
