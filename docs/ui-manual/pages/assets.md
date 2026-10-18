---
title: "Images, icons and sounds"
section: "Reference"
description: "Package assets are verified immutable bytes with explicit media types."
permalink: /pages/assets/
---

<figure><img src="{{ '/assets/screenshots/design-light-720p-prepare.png' | relative_url }}" alt="The same PNG masks follow theme foreground colors instead of fixed black pixels."><figcaption>The same PNG masks follow theme foreground colors instead of fixed black pixels. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Asset records

```yaml
# A file record has this shape; generate real byte_length and sha256 values.
# path: icons/printer.png
# byte_length: <actual byte count>
# sha256: <actual lowercase digest>
# media_type: image/png
```

Paths are package-root-relative and must be listed in the active manifest. The loader pins an immutable package revision, reads bounded bytes and checks integrity. A URL in `asset` is invalid. Browser blob URLs are an internal renderer detail; do not author them.

## Portable image choice

Use transparent PNG for monochrome symbols and PNG/JPEG for ordinary illustrations. The current browser header guard also admits GIF. WebP and AVIF appear in its media-type allowlist but their headers are not yet bounded/admitted, so they currently fail. Native decoder availability differs. SVG is retained as the licensed authoring source for Tabler, but runtime browser image admission rejects SVG. Convert it to a bounded raster before packaging.

A 64 × 64 PNG may occupy only a small compressed file but still requires decoded memory. Keep original dimensions appropriate to the panel; do not ship a multi-megapixel photograph for a 24-pixel icon. File-byte and decoded-image budgets are separate.

## Monochrome alpha masks

```yaml
id: heat
kind: icon
asset: icons/thermometer.png
layout: {width: 24, height: 24, shrink: 0}
style: {foreground: accent, background: "#00000000"}
a11y: {label: Temperature}
```

The browser uses source alpha as a mask, preserving the outline while resolving foreground from the active theme. An opaque background in the PNG produces an opaque square, so export genuine transparency. Optional `button.asset` uses the same themed mask treatment next to text in the browser.

## Sound policies

A `play_sound` action asks the platform to play a declared asset or bounded tone. Browser audio generally requires a user gesture to unlock; host settings can disable it. Never make sound the only confirmation of an important state. A muted/unavailable device must leave readable UI feedback.

## Resource cleanup

Changing revisions, replacing screens and disposing the host must release asset leases and blob URLs. The renderer guards late loads so a retired node cannot acquire a visible stale image. Authors help by using a small shared asset vocabulary rather than generating a separate bitmap for every state.

## Licensing

Keep attribution with the package. The curated Tabler files retain their MIT license and original SVG provenance. If you add third-party artwork, verify its redistribution terms before placing it on SD or in a downloadable package.
