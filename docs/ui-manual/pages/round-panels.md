---
title: "Round panels and safe areas"
section: "Guides"
description: "A circular display needs a safe interaction region, not a rectangular crop."
permalink: /pages/round-panels/
---

<figure><img src="{{ '/assets/screenshots/design-material-esp-round-prepare.png' | relative_url }}" alt="Round Prepare page keeps Back and Home inside the interaction-safe region."><figcaption>Round Prepare page keeps Back and Home inside the interaction-safe region. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Safe square

For a circular viewport with diameter `d`, the default safe square has side `d / √2`. At 360 × 360, that is approximately 254.56 logical pixels, centered in the circle. Design interactive content for this square rather than placing buttons at the circle's corners.

![Circle, safe square and clipped corners]({{ '/assets/diagrams/round.svg' | relative_url }})

## Layout strategy

Use a compact heading, a scrollable content region and a fixed return row. Prefer one or two columns over four small controls. Numeric values need readable units, and icons need text when the action is ambiguous. A tiny preview preset is a geometry inspection tool; it does not establish finger-target ergonomics on hardware.

```yaml
variants:
  - shape: round
    priority: 100
    root:
      id: page
      kind: container
      layout: {direction: column, gap: 4, padding: 6}
      children:
        - {id: title, kind: text, text: Prepare}
        - id: body
          kind: container
          layout: {direction: column, grow: 1, min_height: 0, overflow: scroll}
          children:
            - {id: preheat, kind: button, text: Preheat, layout: {height: 44}}
```

## outer_circle is not an interaction escape hatch

`layout.outer_circle` can request outer geometry for appropriate presentation. Pointer hit testing still enforces the core's safe-area contract. Do not place essential interactive controls outside the safe square and expect them to work because a renderer can draw there.

## Verify on the actual target

Select the round preset, test every button and scroll route, then inspect real hardware for text rasterization, touch calibration, brightness and clipping. Browser circular clipping is visual geometry, not electrical or display-controller emulation.
