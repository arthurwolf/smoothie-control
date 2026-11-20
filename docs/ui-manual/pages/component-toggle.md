---
title: "Toggle"
section: "Components"
description: "Boolean draft controls."
permalink: /pages/component-toggle/
---

<figure><img src="{{ '/assets/diagrams/component-toggle.svg' | relative_url }}" alt="Illustrative anatomy of the toggle component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: expert
kind: toggle
text: Expert options
value: false
layout: {height: 44}
a11y: {label: Show expert options}
events:
  change: []
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

A literal `value` must be boolean. Activation creates or commits a local draft; the committed value is available as `screen.draft_expert`. It does not automatically change a named settings key.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

Use `bindings.value` for an initial/read-through value, but remember a local draft can override displayed values in the instance. A change event is selected when the activated node has a draft.

## Authoring recipe

To reveal another node after committing, use `visible_when: screen.draft_expert == true`. A toggle is appropriate for a boolean preference, not a substitute for a confirmed machine start operation.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
