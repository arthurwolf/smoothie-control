---
title: "The svg component"
section: "Component library guides"
description: "Which SVG markup the svg node accepts, how it is lowered to the shared draw list, and what is rejected."
permalink: /pages/svg/
---

The `svg` primitive lets you paste small SVG markup from a drawing tool instead of writing a [draw list](../canvas/) by hand. It is **not a browser SVG renderer**. The core parses a small, fixed subset of SVG when the screen is decoded, turns it into the same draw items a `canvas` uses, and discards the markup. From then on the node is a canvas that cannot be bound: the same two cores evaluate it, the same renderers paint it, and the ESP32 needs no SVG support at all.

Anything outside the subset is **rejected with a located error**, never ignored, so a design that looks right in a drawing tool cannot silently lose a gradient on the panel.

## Two ways to write the node

An `svg` node takes exactly one of `markup` or `draw`. It needs one of them.

```yaml
id: spool
kind: svg
layout: {width: 48, height: 48}
a11y: {label: Filament spool}
markup: |-
  <svg viewBox="0 0 48 48">
    <circle cx="24" cy="24" r="20" fill="token:accent"/>
    <circle cx="24" cy="24" r="6" fill="token:background"/>
    <path d="M24 4 A20 20 0 0 1 44 24" fill="none" stroke="currentColor" stroke-width="2"/>
  </svg>
```

- With `markup`, the `view_box` and `fit` of the node come from the markup. Authoring `view_box` or `fit` next to `markup` is an error.
- With `draw`, the node is a canvas-style draw list and you can write `view_box` and `fit` yourself. The point of using `svg` instead of `canvas` then is only the different default sizing described below.
- The markup string is limited to 16384 bytes (`max_svg_bytes`) and nesting to 32 levels.
- The decoder keeps the generated draw list and drops the markup text. Reading the node back yields shapes, not your SVG.

## Size and position

An svg with a view box has the **natural size** of the view box's width and height. Without `layout.width`/`layout.height`, it takes that size in the flex layout; with them, `preserveAspectRatio` decides how the box maps onto the node box. The layout engine is the same as for every other node; nothing here uses browser layout.

Pointer coordinates of events are node-local pixels, as for a canvas.

## Events and focus

