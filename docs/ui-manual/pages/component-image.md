---
title: "Image"
section: "Components"
description: "Raster illustrations."
permalink: /pages/component-image/
---

<figure><img src="{{ '/assets/diagrams/component-image.svg' | relative_url }}" alt="Illustrative anatomy of the image component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: diagram
kind: image
asset: images/toolhead.png
layout: {width: 128, height: 96, shrink: 0}
a11y: {label: Toolhead viewed from the front}
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

`asset` is a package-root-relative inventoried path. Give meaningful illustrations a label. An image is rendered as raster content; it is not an executable SVG or a remote URL.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

The current browser pre-decode header guard admits PNG, JPEG and GIF. Although its media-type allowlist also names WebP/AVIF, their headers are not yet admitted, so those formats currently fail. Native support differs; PNG is the portable choice for these examples. Keep dimensions and decoded memory small.

## Authoring recipe

An asset cannot be loaded merely because a filename exists: the selected interface's folder must contain the file and it must decode. A missing or unsupported image reports a diagnostic. Use an icon when foreground tint should follow the theme.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
