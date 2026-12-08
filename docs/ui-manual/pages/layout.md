---
title: "Layout and measurement"
section: "Concepts"
description: "Use a portable flex subset, not CSS strings."
permalink: /pages/layout/
---

<figure><img src="{{ '/assets/screenshots/design-material-720p.png' | relative_url }}" alt="Desktop layout uses a navigation rail and a growing primary content region."><figcaption>Desktop layout uses a navigation rail and a growing primary content region. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## A row with a growing value

```yaml
id: reading
kind: container
layout: {direction: row, gap: 8, align: center, padding: 12}
children:
  - id: label
    kind: text
    text: Target
    layout: {width: 72, shrink: 0}
  - id: value
    kind: value
    value: 200
    layout: {basis: 0, grow: 1, min_width: 0}
  - id: edit
    kind: button
    text: Edit
    layout: {width: 64, height: 44, shrink: 0}
```

Numbers are logical pixels. A length can be a nonnegative number, `auto` or `{percent: 50}`. Do not write `50%`, `12px`, `calc(...)` or a CSS class name. Percentages are resolved against available space in the layout algorithm; use explicit parent constraints when predictable sizing matters.

![Row measurement and allocation]({{ '/assets/diagrams/flex.svg' | relative_url }})

## Main and cross axes

`direction: row` distributes width; column distributes height. `basis` is the starting main-axis size, `grow` allocates spare space, and `shrink` allows contraction. `align` controls the cross axis; `justify` controls main-axis remaining space. `gap` separates children; padding separates children from the parent boundary.

Use `basis: 0, grow: 1, min_width: 0` for a label/value region that must yield to fixed controls. Give essential touch controls a deliberate size and `shrink: 0`. A large intrinsic text width should not push a return button offscreen.

## Explore grow weights

<div class="lab" data-flex-lab>
<label>Available width <input name="width" type="range" min="40" max="100" value="100"></label>
<label>Gap <input name="gap" type="range" min="0" max="24" value="8"></label>
<div class="lab-output"><span>2 parts</span><span>1 part</span><span>1 part</span></div><output></output>
</div>

This is an explanatory CSS model of grow weights, not the canonical runtime. Verify the actual package in the panel preview; text measurement, snapping and clipping can differ.

## Wrapping and scrolling

Author panel lists as one continuous viewport. Keep Back, Cancel and Apply outside the list where practical. Physical focus must reach and reveal offscreen items, and returning from a detail view should restore the list context. A wizard can use separate screens for distinct decisions. Overflowing rows stay in the same list.

`layout.wrap: true` packs child widgets into multiple rows or columns; exact fits stay together, constraints apply before packing, and each line gets its own grow/shrink and alignment. See [child wrapping](../layout-additions/#wrapping-a-row-of-children) for sizing and round-display rules. `overflow: scroll` enables bounded scrolling of overflowing content; `clip` is the default containment behavior. A practical page has a fixed heading, a growing scroll body and a fixed footer, rather than scrolling the only Back button out of reach.

```yaml
layout: {direction: column, grow: 1, min_height: 0, overflow: scroll}
```

## Measurement and fonts

Text is measured by the host using theme text roles. Browser system fonts and embedded fonts can differ. Design for some spare width and test longer labels. Measurement generation changes invalidate layout; authored geometry is not a guarantee of pixel-identical targets.

## Complete layout fields

Direction; width/height/basis; grow/shrink; min/max width and height (pixels or `{percent: n}`); padding (one number or all four insets); margin; gap; align; justify; wrap; overflow; outer_circle; focus_order; and the positioning fields `position`, `top`, `right`, `bottom`, `left`, `z`, `overlay` and `aspect_ratio`. The newer fields and bindable sizes are described in [Layout additions](../layout-additions/). See [schema reference](../schema-reference/) for exact accepted enums and limits.


## Where the pixels go

<figure>
<img src="{{ '/assets/diagrams/layout-budget.svg' | relative_url }}" alt="A 360 pixel row decomposed into padding, fixed label, gap, growing value, gap, fixed Edit button and padding.">
<figcaption>Explanatory schematic; <a href="{{ '/assets/diagrams/layout-budget.svg' | relative_url }}">open the full-size vector diagram</a>. Activate the illustration for the image viewer.</figcaption>
</figure>

The row example above has a 360-pixel outer width. Its 12-pixel left and right padding consume 24 pixels; two 8-pixel gaps consume 16. The label reserves 72 pixels and Edit reserves 64, leaving **184 pixels** for the value. The illustration makes those allocations proportional.

| Region | Width | Why |
| --- | --- | --- |
| Outer padding | 12 + 12 | The row owns these insets. |
| Label | 72 | Fixed width with `shrink: 0`. |
| Two gaps | 8 + 8 | Three children create two spaces. |
| Value | 184 | `basis: 0` and `grow: 1` receive the remaining width. |
| Edit | 64 | Fixed width with `shrink: 0`. |

This arithmetic assumes the illustrated available width, no margins and no extra constraints. Minimums, maximums, wrapping and measured text can change the allocation. `min_width: 0` lets the value yield its width; it does not guarantee its text will fit. If fixed regions cannot fit on a narrower display, change the arrangement or variant rather than counting on the value to absorb a negative width. The [exploded page](../screen-anatomy/#a-page-pulled-apart-components-and-structure) shows which container owns each gap.
