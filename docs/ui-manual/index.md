---
title: "Create a machine interface"
section: "Start here"
description: "Screens are data. The same package describes a browser panel and an embedded panel."
permalink: /
---

<figure><img src="{{ '/assets/screenshots/design-material-esp-round.png' | relative_url }}" alt="The actual browser renderer: Material theme, round 360 × 360 logical panel. Values are illustrative."><figcaption>The actual browser renderer: Material theme, round 360 × 360 logical panel. Values are illustrative. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


Want a status screen for your printer, a preparation menu for your mill, or a panel that fits a round display? Start with a folder and a few text files. You describe what belongs on the screen, how it fits together and what should happen when you press a button.

In Smoothie Control, you write screens in **YAML**, a text format you can edit with a normal text editor. Add buttons, labels and values, then connect your screens with navigation actions. You can use the same interface package in the browser and on an embedded panel; each host draws it for its display and handles its inputs.

Your package contains a **manifest** (the list of files and the starting screen), **screen files**, and any **themes or images** you need. The [first-screen tutorial](pages/first-screen/) gives you a complete package to try, so you can change one thing at a time and see what happens.

This manual teaches the implemented **schema 0.1**. Start with a working local package, then add navigation, state, responsive layouts and themes. Machine integration and Wasm are separate, explicit capabilities.

<div class="cards">
<a class="card" href="pages/first-screen/"><strong>Build your first screen</strong><small>A complete package, from YAML to the preview.</small></a>
<a class="card" href="pages/screen-anatomy/"><strong>Understand the format</strong><small>The document, tree, layout and action layers.</small></a>
<a class="card" href="pages/components/"><strong>Component catalogue</strong><small>Every built-in primitive, with examples.</small></a>
<a class="card" href="pages/printer-tour/"><strong>Explore the printer demo</strong><small>Thirty connected screens and adaptive layouts.</small></a>
</div>

## What a screen looks like

```yaml
schema_version: "0.1"
id: welcome
title: Workshop panel
root:
  id: panel
  kind: container
  layout: {direction: column, padding: 16, gap: 12}
  children:
    - id: heading
      kind: text
      text: Workshop panel
      style: {text_role: title, foreground: accent}
    - id: prepare
      kind: button
      text: Prepare
      layout: {height: 48}
      a11y: {label: Open preparation controls}
      events:
        activate:
          - {kind: navigate, target: prepare.yaml, mode: push}
```

`prepare.yaml` must exist in the same **package inventory**, even if the current screen lives in a subdirectory. Paths are always relative to the package root. There is no executable JavaScript or CSS in a screen document.

## Learn in this order

1. [First screen](pages/first-screen/): build and import a complete package.
2. [Screen anatomy](pages/screen-anatomy/) and [layout](pages/layout/): compose a readable tree.
3. [Navigation](pages/navigation/) and [state](pages/state/): connect interactions.
4. [Bindings](pages/bindings/) and [editors](pages/editors/): show changing values deliberately.
5. [Round panels](pages/round-panels/), [themes](pages/themes/) and [accessibility](pages/accessibility/): adapt without losing intent.
6. [Machine integration](pages/machine-integration/) and [plugins](pages/plugins/): cross host boundaries explicitly.

## Find what you need

| I want to… | Start here | What you will learn |
| --- | --- | --- |
| Try an example before writing anything | [Example packages](pages/examples/) | Pick a package and import it into the preview. |
| Make a button open another screen | [Navigation](pages/navigation/) | Connect screens and give the reader a way back. |
| Show a changing value | [Bindings](pages/bindings/) | Connect a label or value component to state. |
| Let someone edit a value | [Editors](pages/editors/) | Choose an editor and understand where its value lives. |
| Fit the interface on a small or round panel | [Layout](pages/layout/) and [round panels](pages/round-panels/) | Arrange controls within the available space. |
| Change colours and text styles | [Themes](pages/themes/) | Reuse named theme tokens across your screens. |
| Work out why my package will not load | [Troubleshooting](pages/troubleshooting/) | Check the package, paths and validation errors. |

If YAML is new to you, keep the [YAML guide](pages/yaml/) beside the first tutorial. You only need the pieces used in your screen; the [schema reference](pages/schema-reference/) is there when you need an exact field definition.

## Preview and physical panels

Open the [local browser preview](http://127.0.0.1:18474/?display=esp-round) and select **Printer demo**. The demo sends no machine requests. Browser display presets select logical geometry; they do not emulate a display controller, embedded font rasterizer or touch hardware. Physical deployment follows the firmware's package installation procedure.

The documentation itself is a Jekyll site: Markdown pages, Liquid layouts and bundled local assets. It has no dependency on a remote font, script or image service.