A plain svg is inert: it is not hit-tested and not focusable. As soon as it declares at least one of `press`, `drag`, `release`, `adjust` or `activate` under `events`, it becomes interactive and behaves like a canvas for pointer capture, drag threshold and keyboard activation. Give an interactive svg an `a11y.label`. The event actions can use `{expr}` values; see [Canvas draw reference](../canvas/#pointer-events).

Because markup is fixed at decode time, an svg cannot show a live value. Use a `canvas`, or put `draw` items with `=` expressions on the svg node, when the picture must change.

## Supported elements

| Element | Notes |
| --- | --- |
| `svg` (root only) | Attributes `viewBox`, `width`, `height`, `preserveAspectRatio`. Nested `<svg>` is rejected. |
| `g` | Groups, with `transform`, `opacity` and the style attributes, which are inherited by children. |
| `rect` | `x y width height rx ry`. A non-zero `rx` or `ry` makes a rounded rect. Negative sizes are rejected. |
| `circle` | `cx cy r`. |
| `ellipse` | `cx cy rx ry`. |
| `line` | `x1 y1 x2 y2`. |
| `polyline`, `polygon` | `points`. |
| `path` | `d`, subject to `max_path_segments` (512) and `max_flattened_points` (2048). |
| `text` | `x y`, plain character data only. Drawn with the alphabetic baseline. |
| `title`, `desc` | Accepted and ignored. Use `a11y.label` for the accessible name. |

## Supported attributes

| Attribute | Accepted values |
| --- | --- |
| `fill`, `stroke` | A color (below) or `none`. Default `fill` is the theme foreground, not SVG black. |
| `stroke-width` | A number or a number with `px`. |
| `fill-opacity`, `stroke-opacity`, `opacity` | A number 0..1. |
| `stroke-linecap` | `butt`, `round`, `square`. |
| `stroke-linejoin` | `miter`, `round`, `bevel`. |
| `stroke-dasharray` | `none`, one value, or two values (on, off). Longer lists are rejected. |
| `fill-rule` | `nonzero` only. `evenodd` is rejected. |
| `transform` | A list of `translate(x [y])`, `scale(s [sy])`, `rotate(a)` or `rotate(a cx cy)` (degrees), and `matrix(a b c d e f)` without skew or reflection. |
| `text-anchor` | `start`, `middle`, `end`. |
| `data-role` | On `text`: the name of a theme text role. This is how you choose the font size, since `font-size` is not supported. |

Numbers are plain decimals or a decimal followed by `px`. Percentages, `em`, `pt`, `mm` and any other unit are rejected.

`viewBox` is four numbers (width and height above 0). Without it, `width` and `height` on the root define the box. `preserveAspectRatio` accepts `none` (stretch) or `xMidYMid` with `meet` (default) or `slice`; other alignments are rejected.

### Colors

| Form | Meaning |
| --- | --- |
| `#rgb`, `#rrggbb`, `#rrggbbaa` | Literal color. The 3-digit form is accepted here (the draw list itself requires 6 or 8 digits, so the parser expands it). |
| `none` | Off. |
| `currentColor` | The node's resolved foreground, so the icon follows the theme and the disabled state. |
| `token:name` | A theme color token, for example `token:accent`, `token:error`, `token:on_accent`. This is the SVG-side spelling of a theme token. |

Named CSS colors (`red`), `rgb(...)`, `hsl(...)` and `url(#...)` are rejected. Prefer `token:` and `currentColor` so the drawing follows light, Material, cyberpunk and blueprint themes without edits.

### Attributes that are ignored on purpose

`id`, `class`, `xmlns`, `version`, `xml:space`, `stroke-miterlimit`, `clip-rule`, `role`, `focusable`, `data-name` and every `aria-*` attribute are accepted and have no effect, so exports from common tools load without hand-editing. Any other attribute is rejected as unsupported.

## What is not supported

Each of these is rejected with a message and the 1-based line and column in your markup:

- `image`, `use`, `symbol`, `defs`, `marker`, `pattern` and every external reference (`href`, `xlink:` attributes, namespaces other than the default).
- `linearGradient` and `radialGradient`. Use a `gradient_rect` draw item in a canvas.
- `clipPath` and `mask`. Use a group `clip` in a canvas.
- `filter`, blurs and shadows. No renderer has them.
- `style` elements and the `style=` attribute, so there is no CSS.
- `script`, `foreignObject`, `a`, `switch`.
- `animate`, `set`, `animateTransform`. Use [timers and `animate`](../timers-animation/) on the node instead.
- `tspan`, text on a path, `font-size`, `font-family`. Text is one line with a theme text role.
- `evenodd` fill rule, `stroke-miterlimit`, skew and reflection transforms.
- Nested `<svg>`, depth over 32, markup over 16384 bytes, a `DOCTYPE`, CDATA, and unknown entities. Supported entities are `&amp; &lt; &gt; &quot; &apos; &#N; &#xN;`.
- Text content that starts with `=` (it would be read as a draw expression).


## Converting an existing drawing

1. Export plain SVG from the tool. Choose "presentation attributes", not "inline style" or CSS classes.
2. Convert text to the `text` element with `data-role`, or leave it out and draw a `text` node next to the svg so it follows the theme font.
3. Replace gradients with a `gradient_rect` canvas item or flat colors.
4. Replace literal colors with `token:` names and `currentColor` where the picture should theme.
5. Paste into `markup: |-`. Fix the first reported line and column, then repeat; the parser reports one problem at a time.

Prefer `icon` for ordinary symbols (it uses a bundled icon asset) and `svg` for small illustrations that must recolor with the theme.

## Host notes

Both hosts draw the lowered shapes. The ESP32 panel receives only simple shapes: it never sees paths, polygons or dashes. Dashes and rounded stroke joins are lowered by the core. Same-color triangle batches may show faint seams on the panel, and miter joins are drawn round. See [Browser and ESP32 differences](../host-differences/).
