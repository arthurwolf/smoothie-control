---
title: "Layout additions"
section: "Component library guides"
description: "Absolute and overlay positioning, margin, z order, percent limits, aspect ratio, bindable sizes and the deliberate non-CSS rules."
permalink: /pages/layout-additions/
---

These fields extend the portable flex subset described in [Layout and measurement](../layout/). They exist in both layout engines (TypeScript and C++) and are covered by the same fixtures. None of them is CSS: the engine computes every rectangle itself and hosts only paint it, so a field here is never passed to a browser stylesheet.

Text-specific layout (wrapping, `max_lines`, ellipsis, alignment) is on the text nodes themselves and is described under [Text wrapping](#text-wrapping) below.

## Margin

```yaml
layout: {margin: 8}
```

or with one value per side:

```yaml
layout: {margin: {top: 0, right: 12, bottom: 8, left: 12}}
```

`margin` is a number (all sides) or a mapping with all four of `top`, `right`, `bottom`, `left`. Margins sit outside the box. They add to the child's outer size on both axes, never collapse into a neighbour's, and count in line packing, `gap` and the free space that `justify` distributes.

- A margin on an absolutely positioned child is ignored.
- Non-wrapping round band layouts ignore margins. Wrapped groups use ordinary rectangular margin rules inside their assigned band or safe square.
- There is no negative margin and no `auto` margin. To push a child to the end use `grow` on a spacer or `justify: end`.

## Absolute positioning and insets

```yaml
- id: badge
  kind: container
  layout:
    position: absolute
    top: 4
    right: {percent: 5}
    width: 24
    height: 24
```

`position` is `relative` (default) or `absolute`. An absolute child is **removed from the flow**: it takes no part in the parent's main-axis sizing, auto-size measurement, alignment or `gap`. It is placed in the parent's *content box* (inside the padding) after the parent has been laid out:

- `top`, `right`, `bottom`, `left` are insets: a number of pixels or `{percent: n}` of the parent's size on that axis.
- With both opposite insets on an axis and an auto size, the child stretches between them.
- Otherwise a fixed `width`/`height` (or the child's natural size) is placed at the start inset, or at the end inset when only `right` or `bottom` is given. With no inset on an axis, the child sits at the start.
- Results are snapped to 1/64 px like every size.
- An absolute child is clipped to the parent's bounds and does not scroll with a scrolling parent.
- Insets on a node that is neither `position: absolute` nor `overlay: true` are `invalid_content`.

Typical uses are a badge in a corner of a card, a close button over an image, and a status chip floating over a graph.

## Overlay

```yaml
- id: menu
  kind: container
  layout: {overlay: true, top: 48, right: 8, width: 160}
```

`overlay: true` lifts the node and its subtree out of its parent and lays it out against the **outer safe rectangle** (the viewport minus safe insets, round-aware) after the main layout. Overlays are painted last and hit-tested first, in order of `z` and then discovery order (parents before nested overlays). Use it for menus, popovers, toasts and sheets that must escape a clipping or scrolling parent. `overlay` conflicts with `position: relative`.

It does not anchor to another node. Anchor positioning for overlays is not available yet; place the overlay with insets against the screen, or draw the dropdown inside its parent as an absolute child when it should follow that parent.

On round displays, absolute children of the root are laid out on the full viewport after the band rows, sorted by `z`.

## Z order

`z` is an integer. Among siblings it orders painting and hit testing: higher is on top. The sort is stable, so equal `z` keeps source order, and a tree with every `z` at 0 behaves exactly as before.

## Percent limits

`min_width`, `max_width`, `min_height` and `max_height` accept `{percent: 0..100}` as well as a number:

```yaml
layout: {max_width: {percent: 80}, min_height: 48}
```

A percent is of the parent's content size on that axis. Wrapping containers use the finite parent allocation as the budget even when their authored size is auto; child percentages resolve against that complete inner budget. Results are snapped. See [Wrapping a row of children](#wrapping-a-row-of-children) for allocation and remeasurement rules.

## Aspect ratio

`aspect_ratio` is width divided by height (above 0, at most 1024):

```yaml
layout: {width: {percent: 100}, aspect_ratio: 1.7778}
```

- With a definite `width`, `height = width / ratio`; with a definite `height`, `width = height * ratio`.
- With neither definite, the measured content width gives the height.
- With both definite, the ratio is ignored.
- A child whose main length is auto, with no `basis` and no `grow`, and whose cross size is stretched by the parent, takes its main size from the stretched cross size through the ratio.
- `min`/`max` limits apply afterwards.

An `svg` with a `view_box`, like an `image`, has its natural size and does not need an `aspect_ratio`.

## Bindable layout sizes

A layout size can follow data:

```yaml
bindings:
  basis: 'screen.sidebar == true ? "40%" : 0'
  gap: 'capabilities.compact == true ? 4 : 8'
```

The keys are `grow`, `shrink`, `basis`, `width`, `height`, `min_width`, `max_width`, `min_height`, `max_height` and `gap`. The expression is evaluated in the data scope. A finite number of at least 0 replaces the authored value in pixels (or weight, for `grow` and `shrink`); text of the form `NN%` or `NN.N%` is a percent. An unknown or invalid result **keeps the authored value** and raises no diagnostic, so the layout stays steady while a value is briefly missing.

## Rules that differ from CSS on purpose

1. `basis: 0` **without** `grow` is treated as `basis: auto`. CSS would collapse the child to zero main size, which in earlier versions produced invisible nodes. `basis: 0` with `grow` above 0 is unchanged and shares the free space by weight, which is the usual way to make a label/value region yield.
2. A container with `overflow: scroll` has `shrink` 0 as the default for its children on the scroll axis, so content scrolls instead of being squeezed. An explicit `shrink` on a child still wins.
3. Margins do not collapse.
4. Sizes are snapped to 1/64 px. Bounds constrain the continuous allocation before quantization; fractional bounds between grid points may differ from the final geometry by less than 1/64 px. Use multiples of 1/64 for exact limits.

## Wrapping a row of children

Use `layout: {direction: row, wrap: true, gap: 8}` to wrap **child widgets** into rows. A column wraps into columns. Node-level `wrap: word` instead wraps the text inside one widget.

Children are packed greedily in source order, using their measured size or `basis`, clamped to min/max, plus margins. An exact fit stays on the line; an oversized child starts a singleton line. Grow and shrink run independently inside each line **after** membership is fixed. A minimum wider than the container still overflows; wrapping is not a guarantee that every control fits.

`gap` separates both neighbouring children and neighbouring lines. `justify` distributes free main-axis space separately per line. `align` aligns children inside their line; automatic cross sizes stretch only to that line's height or width. Extra cross space stays after the last line. There is no `align-content`, reverse flow or separate row/column gap.

Percent sizes, basis and bounds use the complete inner container axis, never the remaining space on a line. For an automatic wrapping container, the finite parent allocation supplies the packing budget; min/max bounds apply before measuring its children. Intrinsic cross size sums the measured lines and gaps. Explicit dimensions override intrinsic dimensions. Wrapping descendants and wrapped text measure again after main allocation; percentage constraints still use the full parent inner axis. Assigned dimensions override authored sizes without applying their bounds a second time. Aspect ratios follow final allocated main sizes without feeding cross stretch back into membership.

Hidden children and absolute/overlay children occupy no flow space. `overflow: scroll` keeps the existing default child shrink of zero; `clip` defaults to shrink one. Unallocatable minimums overflow. Scroll extents use final rectangles and trailing margins, and offsets clamp again when visibility or viewport changes.

A wrapping root on a round display uses the inscribed safe square, including when the viewport normally uses chord bands. This gives every line a constant budget and keeps the root inside the circle. A wrapped group inside a non-wrapping chord root uses its assigned band. `outer_circle: true` explicitly opts into the full rectangle and circle clipping. Non-wrapping chord behavior is unchanged.

See the toolbar and macro-grid YAML examples in the source tree (`examples/flex-wrap/`) and the normative `contracts/spec/flex-wrap-v0.1.md` contract. The macro grid is a wrapping flow, not a table: the final line grows independently if its children have `grow`. Use explicit rows or `data_table` when columns must stay aligned.

## Text wrapping

Wrapping belongs to the text-bearing nodes, not to `layout`. On `text`, `button`, `value` and `toggle`:

| Field | Values | Meaning |
| --- | --- | --- |
| `wrap` | `true` or `"word"`, `"char"`, `false` or `"none"` | `word` breaks greedily at spaces and splits a word longer than the width; `char` breaks anywhere; `none` is one unbounded line. Absent keeps the legacy single measurement. |
| `max_lines` | 1 to 16 | The node never grows beyond `max_lines * line_height`. |
| `overflow` | `clip` (default), `ellipsis` | `ellipsis` replaces the end of the last visible line with `...`. |
| `text_align` | `start` (default), `center`, `end` | Alignment of every line in the node's content box. Right-to-left mirroring is not defined. |

A line feed in the text, or `\n` inside an expression literal, is a hard line break for every `wrap` value except `none`. The core asks the host to measure text at the available width, and the host renderer must break lines with the same algorithm it measured with, so the box is the same height that is painted. In a non-wrapping row, wrapping text is measured last at the width its siblings leave over; a child-wrapping row measures each child against the full inner budget. There is no implicit minimum text size: a long unwrapped word can still overflow its box. Canvas `text` has no wrapping or alignment.

## Round displays

Round layouts place content in chord bands, the default for round viewports in both cores. Absolute and overlay children are laid out after the bands against the full viewport or the safe rectangle. `margin` is ignored in bands. See [Round panels](../round-panels/).
