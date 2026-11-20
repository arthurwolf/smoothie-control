---
title: "Text"
section: "Components"
description: "Static and bound labels."
permalink: /pages/component-text/
---

<figure><img src="{{ '/assets/screenshots/design-material-720p.png' | relative_url }}" alt="Heading, numeric hierarchy, captions and labels use distinct theme text roles."><figcaption>Heading, numeric hierarchy, captions and labels use distinct theme text roles. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


<figure><img src="{{ '/assets/diagrams/component-text.svg' | relative_url }}" alt="Illustrative anatomy of the text component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: title
kind: text
text: Prepare
style: {text_role: title, foreground: accent}
a11y: {label: Preparation controls}
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

`text` contains literal Unicode text. `bindings.text` can replace it with a formatted scalar. `style.text_role` selects a theme text role, not an arbitrary font-size string.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

Text is presentation, not a focusable button. If a label should activate something, use `button`. Supply meaningful text when machine data is unknown instead of printing a plausible zero.

## Authoring recipe

Long labels influence measurement. Test the narrowest target and the longest language you support. Line breaks in a literal block string are deliberate; there is no HTML markup inside text.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
