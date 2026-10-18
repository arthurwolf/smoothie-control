---
title: "Create a coherent panel style"
section: "Tutorials"
description: "Build a small token vocabulary and test it on the same interaction routes."
permalink: /pages/theme-tutorial/
---

## Start with complete tokens

Copy the complete theme in [Themes](../themes/) into your package. Add a title and metric text role, then choose background, surface, foreground and accent colors. Keep the six required color names. Set sound disabled while building a visual tutorial.

## Apply meaning consistently

Use `foreground: accent` for a page icon and selected emphasis, `foreground` for ordinary reading, and `error` for an explicit fault label. Use a large metric role for the main quantity, not every label. Keep secondary controls visually quieter than the primary next action.

```yaml
id: heading
kind: container
layout: {direction: row, gap: 8, align: center}
children:
  - id: heading_icon
    kind: icon
    asset: icons/tools.png
    layout: {width: 24, height: 24, shrink: 0}
    style: {foreground: accent, background: "#00000000"}
    a11y: {label: Preparation}
  - id: heading_text
    kind: text
    text: Prepare
    style: {text_role: title}
```

Include the icon's actual file record. A theme cannot create missing assets or add fonts that a platform does not have.

## Compare at useful sizes

Import once and select round, square, narrow portrait and desktop presets. Check the same Home → Prepare → Temperature → Home route in every style. The preview's Fit scale changes presentation size, not logical layout. At 100%, scroll inside the preview workspace when the logical panel is larger than the browser.

## Evaluate the result

A good style makes current context, important values and next actions easy to find. If every node uses the accent or a large font, the hierarchy disappears. If disabled controls are unreadable, the operator cannot learn why a route is unavailable. Keep textual reasons and visible focus.
