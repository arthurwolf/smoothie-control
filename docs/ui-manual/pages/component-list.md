---
title: "List"
section: "Components"
description: "Bounded selectable lists."
permalink: /pages/component-list/
---

<figure><img src="{{ '/assets/diagrams/component-list.svg' | relative_url }}" alt="Illustrative anatomy of the list component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: files
kind: list
window_size: 8
selected_key: bracket
items:
  - {key: bracket, text: Bracket.gcode}
  - {key: enclosure, text: Enclosure.gcode}
layout: {height: 180, overflow: scroll}
a11y: {label: Illustrative files}
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

Each item has a unique string `key`, text and optional inert `value`. `selected_key` names an item; `window_start` and `window_size` bound the rendered window. Lists may also contain authored children.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

The runtime keeps the selected item inside the visible window. Selection creates a draft key; activation commits `screen.draft_files`. A list item does not have its own action mapping in this schema.

## Authoring recipe

For a small menu with distinct routes, individual buttons are clearer than a list plus unsupported item actions. Dynamic directory enumeration belongs to a host/plugin workflow; do not assume `items` is a bindable property.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
