# Component registry

The registry is the single source of truth for **library components**: reusable node kinds such as `card`, `chip` or
`progress_circular` that are built from the twelve hand-written primitives (`container text image icon button value
progress toggle number_input text_input list canvas`). An author writes one node (`kind: chip`, `text: PLA`); the
decoder of both cores (TypeScript `packages/core`, C++ `native/core`) expands it into ordinary primitive nodes before the
screen runs. Design: `docs/superpowers/specs/2026-10-14-component-library-design.md`.

You edit YAML files here. One command validates them and regenerates everything that depends on them.

```
bun run components:build     # validate + write all generated files (same as: bun contracts/components/build.ts)
bun run components:check     # validate + fail if a generated file is missing or stale; writes nothing
bun run test:components      # unit tests of the tooling (bun test contracts/components)
```

The build prints JSONL, one object per line (`progress`, `error`, `artifact`, `summary`) and exits 1 on any problem; a
failed build writes nothing.

## Contents

1. [Directory layout and naming](#directory-layout-and-naming)
2. [Entry format at a glance](#entry-format-at-a-glance)
3. [Props](#props): types, enums and value tables, bindable versus decode-time
4. [The expansion template](#the-expansion-template): placeholders, `if`, `for`, slots, events, state
5. [Parts and theme slots](#parts-and-theme-slots)
6. [Variants and sizes](#variants-and-sizes)
7. [Accessibility, panels, safety](#accessibility-panels-safety)
8. [Add a component end to end](#add-a-component-end-to-end)
9. [Limits](#limits)
10. [Generated outputs](#generated-outputs)
11. [Cross-check error codes](#cross-check-error-codes)
12. [Deviations from the spec and open issues](#deviations-from-the-spec-and-open-issues)

## Directory layout and naming

```
contracts/components/
  registry.schema.json        JSON Schema of ONE entry (draft 2020-12, restricted keywords)
  build.ts                    the CLI
  lib/                        loader, validator, emitters (no dependencies beyond Bun)
  tests/                      bun tests
  <category>/<kind>.yaml      one entry per file (preferred)
  <category>/<category>.yaml  or a category file: {category: display, components: [entry, ...]}
  registry.json               GENERATED canonical bundle
  out/component-registry.screg  GENERATED binary registry (SCRG v1)
```

* Categories (fixed list, gallery order): `layout display input navigation feedback data machine`.
* A single-entry file is named exactly `<kind>.yaml`. A category file needs a top-level `category` and `components:` and
  is named `<category>.yaml`; it accepts no other top-level keys. The build discovers `**/*.yaml` (excluding `lib/` and
  `tests/`) in sorted order, so the directory a file sits in carries no meaning.
* `kind` and every prop, part, state, event, slot, size, variant and enum-member name: `snake_case`
  (`^[a-z][a-z0-9]*(?:_[a-z0-9]+)*$`, kinds 2 to 40 characters). Kinds must not equal a primitive name (including the
  planned `svg`). Prefer a noun; qualify when a primitive exists (`icon_button`, not `button2`).
* Files use the repository's restricted YAML subset: no anchors, aliases, tags, merge keys or document markers, no tabs,
  no duplicate keys. The loader enforces this before parsing, because Bun's YAML parser silently accepts them.
* Strings that contain `{{`, `: ` or start with `=`, `!`, `*`, `&` must be quoted.

## Entry format at a glance

Required: `kind title category summary description expand example`. Everything else is optional.

```yaml
kind: chip                       # unique, snake_case
title: Chip                      # manual page title
category: display                # one of the seven categories (implied by a category file)
summary: One sentence for tables and the gallery.
description: >-                  # a short paragraph: when to use it, when not to
  ...
keywords: [tag, filter]          # search terms, docs only
props: {}                        # authored flat on the node next to `kind`
types: {}                        # record types for list<T> props
slots: {}                        # child node lists (children, actions, ...)
common: [density, color]         # extra common fields to accept (variant/size appear automatically)
variants: {default: x, values: {x: {doc: ...}}}
sizes:    {default: x, values: {x: {doc: ..., px: 24}}}
parts: {}                        # theme slots: defaults + per-variant overrides
events: {}                       # name -> {doc}
state: {}                        # per-instance state
a11y: {role: group, label_required: false, label_from: title, keyboard: "..."}
panels: {round: "...", small: "..."}   # docs only
actuates: false                  # true = can move/energise a machine; requires `safety`
safety: "..."
expand: {}                       # ONE root template node
example: {caption: "...", minimal: {...}, complete: {...}}
```

Every `doc` is 8 to 1200 characters of real documentation. They become the manual pages, so write for an operator who has
never seen the registry.

**Library props are authored flat.** `kind: chip` with `text: PLA` and `tone: success` directly on the node, exactly like a
primitive's own fields, not under `props:`. The generated screen schema gives each kind its own closed field set, so a
typo is a schema error with a path, never silently ignored.

## Props

```yaml
props:
  text:     {type: text, bindable: true, required: true, max_length: 40, doc: ...}
  closable: {type: boolean, default: false, doc: ...}
  tone:
    type: enum
    default: neutral
    doc: ...
    values:                       # list form: [neutral, accent]  or table form:
      neutral: {doc: ..., color: foreground}
      accent:  {doc: ..., color: accent}
```

A prop is either `required: true` or has a `default`; with neither it is optional and its value is `unset`. An `enum`
needs a default or `required`. Prop names must not reuse a common field (`id kind layout style a11y visible_when
enabled_when bindings events extensions variant size density color`), a slot name, `children`, `slots`, `part`, `if` or
`for`.

| Type | Value | Notes |
| --- | --- | --- |
| `number`, `integer` | numbers | `min`, `max`, `step`, `unit` (docs) |
| `boolean` | `true`/`false` | |
| `string` | short text (default max 256) | identifiers, enum-like free text |
| `text` | display text (default max 16384) | `max_length` strongly recommended |
| `enum` | one member of `values` | list or value table |
| `color` | theme token or `#rrggbb[aa]` | |
| `length` | number, `auto` or `{percent: n}` | same grammar as `layout.width` |
| `icon`, `asset` | package-relative asset path | |
| `state_key` | state key text | the only type usable with `{{x|auto}}` |
| `expression` | binding expression string | |
| `action`, `actions` | one action or a list | the usual screen actions |
| `object` | record | `fields:` of non-bindable props |
| `any` | string, number or boolean | |
| `list<T>` | list of `T` | **`max_items` is mandatory** (at most 512). `T` is a scalar type, the builtin `item` (`key text icon value enabled`) or a record declared under `types:` |

**Enum value tables.** A table gives every member a `doc` and optional scalar fields. Every member must define the same
fields. Each field becomes a template local `{{<prop>_<field>}}`: the chip's `tone` table above yields `{{tone_color}}`.
`variants` and `sizes` are value tables too (`{{variant_<field>}}`, `{{size_<field>}}`); a size must have a numeric `px`,
available as `{{size_px}}`. Derived names must not collide with a prop name.

**Bindable versus decode-time.** A prop marked `bindable: true` may instead be supplied through the node's `bindings` map
(`bindings: {text: "session.material"}`) and then stays live at runtime. Only `number integer boolean string text color
enum` props at the top level can be bindable. Every other prop is a constant fixed when the screen is decoded: that is
what lets `if`/`for` and table lookups be resolved before the screen runs. The rules the validator enforces:

* A bindable placeholder may appear only (a) as the whole value of a field that accepts a binding (`text`, `value`,
  `selected_key`, or a bindable prop of a nested library child), (b) inside an `=` expression, (c) in `bindings`,
  `visible_when` or `enabled_when`. Anywhere else it is `template_bindable`.
* In conditions a bindable prop can only be tested with `== unset` / `!= unset`, meaning "was a literal or a binding
  supplied", because the live value does not exist at decode time.
* A required bindable prop is satisfied by either the literal or a `bindings` entry.
* `a11y.label_from` must name a **non-bindable** `string`/`text` prop.

## The expansion template

`expand:` is one **root template node**: a primitive or library node whose fields may contain `{{placeholders}}`.

* The root takes the author's `id` and common fields (`layout style a11y visible_when enabled_when bindings events
  extensions`; author values win over template values for the same field, except that `visible`/`enabled` conditions are
  combined with AND).
* Every template node needs `part: <name>`; the root defaults to `root`. The part names the node's theme slot **and**
  its generated id: `<author id>.<part>` (inside a `for`: `<author id>.<part>.<index>`). Parts are unique per template.
* Template nodes carry **no `style:` and no `id:`**. All visual treatment goes through `parts` so a theme can override it
  (see below).
* Fields are those of the target primitive (see `contracts/schema/screen.schema.json`) plus the planned additions
  `canvas.view_box`, `canvas.fit` and the extended draw kinds (`ellipse polygon path group repeat triangle gradient_rect
  ring`) from spec sections 3 and 4. Library kinds can use other library kinds (depth limit 4, cycles are errors).

### Placeholders

`{{name}}` is replaced when the screen is decoded.

| Placeholder | Meaning |
| --- | --- |
| `{{prop}}` | the author's value or the default; `{{prop.field}}` for `object` props |
| `{{id}}` | the author's node id |
| `{{variant}}`, `{{size}}`, `{{size_px}}` | selected variant and size and the size's `px` |
| `{{<prop>_<field>}}`, `{{variant_<f>}}`, `{{size_<f>}}` | enum value-table fields |
| `{{density}}`, `{{color}}` | only when listed in `common` |
| `{{item}}`, `{{item.index}}`, `{{item.field}}` | inside `for: {each: list, as: item}` |
| `{{state.<name>}}` | lookup expression of the state value, `{{state.<name>.key}}` its key, `{{state.<name>.scope}}` its scope |
| `{{slots.<name>.count}}` | number of authored nodes in a slot |

A placeholder that is the **whole** string keeps its type (`gap: "{{size_gap}}"` becomes the number 6); inside a longer
string it is converted to text. If an optional prop is unset and its placeholder is the whole value of a field, the field is
dropped. Placeholders may also appear in `parts` styles and in `state.<name>.key`.

### Conditions (`if`, `when`)

`if:` on a template node, `when:` on a draw item (a draw item's own `if:` stays a *runtime* expression) and `if:` on a slot
reference are decode-time conditions. Grammar: placeholders, quoted strings, numbers, `true`/`false`, `unset`, the
operators `== != < <= > >= && || !` and parentheses.

```yaml
if: "{{closable}} == true"
if: "{{title}} != unset || {{icon}} != unset"
if: "{{slots.actions.count}} > 0"
```

### Repeating: `for`

```yaml
- kind: container
  part: row
  for: {each: items, as: item}      # `items` must be a list prop; the variable name must be new
  children:
    - {kind: text, part: label, text: "{{item.text}}"}
```

Generated ids become `<id>.row.0`, `<id>.row.1`, ... The worst case is computed by multiplying by the list's
`max_items`, which is why lists must be bounded.

### Expressions (`=`)

A field value that starts with `=` is a runtime expression of the extended binding grammar (spec section 4: ternary,
`min max clamp abs ... fmt concat`, identifiers `w h`). Placeholders inside it are substituted textually: a literal prop
becomes its text, a bindable prop that was **bound** becomes `(<binding expression>)`. This is how a ring angle follows a
live value:

```yaml
end_angle: "=-90 + 360 * clamp(({{value}} - {{min}}) / ({{max}} - {{min}}), 0, 1)"
```

String-valued props are not substituted into expressions (quoting would be ambiguous); keep them non-bindable and use them
in plain fields.

### Wave 6 template additions (spec section 10)

* **Decode-time arithmetic.** `{{= expr}}` folds to a constant: `width: "{{= cols * 40 + (cols - 1) * 8}}"`, `text: "{{= if(n > 1, 'items', 'item')}}"`.
  Operators `+ - * / %`, comparisons, `&& || !`, `min max abs floor ceil round clamp`, `len(prop)` and `if(c, a, b)`. Names are props,
  `{{size_*}}` locals and loop variables; bound props and state lookups are errors (use runtime expressions for those).
* **Counted loops.** `for: {count: "{{n}}", as: i, max: 12}` repeats n times with `{{i}}` = 0-based index. Both loop forms expose
  `{{i.index}}`, `{{i.first}}`, `{{i.last}}`, `{{i.count}}` (this is how a timeline stops its connector after the last entry).
* **Per-item state.** `state.<name>.per_item: true` gives every loop iteration its own key (`<key>.0`, `<key>.1`, ...), seeded with the default.
* **Defaults with named keys.** A `state` default now seeds the key even when the author passes a `state_key` prop. Session-scope
  defaults are collected into the screen's `session_defaults`.
* **Conditional emit.** `{emit: change, if: "screen.armed == true"}` runs the author's actions for `change` only when the condition holds
  (it is AND-combined into each spliced action's `if`). Any template action may carry `if:`.
* **Runtime expressions** now include `??` (lazy fallback, use `({{value}}) ?? ''` for optional bound props), `time.ms/.s/.frame`, member access
  (`machine.alarms.0.code`), `sum min_of max_of avg join substr split contains lower upper len` and the color functions in every scope.
* **Layout and text** fields usable in templates: `margin`, `aspect_ratio`, percent `min_*`/`max_*`, `bindings.grow|width|...` for bound sizes,
  `wrap`, `max_lines`, `overflow: ellipsis`, `text_align`, `animate: {fps}`, and the actions `start_timer`/`cancel_timer` (toast auto-dismiss, hold buttons).
* **Limits** rose to 48 parts and 16 state entries per kind. `expansion_report(screen)` lists the nodes each component contributed to a screen.
* **Pitfalls kept.** String props are still not substituted into runtime expressions (quoting is ambiguous); a `: !(` or `: *` inside a
  double-quoted scalar is now accepted by the YAML linter.

### Slots (child nodes)

```yaml
slots:
  children: {doc: The main content, max_items: 32}
  actions:  {doc: Optional action row, max_items: 4}
```

Authors write slots as top-level lists of the same name (`children:` for the default, `actions:` for another). In the
template, `- slot: children` splices them in (only `if` is allowed beside `slot`); each declared slot must be placed
exactly once.

### Events

```yaml
events:
  close: {doc: Raised when the operator activates the close control.}
```

In the template, `{emit: close}` stands for "the author's actions for `events.close`" and is replaced by them. Primitive
events a template attaches itself (`activate`, `change`, ...) must exist on that primitive. Every declared event must be
emitted somewhere, and every `emit` must name a declared event.

### State

```yaml
state:
  dismissed: {scope: screen, default: false, doc: True after the operator dismissed the chip.}
```

Each state entry creates a `state_defaults` key named `<id>.<name>` unless `key:` is set; `key` may use placeholders and,
for a `state_key` prop, the filter `{{prop|auto}}` ("the author's key, or the generated one"). Defaults may not reference
bindable props.

## Parts and theme slots

```yaml
parts:
  root:
    doc: The card surface.
    defaults: {background: surface, border_color: border, border_width: 0, radius: control}
    variants:
      outlined: {background: transparent, border_width: thin}
```

A **part** is a theme slot. Properties: `background foreground border_color border_width radius text_role opacity`. Values
are core tokens (colors `background surface foreground accent error disabled border success warning focus raised muted
on_accent diagram danger_surface` plus the additive planned ones; text roles `body title label mono metric section caption
compact_title button tiny_title tiny_button micro`; radii `none control panel`; borders `thin strong`), `#rrggbb[aa]`,
numbers, or placeholders. The validator rejects unknown tokens.

Resolution (done by the cores): the node's own `style` > `theme.components.<kind>.<part>` > the variant override here >
`defaults` here > core colors. `root` must be declared; every declared part must be used by a template node, or by a draw
color.

Draw colors can read a part so canvases are themable: `color: "part:track"` (foreground) or `"part:track.background"`.

## Variants and sizes

`variants: {default: x, values: {x: {doc: ...}}}` adds a `variant` field to the node; `sizes` adds `size`. Part `variants`
keys must be declared variants. Fields in the value tables become placeholders (see above). `density` and `color` are
opt-in through `common: [density, color]`.

## Accessibility, panels, safety


Project-wide UI feedback applies to each relevant component consumer and authored size variant. For the R40 reference-pending indicator, use the actual typed request-owner state and the existing icon slot; do not infer the request from text, modify authorization, or replace every generic busy indicator. The desired design and evidence gates live in the [screen design rules](../../docs/screen-design-rules.md) and [V08 source/evidence note](../../docs/research/v08-reference-spinner.md); the candidate is not yet a verified component/runtime contract. Before changing a common component, audit exact consumers and matched before/after evidence.

* `a11y.role` (ARIA-like role, fixed list in the schema) is applied to the generated root; `label_required: true` means the
  author must supply `a11y.label`; `label_from: <prop>` derives the label from a literal text prop; `keyboard` documents
  focus behavior for the manual.
* `panels.round` and `panels.small` are documentation: how the component behaves on round panels (safe circle) and small
  displays.
* `actuates: true` marks components that can move or energise a machine; it requires a `safety` paragraph describing
  confirmation and authority behavior. Both are shown on the manual page.

## Add a component end to end

1. **Pick** the category and a kind name (`layout/stat.yaml` -> `kind: stat`, in `contracts/components/layout/` or the
   matching category directory).
2. **Write the entry.** Copy the closest seed (`display/chip.yaml` for icon plus text plus event, `layout/card.yaml` for
   slots, `display/progress_circular.yaml` for a canvas drawing) and change it. Start from `props`, `parts` and `expand`.
3. **Write the examples.** `example.minimal` is the smallest valid node of your kind; `example.complete` uses most props,
   one binding and, for container-like kinds, nested children. Both are authored screen YAML (never `{{...}}`), validated
   against the generated screen schema.
4. **Build.** `bun run components:build`. Fix reported problems (see the code table); nothing is written until the whole
   registry validates.
5. **Review the generated page** `docs/ui-manual/pages/components/<kind>.md` and the diff of
   `contracts/schema/screen.schema.json`.
6. **Run the tests** `bun run test:components`, and the screen/core tests of the cores (they consume
   `packages/contracts/src/component_registry.ts` and the `.inc`).
7. **Commit** the YAML *and* all regenerated files together. `bun run components:check` in CI fails if any is stale.

Naming and design rules of thumb: expose the few props an operator-facing author actually changes; keep text props
bounded; make anything that can actuate a machine require explicit confirmation by composition (hold-to-confirm and the
like), never by a lone tap target; put every color in a part so all four themes can restyle it; keep the worst-case node
count small (a typical component is 2 to 8 nodes).

## Limits

| Limit | Value |
| --- | --- |
| Nodes one component may expand to (worst case, `for` multiplies by `max_items`, slots count 0) | 512 |
| Library-in-library nesting depth | 4 |
| Theme parts per component | 48 (was 24 before Wave 6) |
| Declared `state` entries per component | 16 (was 8 before Wave 6) |
| Loop nesting inside one template (`for`) | 3 deep; `for.count` and `for.each` iterate at most `max_sequence_items` (default 4096; expansion also stops at the node budget) |
| Arithmetic nesting in one `{{= expr}}` | 16 levels, 256 characters |
| Expansion budget per **screen** (all library components together, runtime limit `max_expanded_nodes`) | 512 nodes; a decode error names the largest contributors, and `expansion_report(screen)` returns the full per-component count |
| `max_items` of a list prop | 512 |
| One registry kind in the C++ bundle (runtime JSON, bytes) | below 60000 |
| Enum members / value-table rows | 32 members; each row holds `doc` plus up to 15 fields |

## Generated outputs

Never edit these; the build rewrites them and `--check` reports drift.

| File | Content |
| --- | --- |
| `contracts/components/registry.json` | Canonical full registry: sorted keys, two-space JSON, trailing newline, `sha256` of the compact canonical JSON of `{components, kinds, schema_version}`. Keeps all prose. |
| `packages/contracts/src/component_registry.ts` | `COMPONENT_REGISTRY: ComponentRegistry` (type from `components.ts`) and `COMPONENT_REGISTRY_SHA256`. **Runtime projection**: prose (`doc description summary title keywords panels safety example caption keyboard`) is removed. Imports nothing from Bun. |
| `contracts/native/include/smoothie_control/component_registry.inc` | C++17 header: one raw string literal `R"sc_registry(...)sc_registry"` per kind (ASCII, canonical runtime JSON, each below 60000 bytes), sorted `kIndex[] = {kind, json, offset}`, `find_component_json(kind)`, `kRegistrySha256`. The build fails if a chunk is too big or the delimiter occurs. No longer compiled into the core: it is the oracle of the binary-registry qualification cases. |
| `contracts/components/out/component-registry.screg` | The runtime projection as the binary registry SCRG v1 (layout below). |
| `contracts/native/include/smoothie_control/component_registry.bin.inc` | C++17 header with the same bytes: `alignas(4) kBytes[kByteCount]`, `kComponentCount`, `kRegistrySha256` (canonical JSON digest, as above) and `kBinarySha256` (digest of the `.screg` bytes, the registry digest compiled screen packs record). `native/core/src/generated_registry.cpp` compiles it into the firmware; `BinaryComponentRegistry` decodes one kind on first use and keeps it in a bounded least-recently-used cache. |
| `contracts/schema/screen.schema.json` | `$defs/library_component` (common fields + `kind` enum + one `if kind then $ref` per kind, `unevaluatedProperties: false`), `$defs/components` (per-kind prop schemas, a container, not a schema), `$defs/library_types` (shared types) and one `{"$ref": "#/$defs/library_component"}` as the last `$defs/node.oneOf` alternative. The twelve primitive variants are untouched. |
| `docs/ui-manual/assets/schemas/screen.schema.json` | Copy served by the manual (identical). |
| `docs/ui-manual/pages/components/<kind>.md` | One page per kind: purpose, minimal example, props, value tables, variants/sizes, slots, theme parts and tokens, events, state, accessibility, panel notes, safety, complete example, expansion template with worst-case node count. Liquid-sensitive text is wrapped in `{% raw %}`. |
| `docs/ui-manual/pages/component-gallery.md`, `pages/components.md` | Gallery (minimal example per kind, by category) and the catalogue (12 primitives + library tables). |
| `docs/ui-manual/_data/navigation.yml` | A block between `# BEGIN generated` / `# END generated` markers before the *Guides* group: "Component library" (gallery) and one "Library: <category>" group per category. Hand-written groups are never touched. |

### Binary registry layout (SCRG v1)

All integers little endian. Encoder: `lib/registry_binary.ts` (with a reference decoder used by the tests); firmware
decoder: `native/core/src/registry_binary.cpp`, which checks the whole layout once and rejects the registry on any
structural error, and bounds-checks each record when the kind is first used.

| Part | Content |
| --- | --- |
| Header (32 bytes) | `"SCRG"`, u16 version `1`, u16 flags `0`, then u32 `kind_count`, `string_count`, `string_table_offset` (always 32), `kind_index_offset`, `records_offset`, `total_bytes`. |
| String table | `u32 end[string_count]` (cumulative byte ends), then the UTF-8 bytes. Every key, kind name and string value once, sorted by byte order. |
| Kind index | `kind_count` entries of 12 bytes `{u32 name_string, u32 record_offset, u32 record_bytes}`, sorted by name; records are contiguous and fill the file. |
| Record | One value: tag byte `0` null, `1` false, `2` true, `3` zigzag LEB128 integer (safe integers), `4` f64, `5` string id (LEB128), `6` array (count, items), `7` object (count, then key id and value pairs with increasing key ids). Depth at most 96. |

After `components:build`, run `python3 docs/ui-manual/scripts/generate_reference.py` to refresh the field-reference pages
(it skips the generated `components` and `library_types` containers).

`--check` compares what the build would write with the files on disk and fails (exit 1) on any missing or stale file, or
on a generated page whose kind was removed. It never writes.

## Cross-check error codes

Each problem is one JSONL `error` object with `code`, `kind`, `path` (JSON pointer into the entry) and `source` file.

| Code | Meaning |
| --- | --- |
| `yaml_parse` | The file is not valid restricted YAML (duplicate key, anchor, tab, ...). |
| `file_shape`, `file_name` | Wrong top-level shape, or the file name does not match the kind or category. |
| `schema` | The entry violates `registry.schema.json` (message says where). |
| `duplicate_kind`, `primitive_kind` | Kind defined twice, or it equals a primitive name. |
| `prop_reserved`, `prop_slot_clash`, `prop_derived_clash` | A prop name collides with a common field, a slot, or a derived `<prop>_<field>` local. |
| `prop_required_default` | A prop is both `required` and defaulted. |
| `prop_enum_values`, `prop_enum_default` | Enum without `values`, or without default/required; `values` on a non-enum. |
| `prop_default_type`, `prop_range` | Default does not fit the type or range; `min`/`max`/`max_length` on a wrong type. |
| `prop_list_bounds`, `prop_list_type` | List without `max_items`, `max_items` on a non-list, or an unknown item type. |
| `prop_object_fields`, `prop_bindable_type` | `object` without `fields`; a bindable prop of a type that cannot bind or nested. |
| `table_fields_inconsistent` | Value-table members define different fields. |
| `common_without_section`, `variants_default`, `sizes_default`, `sizes_px` | Variant/size sections inconsistent. |
| `part_root`, `part_unknown`, `part_unused`, `part_duplicate` | Part declared/used inconsistently. |
| `part_variant`, `part_property`, `part_token`, `part_color` | Bad variant key, property name, token, or `part:` color. |
| `template_node`, `template_kind`, `template_field`, `template_slot` | Template node shape, unknown kind, field not valid for that kind, or extra keys on a slot reference. |
| `template_style`, `template_id`, `template_part`, `template_root_part`, `template_root_slot` | Forbidden `style`/`id`; missing or illegal `part`; root rules. |
| `template_placeholder` | Unknown or malformed `{{placeholder}}`. |
| `template_bindable` | A bindable prop used where only a decode-time value works. |
| `template_if`, `template_if_bindable`, `template_for` | Bad condition or `for`; bindable prop compared with a value. |
| `template_expression` | Malformed `=` expression (unbalanced parentheses, stray operators). |
| `template_events`, `template_event_name`, `template_emit`, `event_unknown`, `event_unused` | Event handling inconsistencies. |
| `template_bindings`, `template_binding_name` | `bindings` not a map, or binds a field the target cannot bind. |
| `template_draw` | Unknown draw kind or malformed draw list. |
| `template_missing_prop` | Nested library node lacks one of its required props. |
| `slot_unknown`, `slot_duplicate`, `slot_unused` | Slot placement problems. |
| `state_auto` | `{{x|auto}}` on something that is not a `state_key` prop. |
| `a11y_label_from`, `actuates_safety` | `label_from` target invalid; `actuates` without `safety`. |
| `template_budget`, `template_depth`, `template_cycle` | Expansion exceeds 512 nodes, nests deeper than 4, or recurses. |
| `example_placeholder`, `example_kind`, `example_schema` | Examples contain `{{`, are another kind, or do not validate against the generated screen schema. |
| `native_chunk_size`, `native_delimiter`, `native_empty` | C++ bundle cannot be emitted. |

## Deviations from the spec and open issues

Format decisions that differ from the examples in the spec (the spec text is sketchy there), all announced in the chatroom:
props are authored flat; `expand` is a mapping with a single root rather than a list; `parts`, `events` and `slots` are
maps with documentation rather than bare name lists; template nodes use `part:` and carry no `style`; decode-time
conditions use `if`/`when` with a closed grammar; enum value tables and `types` were added to keep templates free of
arithmetic.

Open issues for the core:

* `a11y.role`/`label_from`/`label_required` of an entry need support in the expander (the role would be written to the
  generated root's `a11y`).
* A state key `<id>.<name>` contains a dot while lookup grammar allows simple identifier segments; the expander must
  either encode the key or allow it in `set_state`.
* The extended draw kinds, `canvas.view_box`/`fit`, `ring`, ternary and function calls used by `progress_circular` are not in
  `screen.schema.json` yet. Until they are, the registry validator allows them (`lib/vocabulary.ts`) and generated
  examples avoid them; remove the entries there when the schema carries them.
* `fmt(value, digits)` and `concat(a, b)` in `progress_circular` assume the signatures of spec section 4.

Notes on the panel components added after the first library (`rating`, `tooltip`, `popover`, `speed_dial`,
`date_picker`; deviations from a desktop component library, all documented in each description):

* **No anchored overlays.** An overlay is laid out against the whole safe rect and a child never paints outside its
  parent, so `tooltip` and `popover` wrap the region they explain and draw inside that wrapper. The wrapper reserves a strip
  with `clearance`; with 0 the bubble is cut off at the edge of the wrapped region. `speed_dial` is a full-cover absolute
  container whose button sits in a chosen corner of the parent.
* **No hover, long-press or focus events.** `tooltip` and `popover` open on tap (or `open_key` from an action) and a
  tooltip hides after `duration_ms` through a timer. Timers are started only by the tap, never by an action that sets
  `open_key`. A timer's `then` list cannot contain `emit`, so `hide` is not raised when the timer ends the tooltip.
* **Dates are counted from the year 2000.** A bindable number is bounded to +/-16777216, so `date_picker` stores
  `(year - 2000) * 10000 + month * 100 + day` (26 October 2026 is `261026`), valid for 2000 to 2099. It has no wall clock
  in the template language, so `initial` stands in for "today". Binding expressions are limited to 2048 tokens, which is
  why the grid is one canvas with a 7x6 draw loop rather than 42 buttons.
* **Icons come from the packaged tabler set** (`assets/icons/tabler/png`); there is no `plus` or `pencil` icon, so the
  examples use `tools`, `focus-2`, `file` and the player icons.
