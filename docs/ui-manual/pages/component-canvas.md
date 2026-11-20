---
title: "Canvas"
section: "Components"
description: "Themed drawing primitives."
permalink: /pages/component-canvas/
---

<figure><img src="{{ '/assets/diagrams/component-canvas.svg' | relative_url }}" alt="Illustrative anatomy of the canvas component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: crosshair
kind: canvas
layout: {width: 120, height: 120}
a11y: {label: Illustrative alignment crosshair}
draw:
  - {kind: circle, x: 60, y: 60, radius: 42, color: accent}
  - kind: line
    points: [{x: 18, y: 60}, {x: 102, y: 60}]
    color: foreground
    width: 1
  - kind: line
    points: [{x: 60, y: 18}, {x: 60, y: 102}]
    color: foreground
    width: 1
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

Canvas accepts a bounded `draw` sequence of rect, rounded_rect, line, polyline, polygon, circle, arc, ring, ellipse, triangle, gradient_rect, path, text, image, group and repeat items. Coordinates are local drawing geometry (optionally scaled by a `view_box`); colors can resolve theme tokens; any field may be an expression. It is not a JavaScript canvas context. The complete vocabulary is in the [Canvas draw reference](../canvas/).

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

Canvas is focusable in the core. Give it an accessible label. Besides `activate`, a canvas accepts `press`, `drag`, `release` and `adjust` events whose actions can read the pointer position (see [Canvas draw reference](../canvas/#pointer-events)). Use events only when the whole canvas has an understandable action. A drawn rectangle is not a separate interactive node.

## Authoring recipe

Use `icon` for ordinary symbols and `image` for raster illustrations. Canvas is for simple diagrams and instrument graphics. See the complete drawing reference for required fields and limitations.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
