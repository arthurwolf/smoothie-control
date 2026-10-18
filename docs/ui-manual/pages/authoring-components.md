---
title: "Authoring a new component"
section: "Component library guides"
description: "How to add a component to the library: the registry entry format, the template language, parts, the build and check commands, limits and error codes."
permalink: /pages/authoring-components/
---

{% raw %}
This page is for people who add a component to the library itself, not for people who use one in a screen. A library component is **one YAML file** in `contracts/components/<category>/`. It declares props, a template made of primitives (and other library components), and the theme parts it uses. A build step validates the file and generates everything else: the JSON schema entry, the TypeScript and C++ registries and the manual page. No code is written for either host; both interpret the same registry.

The full reference is `contracts/components/README.md`, and the design is in `contracts/spec/components-v0.1.md`. This page is the guided tour with the decisions explained. How the finished components behave at run time is in the [component library overview](../component-library/).

## The files

| Path | Role |
| --- | --- |
| `contracts/components/<category>/<kind>.yaml` | The entry you write. The file name equals the `kind`. |
| `contracts/components/registry.schema.json` | JSON Schema of one entry. |
| `contracts/components/build.ts` | The build and check command. |
| `contracts/components/registry.json` and the other generated files | Never edit by hand. |

Categories are `layout`, `display`, `input`, `navigation`, `feedback`, `data` and `machine`. The directory carries no meaning for the build, but pick it so a reader finds the file.

## Commands

| Command | What it does |
| --- | --- |
| `bun run components:build` | Validates every entry and rewrites every generated file. Nothing is written unless the whole registry validates. |
| `bun run components:check` | The same validation, but it only reports whether a generated file is missing or stale (exit 1). Use it in CI. |
| `bun run test:components` | The registry's own tests, including that every entry's examples validate. |
| `python3 docs/ui-manual/scripts/generate_reference.py` | Refreshes the schema, theme and package reference pages and the limits page of the manual. Run it after the build. |

The output is JSONL: one object per line, with an error line per problem carrying `code`, `kind`, `path` (a JSON pointer into your entry) and `source` file.

## An entry in one screen

```yaml
kind: metric_tile
title: Metric tile
category: display
summary: A label above a large live value, for temperatures, rates and counters.
description: >-
  A metric tile shows one measurement under a short label. Use it for values an operator glances at; use a
  value node inside a form when the number is edited. The value is bindable, so it follows live data.
keywords: [metric, readout, number, gauge]
props:
  label:
    type: string
    required: true
    max_length: 24
    doc: Short name of the measurement, shown above the value.
  value:
    type: text
    bindable: true
    required: true
    max_length: 16
    doc: The value as text. Bind it to show a live reading.
sizes:
  default: medium
  values:
    small: {doc: Compact tile for dense rows., px: 56, gap: 2}
    medium: {doc: The default tile., px: 72, gap: 4}
parts:
  root:
    doc: The tile surface.
    defaults: {background: raised, radius: control}
  label:
    doc: The label.
    defaults: {foreground: muted, text_role: caption}
  value:
    doc: The value.
    defaults: {foreground: foreground, text_role: metric}
a11y:
  role: group
  label_from: label
  keyboard: The tile is not focusable.
expand:
  kind: container
  part: root
  layout:
    direction: column
    gap: "{{size_gap}}"
    min_height: "{{size_px}}"
    padding: 8
  children:
    - {kind: text, part: label, text: "{{label}}"}
    - {kind: text, part: value, text: "{{value}}"}
example:
  caption: A tile with a fixed value and a tile bound to the hotend temperature.
  minimal:
    id: layer
    kind: metric_tile
    label: Layer
    value: "12"
  complete:
    id: hotend
    kind: metric_tile
    label: Hotend
    size: small
    bindings:
      value: 'fmt(machine.temperatures.T.value, 0)'
```

