---
title: Theme field reference
section: Reference
permalink: /pages/theme-reference/
---

These tables are generated from the canonical schema-0.1 JSON Schema. The typed core decoder additionally enforces semantic conditions such as ID uniqueness, legal primitive-specific fields, variant focus presence, action/path validation and resource budgets. A JSON Schema check alone does not establish package activation or machine authority.

[Download the exact JSON Schema]({{ '/assets/schemas/theme.schema.json' | relative_url }}). The [format overview](../schema-reference/) links the practical guides and explains the relationship between these tables and runtime behavior.

## theme

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `schema_version` | yes | exactly "0.1" |
| `id` | yes | string; min characters 1; max characters 16384 |
| `extends` | no | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `colors` | yes | object; max properties 256 |
| `text` | yes | object |
| `spacing` | yes | object; max properties 256 |
| `radii` | yes | object; max properties 256 |
| `borders` | yes | object; max properties 256 |
| `focus` | yes | object; max properties 256 |
| `states` | yes | object; max properties 256 |
| `sound` | yes | object; max properties 256 |
| `sizing` | no | object; max properties 256 |
| `insets` | no | object; default padding of controls, see below |
| `components` | no | object; max properties 256 |
| `ramps` | no | object; max properties 32 |

## theme.insets

Default padding in pixels for controls, one horizontal and one vertical value per kind: `button_x`, `button_y`, `toggle_x`, `toggle_y`, `text_input_x`, `text_input_y`, `number_input_x`, `number_input_y`, `list_x`, `list_y`. A node that authors `layout.padding`, including `0`, ignores them, and so do rows, columns and text. The padding shrinks where a control is too small to hold one line of content plus the padding. A size class can override any value with its own `insets`.

## theme.focus

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `color` | yes | string; pattern constrained (see schema download) |
| `width` | yes | number; min 0; max 64 |

## theme.states

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `disabled_opacity` | yes | number; min 0; max 1 |
| `busy_label` | yes | string; min characters 1; max characters 16384 |
| `error_label` | yes | string; min characters 1; max characters 16384 |

## theme.sound

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `enabled` | yes | boolean |
| `volume` | yes | number; min 0; max 1 |

The device's own sound setting is the master switch: a theme can only silence sounds (`enabled: false`) or lower them (the quieter of the two volumes plays).

`states.error_label` is the short text shown on an input when its full error message does not fit.

Layout `padding`, `margin` and `gap` may name a `spacing` size instead of giving pixels. `none` 0, `small` 4, `snug` 6, `medium` 8, `roomy` 10, `wide` 12, `large` 16 and `extra` 24 work under every theme; a theme or size class may override them.

## Display density, touch size and language

A display with a known pixel density enlarges `sizing.minimum_target` to at least 7 mm; controls grow to it where the screen has room. Panels much denser than 7.5 px/mm also scale text, spacing and insets. Without a known density nothing changes.

A language catalogue is a YAML file with `direction` (`ltr` or `rtl`) and `strings`, mapping the English text to its translation; missing entries stay English. On the ESP32 put it at `i18n/<name>.yaml` on the SD card and write `<name>` into `i18n/selected`; it applies at start-up. In the web app choose it under Appearance, Language (stored in the browser, applied after a reload). A translated button label never makes its button wider than the English label did; it wraps or is cut inside it. The panel fonts cover ASCII and a few symbols only, so accented and non-Latin text does not render there. Text composed from live values is not translated.

## theme.size_classes

A list of at most 16 entries. The first entry whose viewport conditions all match the screen overrides the theme; later entries are ignored. Resizing the viewport selects again.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `min_width`, `max_width`, `min_height`, `max_height` | no | number; inclusive bounds on the viewport |
| `density` | no | number; exact match |
| `shape` | no | `rect` or `round` |
| `spacing`, `radii` | no | token name to number; replaces the theme's tokens of the same name |
| `text_roles` | no | role name to the role whose size and weight it takes |
| `short_labels` | no | boolean; text and button nodes with `short_text` show it |

A screen's `layout.gap` and `layout.padding` accept a spacing token name instead of a number (a padding token applies to all four sides). An unknown token leaves the value at zero. A `text` binding takes precedence over `short_text`.

```yaml
spacing: {gutter: 8}
size_classes:
  - max_width: 319
    spacing: {gutter: 3}
    short_labels: true
```
