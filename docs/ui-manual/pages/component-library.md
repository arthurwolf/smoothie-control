---
title: "How the component library works"
section: "Component library guides"
description: "Thirteen primitives draw; 150 library components are built from them when a screen is decoded."
permalink: /pages/component-library/
---

{% raw %}
## Two layers

A screen is a tree of nodes. Every node has a `kind`, and the kind is either a primitive or a library component.

| Layer | Kinds | Who implements it | Where it is documented |
| --- | --- | --- | --- |
| Primitives | `container`, `text`, `image`, `icon`, `button`, `value`, `progress`, `toggle`, `number_input`, `text_input`, `list`, `canvas`, `svg` | Both cores and both renderers, by hand | One hand-written page each (`component-<kind>`), listed in the [component catalogue](../components/); `svg` is described on the [svg page](../svg/) |
| Library components | 150 kinds such as `chip`, `card`, `slider`, `tabs`, `line_chart`, `axis_pad` | Nobody: they are declared as data in a registry and expanded into primitives | One generated page each, grouped by category in the sidebar |

Because a library component is only a recipe for primitives, a new component needs no new layout code, no new input code and no new renderer code. If the browser and the ESP32 panel both draw `container`, `text`, `button` and `canvas`, both draw every library component. The only code that is shared by all 150 kinds is the **expander**, and it exists twice with identical rules: TypeScript in `packages/core`, C++ in `native/core`.

The registry is injected by the host when it creates the runtime (`RuntimeConfig.registry`, generated from `contracts/components/`); it is not something a screen YAML file can declare. With no registry the decoder behaves exactly as before and only primitives exist. A screen file can therefore use library kinds but cannot add new ones, and a new component ships with a firmware and browser build. See [Authoring a new component](../authoring-components/).

## Use one like a primitive

Library props are written flat on the node, next to `id` and `kind`. There is no `props:` wrapper.

```yaml
id: material
kind: chip
tone: success
variant: outlined
size: small
closable: true
bindings:
  text: session.material
events:
  close:
    - {kind: set_state, scope: session, key: material_hidden, value: true}
layout: {grow: 0}
```

What this one node shows:

- `text`, `tone`, `closable` are the chip's own **props** (declared in the registry, listed on its page). A typo such as `tonee: success` is a schema error with a path, not silently ignored.
- `variant` and `size` select rows of tables the chip declares. They exist only for kinds that declare them.
- `bindings.text` makes the **bindable** prop `text` live. Only props marked bindable on the component page accept this. A prop that is both set literally and bound, or bound while not bindable, fails with `invalid_content`.
- `events.close` is a **component event**: a name the chip raises that is not a primitive event. You attach ordinary [actions](../actions/) to it.
- `layout`, `style`, `a11y`, `visible_when`, `enabled_when`, `bindings`, `events` and `extensions` are the **common fields** every node has. They are merged onto the generated root node: your `layout` is merged over the template's layout, `a11y` is merged (the registry role is written unless you set one), and `bindings.visible` or `bindings.enabled` are combined with the template's own using `&&`. `style` goes on the root part only.

## What the decoder produces

Expansion runs inside the screen decoder, before the generated tree is validated like authored YAML. The chip above becomes a small tree of primitives. Generated ids are `<your id>.<part>` (with the loop indices appended inside repeated parts):

```text
material.root      container   the pill: row, radius, surface
  material.icon    icon        only present when icon is set
  material.label   text        bound to session.material
  material.close   button      only present when closable is true
```

Each generated node carries a `component` record (`kind`, `part`, `variant`, and the registry style defaults for the whole instance) so renderers and theme resolution need no registry at paint time. You cannot write `component:` yourself; it is rejected as an unknown field.

Things to know about the result:

- **Ids.** Ids must be unique on the screen, authored and generated alike; a duplicate is `invalid_content`.
- **Budgets.** Your authored nodes plus generated nodes must stay within `max_nodes` (1024), and generated nodes within `max_expanded_nodes` (512) per screen. A library component may use other library components up to `max_expansion_depth` 4. When a screen goes over, the error message names the three largest contributors as `<id> (<kind>) <nodes>`. The TypeScript core's `expansion_report(definition)` returns the full per-component count.
- **Errors.** Every expansion error carries `details.content_pointer`, the JSON pointer of *your* node, never of a generated one. Codes: `invalid_content`, `unknown_field`, `limit_exceeded`, `expansion_error`.
- **Unknown values.** Library components never show a made-up zero. When a bound input is unknown they show their documented unknown representation, usually `--` or a hatch.

## The ideas in a registry entry

A registry entry describes one kind. The terms below are used on every generated page.

