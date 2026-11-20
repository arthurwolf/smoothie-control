---
title: "Container"
section: "Components"
description: "Group and arrange children."
permalink: /pages/component-container/
---

<figure><img src="{{ '/assets/diagrams/component-container.svg' | relative_url }}" alt="Illustrative anatomy of the container component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: toolbar
kind: container
layout: {direction: row, padding: 8, gap: 8, align: center}
children:
  - {id: title, kind: text, text: Prepare, layout: {grow: 1}}
  - {id: home, kind: button, text: Home, layout: {width: 64, height: 44}}
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

`children` is a sequence of nodes. A container has no text or asset field. Put visual content in children. Its style background creates a panel surface; its layout arranges its children.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

A disabled container disables descendant interactions. A hidden container removes its entire subtree from layout. For a scroll body use `grow: 1`, `min_height: 0` and `overflow: scroll`; keep the footer outside that body.

## Authoring recipe

Changing `direction` changes the main axis. Use a column for a compact panel and a row for a desktop toolbar. Set explicit control heights rather than relying on a text label to create a comfortable target.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
