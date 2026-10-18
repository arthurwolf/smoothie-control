---
title: "Screen anatomy"
section: "Concepts"
description: "A document defines one screen; its root defines a component tree."
permalink: /pages/screen-anatomy/
---

<figure><img src="{{ '/assets/screenshots/design-light-720p-prepare.png' | relative_url }}" alt="A rendered Prepare screen: heading, icon, action grid, persistent navigation and contextual footer."><figcaption>A rendered Prepare screen: heading, icon, action grid, persistent navigation and contextual footer. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Four layers

![Screen document, component tree, layout and host responsibilities]({{ '/assets/diagrams/anatomy.svg' | relative_url }})

The screen document owns identity and lifecycle. Nodes own content, layout and events. The runtime evaluates bindings, selects a variant, measures and places nodes, then emits a render frame. A platform renderer consumes that frame; authored files do not manipulate DOM or LVGL objects.

```yaml
schema_version: "0.1"           # Format version: a string
id: preparation               # Logical screen identity
title: Prepare                # Human-readable metadata
initial_focus: preheat        # Must exist and be focusable in every variant
state_defaults: {target: 200}  # A new screen instance starts with these values
root:
  id: page
  kind: container
  layout: {direction: column, padding: 12, gap: 8}
  children:
    - id: preheat
      kind: button
      text: Preheat preset
      events:
        activate:
          - {kind: set_state, scope: session, key: nozzle_target, value: 200}
```

## Identity is behavior

Node IDs must be unique inside each tree. Stable IDs retain editor and binding identity when a display variant changes. Reusing an ID for a different control can reuse a draft or cached binding unexpectedly. Keep an ID's binding expression consistent across variants; change geometry and styling instead.

Screen `id` is metadata; navigation uses a package path such as `screens/prepare.yaml`. Two files with the same screen ID are poor authoring practice even though a navigation target is a path.

## Required and optional fields

`schema_version`, `id` and `root` are required. `title`, `theme`, `variants`, `initial_focus`, `state_defaults`, `on_enter`, `on_leave` and `extensions` are optional. Unknown ordinary fields are rejected. `extensions` is inert namespaced data; adding a field there does not add behavior to the runtime.

`source_locations` appears in decoded runtime objects for diagnostics. Do not put it in an authored document.

## Lifecycle

`on_enter` runs when a screen becomes visible, including a screen restored by Back. `on_leave` runs when leaving. A pushed screen can stay retained below the current screen; replace retires the previous screen. Owned asynchronous requests are canceled when their screen is retired, and late completions cannot update a different screen instance.

Avoid unconditional navigation in `on_enter`: it can form a load loop. Do not use lifecycle hooks to silently connect or actuate a machine. Use explicit operator actions and host authorization.

## A page pulled apart: components and structure

A page is a **document containing a tree**. The document gives the screen its identity and lifetime. Its `root` is the first visible node. Containers group children; leaves display information or accept input. The diagram below shows one six-node page three ways: pulled apart, as a parent–child tree, and assembled. Numbers identify the same nodes throughout, including the YAML.

<figure>
<img src="{{ '/assets/diagrams/exploded-page.svg' | relative_url }}" alt="Exploded six-node Workshop page: root page contains heading, readings row and ready button; readings contains caption and reading. Matching numbers connect the exploded planes, tree and assembled schematic.">
<figcaption>Explanatory schematic. The separated planes show containment, not runtime paint layers. Activate the illustration to enlarge it, or <a href="{{ '/assets/diagrams/exploded-page.svg' | relative_url }}">open the full-size vector diagram</a>.</figcaption>
</figure>

### Follow the six numbered parts

| Number | Node ID and kind | Parent | Responsibility |
| --- | --- | --- | --- |
| 1 | `page` · `container` | The document's `root` | Own the column, outside padding and gaps between its three children. |
| 2 | `heading` · `text` | `page` | Display “Workshop”; it has no children. |
| 3 | `readings` · `container` | `page` | Allocate a horizontal row for the caption and value. |
| 4 | `caption` · `text` | `readings` | Display the label “Target”. |
| 5 | `reading` · `value` | `readings` | Display the illustrative value `200`. This literal is not machine telemetry. |
| 6 | `ready` · `button` | `page` | Accept activation and change local screen state. |

There are two containers and four leaves. `children` creates parentage; indentation makes that parentage visible in YAML. `layout` configures a node's geometry, while `text` and `value` provide content. `events` attaches behavior to an input event. None of these property maps is another visual child.

### The same skeleton in YAML

This is a complete screen document. The comments match the diagram's numbers. The button sets a local boolean; a binding or later action can consume it. It does not connect to a machine or change a heater.

```yaml
schema_version: "0.1"
id: anatomy_example
title: Workshop
state_defaults:
  ready: false
root:
  id: page # 1
  kind: container
  layout:
    direction: column
    padding: 16
    gap: 12
  children:
    - id: heading # 2
      kind: text
      text: Workshop
      layout:
        height: 32
        shrink: 0
    - id: readings # 3
      kind: container
      layout:
        direction: row
        gap: 12
        height: 80
        shrink: 0
      children:
        - id: caption # 4
          kind: text
          text: Target
          layout:
            basis: 0
            grow: 1
        - id: reading # 5
          kind: value
          value: 200
          layout:
            basis: 0
            grow: 1
    - id: ready # 6
      kind: button
      text: Mark ready
      layout:
        height: 48
        shrink: 0
      events:
        activate:
          - kind: set_state
            scope: screen
            key: ready
            value: true
```

### Read structure before appearance

Start at `root`, then follow each `children` list. Here, `heading`, `readings` and `ready` are siblings in the outer column. Only `caption` and `reading` share the inner row. Changing the row's gap affects those two children; changing the outer gap affects the three siblings. Padding belongs to the containing node. See the [pixel budget diagram](../layout/#where-the-pixels-go) for the arithmetic behind this allocation.

The exploded planes are a teaching device. Ordinary nesting does not request absolute positioning, overlays or `z` order. The renderer receives the measured tree and paints the resulting geometry; it does not interpret this illustration as a screen definition.

All six kinds here are primitives. A library kind such as `chip` is an authored node that expands into a primitive subtree before layout. Its generated parts belong to that component instance; see the [component expansion diagram](../component-library/#from-one-authored-node-to-primitive-parts). Use the primitive skeleton to understand the structure, then use library components to reuse richer structures.