Required: `kind title category summary description expand example`. The example is illustrative; the registry already contains a real `stat` component, so a new entry needs a real gap. Every `doc` is 8 to 1200 characters, because the text becomes the manual page: write for an operator who has never seen the registry.

**Library props are authored flat** in a screen: `kind: metric_tile` with `label: Layer` directly beside it, not under a `props:` key. The generated screen schema gives each kind a closed set of fields, so a typo is a schema error with a path rather than a silent no-op.

## Props

Property types are `number`, `integer`, `boolean`, `string`, `text`, `enum`, `color`, `length`, `icon`, `asset`, `state_key`, `expression`, `action`, `actions`, `object`, `any` and `list<T>`. A prop is either `required: true` or has a `default`; with neither it is optional and its value is `unset`.

- Use `text` for display text and `string` for identifiers; always give `text` a `max_length`.
- A `list<T>` **must** declare `max_items` (at most 512), because the worst-case node count is computed from it. `T` is a scalar type, the builtin `item` (`key`, `text`, `icon`, `value`, `enabled`) or a record declared under `types:`.
- An `enum` lists `values`, either as a list of names or as a table giving each member a `doc` and extra fields. Each extra field becomes a placeholder `{{<prop>_<field>}}`: a `tone` table with a `color` field yields `{{tone_color}}`. `variants` and `sizes` are tables too, and a size needs a numeric `px`.
- Prop names must not reuse a common field (`id kind layout style a11y visible_when enabled_when bindings events extensions variant size density color`), a slot name, `children`, `slots`, `part`, `if` or `for`.

### Bindable or fixed at decode time

A prop marked `bindable: true` may be given a literal or supplied through the node's `bindings` map, and then it stays live at run time. Only top-level `number integer boolean string text color enum` props can be bindable. **Every other prop is fixed when the screen is decoded**, which is what lets `if`, `for` and table lookups be resolved before the screen runs. The validator enforces what follows from that:

- A bindable placeholder may appear only as the whole value of a field that accepts a binding (`text`, `value`, `selected_key` or a bindable prop of a nested library child), inside a `=` expression, or in `bindings`, `visible_when` and `enabled_when`. Anywhere else it is `template_bindable`.
- A condition can test a bindable prop only with `== unset` or `!= unset`, which means "a literal or a binding was supplied".
- `a11y.label_from` must name a non-bindable `string` or `text` prop.

## The template

`expand` is **one root node**: a primitive or another library kind whose fields may contain placeholders.

- The root takes the author's `id` and common fields (`layout style a11y visible_when enabled_when bindings events extensions`). Author values win over template values for the same field, except that visibility and enabled conditions are combined with AND.
- Every template node needs `part: <name>` (the root defaults to `root`). The part names the node's theme slot **and** its generated id, `<author id>.<part>`; inside a `for` it is `<author id>.<part>.<index>`.
- Template nodes carry **no `style:` and no `id:`**. All visual treatment goes through `parts`, so a theme can override it. This is the rule that keeps four themes working with every component.
- A library component may use other library components. The nesting depth limit is 4 and cycles are errors.

### Placeholders

`{{name}}` is replaced at decode time.

| Placeholder | Meaning |
| --- | --- |
| `{{prop}}`, `{{prop.field}}` | The author's value or the default; `field` for `object` props. |
| `{{id}}` | The author's node id. |
| `{{variant}}`, `{{size}}`, `{{size_px}}` | The selected variant and size, and the size's `px`. |
| `{{<prop>_<field>}}`, `{{variant_<f>}}`, `{{size_<f>}}` | Fields of enum, variant and size value tables. |
| `{{density}}`, `{{color}}` | Only when listed in `common`. |
| `{{item}}`, `{{item.index}}`, `{{item.field}}` | Inside `for: {each: list, as: item}`. |
| `{{state.<name>}}`, `{{state.<name>.key}}`, `{{state.<name>.scope}}` | The lookup expression, key and scope of a declared state value. |
| `{{slots.<name>.count}}` | Number of authored nodes in a slot. |