| Term | Meaning |
| --- | --- |
| **Props** | The options you write on the node. Typed: number, integer, boolean, string, text, enum, color, length, state key, asset, icon, expression, action, list of records, and so on. Each has a default or is required. |
| **Bindable** | A prop that may be supplied through `bindings` and then updates at runtime. Other props are constants fixed when the screen is decoded; that is what lets the template choose different node trees. |
| **Slots** | Lists of child nodes you author, spliced into the template: `children:` is the default, others (`actions:`, `footer:`) are named. Each slot has a maximum count. |
| **Parts** | The named nodes a template generates (`root`, `label`, `track`). A part is the unit a theme can restyle. |
| **States** | Per-instance values the component keeps (an open flag, a selected index, a slider value). They live in `screen` or `session` state under a generated key `<id>.<name>` unless you pass a `state_key` prop. Their defaults are written into the screen's `state_defaults` or `session_defaults`; your own `state_defaults` win. |
| **Variants** | A named look chosen with `variant:` (`filled`, `tonal`, `outlined`). Each can override the style of any part. |
| **Sizes** | A named scale chosen with `size:` (`small`, `medium`, `large`). Each row has a pixel height and other numbers the template uses. |
| **Tones** | Not a separate mechanism: a `tone` prop is an ordinary enum whose table rows map to color tokens (`neutral`, `accent`, `success`, `warning`, `error`). |
| **Events** | Names the component raises (`close`, `change`, `commit`). The template emits them; the actions you attached under `events.<name>` run in place. Primitive events such as `activate` stay primitive. |
| **Actuates and safety** | A component that can move or energise a machine says so (`actuates: true`) and carries a safety paragraph that is printed on its page. See [Machine components](../machine-components/). |

Because states have generated keys, two copies of a `slider` on one screen do not share a value unless you give both the same `state_key`. State shared by key is also how a component talks to another: a `z_control` with `step_key: step` can share its selection with a value readout bound to `screen.step`.

## How components get their look

Styling is separated from structure. A template never carries colors. It names parts, and each part has default token values in the registry. At decode time the effective style of every part is resolved in this order, first match wins per field:

1. the node's own `style` (only for the root; template nodes take none),
2. `theme.components.<kind>.<part>`, with a variant entry beating the plain part entry,
3. the registry default of the part, with the variant's override beating the default,
4. the core colors of the theme.

The full story, with a worked restyle, is in [Theming components](../theming-components/). A canvas inside a component reads the same resolution through `part:<name>` colors, which is why a theme can recolor a gauge needle or a chart line.

## Drawing and animation inside components

Round dials, charts, sliders and pads are `canvas` nodes whose drawing is a list of items with expressions in the fields (`x: "=w/2"`, `color: "=ramp('heat', ...)"`). The vocabulary is the [Canvas draw reference](../canvas/); the expressions are the [Expression reference](../expressions/). Pointer-driven components such as `slider`, `knob`, `xy_pad` and `joystick` read `pointer.u`, `pointer.v` and `delta` in the actions of canvas events. Anything that blinks, counts down or times out uses [timers and the time root](../timers-animation/).

## Find the right component

1. Browse the [component gallery](../component-gallery/), which shows the smallest valid use of every kind, or the [catalogue](../components/), which lists them by purpose.
2. Open the page of the kind. The order is always: purpose, minimal example, props, variants and sizes, theme parts, events, state, accessibility, round and small panel notes, safety (when it actuates), complete example, expansion template.
3. Copy the minimal example into a screen, then add props one at a time.
4. Check the node budget with `expansion_report` while a screen grows. A keyboard or a data table costs dozens of nodes; a chip costs four.

## Related pages

- [Canvas draw reference](../canvas/) and [the svg component](../svg/)
- [Expression reference](../expressions/) and [Timers, animation and the time root](../timers-animation/)
- [Layout additions](../layout-additions/)
- [Theming components](../theming-components/)
- [Machine components guide](../machine-components/)
- [Authoring a new component](../authoring-components/)
- [Browser and ESP32 differences](../host-differences/)
{% endraw %}


## From one authored node to primitive parts

<figure>
<img src="{{ '/assets/diagrams/component-expansion.svg' | relative_url }}" alt="Authored chip passes through host registry and decode expansion into a container, optional icon, bound label and close button, then primitive rendering.">
<figcaption>Explanatory schematic; <a href="{{ '/assets/diagrams/component-expansion.svg' | relative_url }}">open the full-size vector diagram</a>. Activate the illustration for the image viewer.</figcaption>
</figure>

Follow the `material` chip example above. You author one node; the host supplies the registry recipe; the decoder validates props and expands the recipe. `material.root` owns the generated parts. The label reads `session.material`, and `closable: true` includes `material.close`. The icon is conditional: **the example above omits `icon`, so no icon part is created**. The faded icon in the diagram shows where that optional part would belong.

The arrows describe a transformation, not additional screen navigation. The renderer receives primitive nodes and resolved component metadata. It does not fetch templates or implement a special chip widget. The same arrangement rules used by the [six-node page skeleton](../screen-anatomy/#a-page-pulled-apart-components-and-structure) apply to the expanded subtree.

Generated parts consume node and depth budgets. Preserve the authored component ID across display variants, attach documented component events at the authored node, and let the expander own generated IDs. Do not copy generated `component:` metadata into YAML. See [authoring a new component](../authoring-components/) when the recipe itself needs to change.
