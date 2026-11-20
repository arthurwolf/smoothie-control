---
title: "Icon"
section: "Components"
description: "Reusable monochrome symbols."
permalink: /pages/component-icon/
---

<figure><img src="{{ '/assets/screenshots/design-light-720p-prepare.png' | relative_url }}" alt="Tabler alpha masks on a page heading and labelled action buttons."><figcaption>Tabler alpha masks on a page heading and labelled action buttons. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


<figure><img src="{{ '/assets/diagrams/component-icon.svg' | relative_url }}" alt="Illustrative anatomy of the icon component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: printer_mark
kind: icon
asset: icons/printer.png
layout: {width: 28, height: 28, shrink: 0}
style: {foreground: accent, background: "#00000000"}
a11y: {label: Printer}
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

The built-in icon component uses a raster asset. The browser renderer treats its alpha channel as a mask and fills it with the resolved foreground color. Keep the background transparent so the page shows through.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

The curated Tabler 3.49.0 set includes printer, motion, thermometer, files, tools, laser-like focus and navigation symbols. The catalogue includes exact packaged names and the MIT attribution. Native tint behavior is a separate platform integration detail; verify the target renderer.

## Authoring recipe

Use 24–32 logical pixels for ordinary page icons and a fixed box with `shrink: 0`. Keep text beside uncertain symbols. To add a button icon use `button.asset`, not a nested image child; buttons do not accept children.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