A placeholder that is the **whole** string keeps its type, so `gap: "{{size_gap}}"` becomes the number 6. Inside a longer string it becomes text. If an optional prop is unset and its placeholder is the whole value of a field, the field is dropped.

### Conditions and loops

`if:` on a template node, `when:` on a draw item and `if:` on a slot reference are **decode-time** conditions. The grammar is placeholders, quoted strings, numbers, `true`, `false`, `unset`, `== != < <= > >= && || !` and parentheses. (A draw item's own `if:` stays a run-time [expression](../expressions/).)

```text
if: "{{closable}} == true"
if: "{{title}} != unset || {{icon}} != unset"
if: "{{slots.actions.count}} > 0"
```

Repeat a node with `for`:

```yaml
- kind: container
  part: row
  for: {each: items, as: item}
  children:
    - {kind: text, part: label, text: "{{item.text}}"}
```

or count with `for: {count: "{{n}}", as: i, max: 12}`. Both forms expose `{{i.index}}`, `{{i.first}}`, `{{i.last}}` and `{{i.count}}`. Loops nest at most three deep. A loop multiplies the node count, which is why lists need `max_items`.

### Decode-time arithmetic and run-time expressions

- `{{= expr}}` folds to a constant at decode time: `width: "{{= cols * 40 + (cols - 1) * 8}}"`. Operators `+ - * / %`, comparisons, `&& || !`, `min max abs floor ceil round clamp`, `len(prop)` and `if(c, a, b)`. Names are props, size locals and loop variables. Bound props and state lookups are errors here.
- A field value that starts with `=` is a **run-time** expression, using the full [expression language](../expressions/). Placeholders inside are substituted as text: a literal prop becomes its text and a bound prop becomes `(<its binding expression>)`. This is how a ring follows a live value:

```yaml
end_angle: "=-90 + 360 * clamp(({{value}} - {{min}}) / ({{max}} - {{min}}), 0, 1)"
```

String-valued props are not substituted into run-time expressions, because quoting would be ambiguous; keep them non-bindable and use them in plain fields. For an optional bound prop write `({{value}}) ?? ''`.

### Slots and events

```yaml
slots:
  children: {doc: The main content, max_items: 32}
events:
  close: {doc: Raised when the operator activates the close control.}
```

Authors write slots as lists of the same name. In the template, `- slot: children` splices them in (only `if` may sit beside `slot`), and every declared slot must be placed exactly once. A template triggers the author's actions with `{emit: close}`; every declared event must be emitted somewhere and every `emit` must name a declared event. `{emit: change, if: "screen.armed == true"}` runs the actions only when the condition holds.

### State

```yaml
state:
  dismissed: {scope: screen, default: false, doc: True after the operator dismissed the chip.}
```

Each entry creates a state key `<id>.<name>` unless `key:` is set. A key may use placeholders, and for a `state_key` prop the filter `{{prop|auto}}` means "the author's key, or the generated one". Set `per_item: true` for one key per loop iteration. Defaults may not reference bindable props.

## Parts and theme slots

A **part** is a theme slot. Its properties are `background foreground border_color border_width radius text_role opacity`; values are core tokens, `#rrggbb[aa]`, numbers or placeholders. `root` must be declared, and every declared part must be used by a template node or a draw color. Draw colors read a part so canvases are themable: `color: "part:track"` or `"part:track.background"`.

Resolution at run time is described in [Theming components](../theming-components/). The rule for authors is: **every color goes in a part**, so no theme is forced to live with a color you chose.

## Accessibility and safety

- `a11y.role` is written to the generated root. `label_required: true` forces the author to give `a11y.label`; `label_from: <prop>` derives it from a text prop.
- `panels.round` and `panels.small` document how the component behaves on [round panels](../round-panels/) and small displays.
- `actuates: true` marks a component that can move or energise a machine. It requires a `safety` paragraph about confirmation and authority, and the registry rejects the entry without it. Build confirmation by composition (hold, or two taps), never as a lone tap target. See the [Machine components guide](../machine-components/).

## Add one end to end

1. Choose the category and the kind name. Prefer a noun, and qualify when a primitive exists (`icon_button`, not `button2`). A kind may not equal a primitive name.
2. Copy the closest existing entry (`display/chip.yaml` for icon, text and an event, `layout/card.yaml` for slots, `display/progress_circular.yaml` for a canvas drawing) and change it.
3. Write the two examples. They are authored screen YAML (no `{{`) and are validated against the generated screen schema.
4. Run `bun run components:build` and fix what it reports.
5. Open the generated page `docs/ui-manual/pages/components/<kind>.md` and check the worst-case node count and the part table. Check the diff of `contracts/schema/screen.schema.json`.
6. Run `bun run test:components` and the core tests.
7. Keep the YAML and all regenerated files together in one change. `bun run components:check` then passes in CI.

Design rules of thumb: expose the few props an operator-facing author actually changes, keep text props bounded, and keep the worst-case node count small (a typical component is 2 to 8 nodes).

## Limits

| Limit | Value |
| --- | --- |
| Nodes one component may expand to (worst case; `for` multiplies by `max_items`; slots count 0) | 512 |
| Nesting depth of library inside library | 4 |
| Theme parts per component | 48 (a theme can restyle at most 32 of them) |
| `state` entries per component | 16 |
| Loop nesting inside one template | 3 |
| `{{= expr}}` nesting and size | 16 levels, 256 characters |
| Expansion per screen (all library components together) | 512 nodes; a decode error names the largest contributors |
| `max_items` of a list prop | 512 |
| Enum members | 32 members, each row up to 15 extra fields |
| One kind in the C++ bundle | below 60000 bytes |

## Error codes

The build reports one JSONL `error` per problem. The common ones:

| Code | Meaning |
| --- | --- |
| `yaml_parse` | The restricted YAML subset was violated: duplicate key, anchor, tab, merge key. |
| `file_name`, `duplicate_kind`, `primitive_kind` | File name and kind differ, kind defined twice, or the kind equals a primitive. |
| `schema` | The entry violates `registry.schema.json`. |
| `prop_*` | A prop name clash, a missing default or `max_items`, a wrong type or range. |
| `part_root`, `part_unused`, `part_token`, `part_property` | A part is missing, unused or uses an unknown token or property. |
| `template_style`, `template_id`, `template_part` | A template node carries `style` or `id`, or lacks a valid `part`. |
| `template_placeholder`, `template_bindable` | Unknown placeholder, or a bindable prop used where only a decode-time value works. |
| `template_if`, `template_for`, `template_expression` | A malformed condition, loop or `=` expression. |
| `event_unknown`, `event_unused`, `template_emit` | Declared events and `emit` references do not match. |
| `slot_unknown`, `slot_duplicate`, `slot_unused` | Slot placement problems. |
| `actuates_safety` | `actuates: true` without a `safety` paragraph. |
| `template_budget`, `template_depth`, `template_cycle` | Over 512 nodes, nesting deeper than 4, or recursion. |
| `example_placeholder`, `example_kind`, `example_schema` | An example contains `{{`, is another kind, or fails the generated schema. |

The complete table, with every code, is in `contracts/components/README.md`.

## Do not

- Do not edit the generated files: `registry.json`, `component_registry.ts`, `component_registry.inc`, the library parts of `screen.schema.json`, the component pages and the gallery. `components:check` fails when they are stale.
- Do not add a feature to one host only. A component is data, so both hosts support it as soon as the primitives it uses are supported by both cores. See [Browser and ESP32 differences](../host-differences/).
- Do not use a draw kind, expression function or layout field that only one core implements.
{% endraw %}
