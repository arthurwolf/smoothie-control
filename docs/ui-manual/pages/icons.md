---
title: "Tabler icon catalogue"
section: "Reference"
description: "A curated monochrome set for navigation, motion, tools and thermal controls."
permalink: /pages/icons/
---

<figure><img src="{{ '/assets/screenshots/design-material-esp-round.png' | relative_url }}" alt="Actual themed icons in the browser panel, alongside visible action labels."><figcaption>Actual themed icons in the browser panel, alongside visible action labels. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Selected family

The panel package uses **Tabler Icons 3.49.0**, licensed under MIT. Its consistent outline language matches the browser toolbar's icon family. Original SVG authoring sources, raster masks, checksums and attribution live in `assets/icons/tabler/` in the repository. Runtime packages carry PNGs plus the license.

The curated names below are exact packaged names. A focus symbol can represent a laser-oriented page; it does not certify a particular machine control or safety meaning. Keep text labels beside actions.

{% include icon-catalogue.html %}

## Use the component

```yaml
id: movement_mark
kind: icon
asset: icons/arrows-move.png
layout: {width: 28, height: 28, shrink: 0}
style: {foreground: accent, background: "#00000000"}
a11y: {label: Movement}
```

## Use an icon-bearing button

```yaml
id: prepare
kind: button
text: Prepare
asset: icons/tools.png
layout: {height: 48}
a11y: {label: Open preparation controls}
```

A button's asset is a leading visual cue; its text and accessible label remain the action name. There is no `icon_name` lookup or custom component macro in YAML. The actual PNG must be inventoried in the package.

## Add a symbol

Select an SVG from the pinned upstream family, retain its license and provenance, rasterize to transparent PNG at a suitable size, and copy it into the package folder. The repository's `rasterize.py` is an authoring tool requiring CairoSVG; it is not executed by the browser or panel runtime. Changing the curated set does not require changing the content schema.
