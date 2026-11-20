---
title: "Number input"
section: "Components"
description: "Bounded numeric editing."
permalink: /pages/component-number_input/
---

<figure><img src="{{ '/assets/screenshots/design-material-720p-temperature.png' | relative_url }}" alt="Actual browser number editors in the printer package; no machine commands are sent."><figcaption>Actual browser number editors in the printer package; no machine commands are sent. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


<figure><img src="{{ '/assets/diagrams/component-number_input.svg' | relative_url }}" alt="Illustrative anatomy of the number_input component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: target
kind: number_input
value: 200
min: 0
max: 250
step: 1
layout: {height: 48}
a11y: {label: Draft nozzle target in degrees Celsius}
events:
  submit: []
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

`value` must be numeric. `min` and `max` constrain committed values; `step` must be positive. The bounds in this example are demonstration bounds, not a machine safety recommendation.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

Typing creates a text draft. Enter validates and commits it; composition must finish first. The core publishes `screen.draft_target` on a successful activation. An invalid number retains an error instead of sending a plausible repaired value.

## Authoring recipe

Arrows/encoder adjustment and typing are input routes with different draft stages. Use a dedicated Apply workflow or plugin/host service when transferring a committed setting to a real machine; a literal YAML action cannot interpolate the draft.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
