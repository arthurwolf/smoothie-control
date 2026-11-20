---
title: "Build a local setting editor"
section: "Tutorials"
description: "Show the committed draft without pretending to change a controller."
permalink: /pages/editors/
---

<figure><img src="{{ '/assets/screenshots/design-material-720p-temperature.png' | relative_url }}" alt="The printer demo temperature editor. Typed drafts are local; presets are separate session state."><figcaption>The printer demo temperature editor. Typed drafts are local; presets are separate session state. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Compose the screen

```yaml
schema_version: "0.1"
id: draft_setting
root:
  id: page
  kind: container
  layout: {direction: column, padding: 16, gap: 12}
  children:
    - {id: title, kind: text, text: Draft temperature}
    - id: target
      kind: number_input
      value: 200
      min: 0
      max: 250
      step: 1
      a11y: {label: Local draft temperature in degrees Celsius}
      events: {submit: []}
    - id: committed
      kind: value
      bindings:
        text: 'unit(screen.draft_target ?? 200, "°C", 0)'
    - id: note
      kind: text
      text: Local demonstration only; no machine command.
```

Save it as `home.yaml`, write a `package.yaml` for it, and import the folder. Type a new value and press Enter. The readback should change after commit. Type another value and press Escape; the unfinished edit should cancel before Back.

## Entry screens on small panels

Pressing Enter on a device with a wheel, buttons, arrows or a touch panel opens the entry screen instead of an inline field: a grid keyboard for arrows, joystick and touch, or a two-level group scan for a wheel or buttons. It shows the field's accessible label as the title and the draft with a cursor, and Done commits as the Enter above does. Back or Cancel discards. In the browser preview, choose a simulated control scheme to see it; with none, the native input stays. See [text input](../component-text_input/) for modes, character sets and masking.

## Why this is deliberately local

The editor owns a draft, and a successful activation publishes `screen.draft_target`. The readback binds to that key. A `set_state` action cannot copy an expression result because its value is literal data. A machine request's numeric fields are also literal authored values. Dynamic apply workflows belong in a guest/host integration that reads the committed value, validates it and submits a canonical intent under authorization.

## Add a preset separately

```yaml
id: pla_preset
kind: button
text: Select PLA preset
events:
  activate:
    - {kind: set_state, scope: session, key: nozzle_target, value: 200}
```

This selects a session preset. It does not move a typed draft into the preset, and it does not heat a machine. Keep those labels and routes distinct. The printer demo uses the same separation.

## Test rejection

Try an empty string, an invalid decimal and an out-of-range value. A rejection should remain visible and should not create an applied machine value. Test an input method's composition if you use multilingual text fields. Reload the screen to confirm the intended lifetime rather than assuming persistence.
