---
title: "Progress"
section: "Components"
description: "Known and unknown progress."
permalink: /pages/component-progress/
---

<figure><img src="{{ '/assets/screenshots/design-cyberpunk-720p-printing.png' | relative_url }}" alt="The demo job advances explicit simulated milestones; this is not a live progress feed."><figcaption>The demo job advances explicit simulated milestones; this is not a live progress feed. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


<figure><img src="{{ '/assets/diagrams/component-progress.svg' | relative_url }}" alt="Illustrative anatomy of the progress component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: progress
kind: progress
value: 0.35
min: 0
max: 1
layout: {height: 12}
a11y: {label: Demonstration progress}
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

`min` defaults to 0 and `max` to 1; the upper bound must exceed the lower bound. A known value must be inside the range. A value binding may supply the current scalar.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

Null or a runtime value outside the range is unknown, not completed or empty. A declaration with an invalid literal range/value fails validation. There is no built-in time estimator or animation loop.

## Authoring recipe

In an illustrative tutorial, label progress as demonstration state and advance it only through explicit actions. For real work, use a host-provided job snapshot and retain delivery/failure distinctions.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
