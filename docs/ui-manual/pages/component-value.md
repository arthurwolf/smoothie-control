---
title: "Value"
section: "Components"
description: "Readable scalar values."
permalink: /pages/component-value/
---

<figure><img src="{{ '/assets/screenshots/design-material-esp-round.png' | relative_url }}" alt="Readouts are labelled Nozzle and Bed; demo values are illustrative local content."><figcaption>Readouts are labelled Nozzle and Bed; demo values are illustrative local content. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


<figure><img src="{{ '/assets/diagrams/component-value.svg' | relative_url }}" alt="Illustrative anatomy of the value component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: target
kind: value
text: Not set
bindings:
  text: 'unit(session.nozzle_target ?? 0, "°C", 0)'
style: {text_role: metric}
a11y: {label: Requested nozzle temperature}
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

`value` can hold inert data; `text` or a text binding controls presentation. Format numbers explicitly to avoid inconsistent units and precision. A value component is read-only.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

A missing binding becomes Unknown. A configured target is not a measurement; label it Requested or Target. Theme roles such as metric must exist in the active theme if you want their intended typography.

## Authoring recipe

For a real sensor, bind to the actual machine snapshot field supplied by the host. Do not fabricate a fallback reading. Put units on every reading where an operator might confuse quantities.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
