---
title: "Text input"
section: "Components"
description: "Text and composition."
permalink: /pages/component-text_input/
---

<figure><img src="{{ '/assets/diagrams/component-text_input.svg' | relative_url }}" alt="Illustrative anatomy of the text_input component"><figcaption>Authored explanatory diagram; actual rendering follows the host, theme and node geometry.</figcaption></figure>

## Minimal component

```yaml
id: job_name
kind: text_input
value: ""
placeholder: Job label
max_length: 80
layout: {height: 48}
a11y: {label: Local job label}
events:
  submit: []
  cancel: []
```

This is a node fragment. Put it in a screen's `root` or in a container's `children`; it is not a complete package by itself.

## Fields and content

`value` must be a string. `max_length` bounds authored editor length and the core also enforces UTF-8 byte budgets. Placeholder text is a hint, not a replacement for an accessible label.

Every component has required `id` and `kind`. Common fields are `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions`. Unknown fields and fields belonging to another primitive are rejected. The [schema reference](../schema-reference/) lists every accepted property.

## Interaction and lifetime

The browser forwards composition start/update/end so an input method is not submitted halfway through a character. Enter during composition does not activate. Escape cancels an unfinished draft before ordinary Back navigation.

## Entry screen on device and in the preview

On an ESP32 panel, and in the browser preview while a control scheme is simulated, activating a focused `text_input` or `number_input` opens a full-screen entry screen that shows the field's `a11y.label` as its title and a draft with a cursor. The screen has two modes, always derived from the control scheme and never authored:

- **Grid** (arrow keys, joystick, touch): a two-dimensional keyboard with Shift, 123, Space, Backspace and Done keys. Arrows move with wrap-around, touch or a click picks a key.
- **Scan** (wheel, encoder, two buttons, one button): two levels. The first level steps through character groups, select enters a group and a second select types the highlighted character; the row ends with Done and Cancel.

`charset` picks the key pages (`text`, `ssid`, `password`, `hostname`, `number`) and `secret: true` masks the draft after a short reveal of the last typed character. `max_length` is enforced in Unicode scalars and a counter appears near the limit. Done commits by staging focus, a replacing text event and an activation, so the field's `submit` events run as for any edit. Back or Cancel discards the draft and emits nothing. In the browser preview, Backspace and Escape are the Back button (they discard the draft); use the on-screen Backspace key to erase. The browser preview with no control scheme keeps the native input and shows no entry screen; mouse clicks on keys pick them directly in both modes. Both hosts use the same layout and state model (`contracts/fixtures/entry-screen-v0.1.jsonl`).

## Authoring recipe

A successful activation writes `screen.draft_job_name`. Text is inert Unicode data; it is never evaluated as HTML, JavaScript, a shell command or a controller command by this primitive.

## Check the result

Import a complete package, select a narrow and a desktop display, then try keyboard focus and pointer interaction. Switch themes to check contrast. If the component is missing, inspect visibility expressions and clipping before changing its coordinates. If an asset is missing, check that the file exists in the package folder and the exact path spelling.

See [layout](../layout/), [input](../input/), [accessibility](../accessibility/) and the [example packages](../examples/).
