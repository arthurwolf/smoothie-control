---
title: "Adaptive screen variants"
section: "Concepts"
description: "Provide alternate roots when geometry changes the interaction design."
permalink: /pages/variants/
---

<figure><img src="{{ '/assets/screenshots/design-narrow-interaction.png' | relative_url }}" alt="The same package in a narrow browser with round logical geometry and a scroll body."><figcaption>The same package in a narrow browser with round logical geometry and a scroll body. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## One winner, one whole tree

A screen has a default `root` and optional `variants`. Every matching variant competes by integer `priority`; greater priority wins, and the first declaration wins a tie. Roots do not merge. A variant must contain the complete selected tree.

```yaml
variants:
  - priority: 20
    shape: round
    root:
      id: page
      kind: container
      layout: {direction: column, padding: 6, gap: 4}
      children:
        - {id: heading, kind: text, text: Compact panel}
  - priority: 10
    min_width: 1100
    root:
      id: page
      kind: container
      layout: {direction: row, padding: 24, gap: 24}
      children:
        - {id: heading, kind: text, text: Desktop panel}
```

This fragment belongs beside a valid default root. Match fields are `min_width`, `max_width`, `min_height`, `max_height`, `shape` and `density`. Width/height bounds are inclusive. Density matches exactly; it is not a CSS media query. An omitted constraint imposes no restriction.

## Preserve semantics

Keep IDs, actions and bound expressions stable across roots. If `initial_focus` is declared, the focusable ID must exist in the default root and every variant. The validator counts nodes across all roots against the document budget; hundreds of duplicated variants are expensive even when only one renders.

## A sensible design sequence

1. Build a comfortable default desktop/rectangular root.
2. Add a compact root with fewer columns and readable labels.
3. Add a round root respecting the safe square.
4. Add short-screen adaptations only where the interaction remains useful.
5. Test boundary widths, not just one screenshot at the center of each range.

The printer demo uses seven variants per page. It is an authoring example, not a requirement to duplicate every screen seven times. Its Python generator keeps semantic IDs and bindings aligned; the runtime itself has no template/include feature.


## A selection tournament

<figure>
<img src="{{ '/assets/diagrams/variant-tournament.svg' | relative_url }}" alt="Four variant candidates for a round 360 by 360 viewport: A wins at priority 20, B matches at 10, C fails width despite priority 30, D loses the priority 20 tie by later order.">
<figcaption>Explanatory schematic; <a href="{{ '/assets/diagrams/variant-tournament.svg' | relative_url }}">open the full-size vector diagram</a>. Activate the illustration for the image viewer.</figcaption>
</figure>

The diagram uses four hypothetical candidate roots for a round 360 × 360 viewport at density 1. Candidate C has the highest priority, but its minimum width is not satisfied, so it never competes. A and D both match at priority 20; A appears first and wins. B matches at priority 10 and loses to A.

Apply the rules in this order: **filter by all constraints, rank matching candidates by priority, break a tie by declaration order**. If no candidate matches, select the document's default `root`. A missing constraint does not rule out a candidate, and size boundaries are inclusive.

The chosen variant contributes one complete tree. It is not a patch that overlays the default root. Keep semantic IDs and bindings aligned between roots, but change columns, sizing and density to suit the viewport. Test immediately below, at and above each size boundary; also test shape and density combinations that overlap. See [page structure](../screen-anatomy/#a-page-pulled-apart-components-and-structure) to distinguish tree replacement from visual layering.
