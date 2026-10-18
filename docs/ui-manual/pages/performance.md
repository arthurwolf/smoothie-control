---
title: "Budgets and performance"
section: "Guides"
description: "Bounded documents and assets keep panels predictable."
permalink: /pages/performance/
---

<figure><img src="{{ '/assets/screenshots/design-light-144p.png' | relative_url }}" alt="The 256 × 144 preset exposes geometric limits; it does not certify physical touch usability."><figcaption>The 256 × 144 preset exposes geometric limits; it does not certify physical touch usability. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Design for the smallest target

A browser desktop can hide costs that matter on a microcontroller. Keep trees shallow, image dimensions modest and variants purposeful. Do not use a full-resolution photograph for a tiny icon, thousands of hidden nodes for a menu, or deeply nested expressions for a simple condition.

The [limits reference](../limits/) lists default budgets from the shared contract. Hosts can admit tighter values. A package that fits browser defaults is not automatically qualified for an embedded memory budget.

## Reduce active work

Use stable IDs and bindings so subscriptions invalidate only affected values. Keep icons shared and cached. A bounded list window avoids rendering an entire directory at once. A hidden subtree does not render, but its authored nodes still count in the document's admission budget.

## Variants are not free

All variant trees are decoded and counted. Prefer a few meaningful interaction layouts to dozens of near-identical roots. Use an authoring generator to keep repeated content consistent, but inspect the emitted package and its final node counts.

## Async failure paths

Package loads, asset reads, plugin work and machine requests have bounded queues and ownership. Saturation must produce a visible structured failure, not silently drop a completion. A screen replacement cancels unsent owned work; already delivered machine operations retain delivery uncertainty.

## Measure deliberately

Inspect actual loading time, scrolling and input on the target hardware before optimizing. The browser preview checks layout and behavior; it does not establish embedded heap use or frame timing. Avoid adding content polling/timer machinery that the declarative language does not support.
