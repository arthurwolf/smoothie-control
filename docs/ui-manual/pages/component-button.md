---
title: "Button"
section: "Components"
description: "Explicit operator actions."
permalink: /pages/component-button/
---

<figure><img src="{{ '/assets/screenshots/design-material-esp-round-prepare.png' | relative_url }}" alt="Labelled icon buttons retain clear interaction names on a compact panel."><figcaption>Labelled icon buttons retain clear interaction names on a compact panel. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


<figure><img src="{{ '/assets/diagrams/component-button.svg' | relative_url }}" alt="Illustrative anatomy of the button component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: prepare
kind: button
text: Prepare
asset: icons/tools.png
layout: {height: 48, shrink: 0}
a11y: {label: Open preparation controls}
events:
  activate:
    - {kind: navigate, target: prepare.yaml, mode: push}
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

`text` is the visible label; optional `asset` adds a leading icon in the browser renderer. `events.activate` is the ordinary action list. Buttons cannot contain a children tree.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

Disabled and busy controls do not become permission grants. Put a reason in `a11y.disabled_reason` when a condition blocks interaction. Use readable text and a deliberate target size, especially with touch.

## Authoring recipe

Enter or Space can activate a focused button. A submit handler can be selected by Enter when declared. Avoid ambiguous labels such as OK for a machine operation; say exactly what the operation does.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
