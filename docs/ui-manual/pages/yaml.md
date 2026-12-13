---
title: "Restricted YAML"
section: "Reference"
description: "Portable content uses a deliberately bounded YAML subset."
permalink: /pages/yaml/
---

## Supported data

Use UTF-8 text, space indentation, mappings, sequences, booleans, null, finite decimal numbers and strings. Block mappings and sequences are easiest to read. Single-line flow mappings and arrays are also supported.

```yaml
schema_version: "0.1"
id: yaml_example
state_defaults:
  enabled: true
  target: 200
  name: "3D printer"
  empty: null
root:
  id: root
  kind: text
  text: |-
    First line
    Second line
```

Double-quoted strings use JSON-style escaping. Single-quoted strings use doubled single quotes. Quote versions, numeric-looking labels and strings containing structural punctuation. `3D printer` begins like a number and should be quoted. A schema version written as `0.1` is a number and fails the required string check.

Literal `|` and folded `>` block strings support ordinary, strip (`-`) and keep (`+`) chomping, and an optional indentation indicator (`|2`, `>2-`, `>-2`): the digit is the number of spaces of text indentation relative to the key, which keeps leading spaces on the first line. Comments outside quoted strings and block strings begin with `#`.

Use a folded strip block (`>-`) for any text that does not fit comfortably on one line, such as an expression in `enabled_when`, `visible_when` or `disabled_reason`, or a long caption. The reader joins the lines with single spaces and drops the final newline, so the value is exactly what the one-line quoted form would give, and expressions need no `\"` escapes:

```yaml
enabled_when: >-
  machine.connection_state == "connected" &&
  machine.capabilities.set_output == true
```

Folding follows the YAML specification. A single line break between two ordinary lines becomes one space; n blank lines become n newlines; lines that start with a space or are indented further keep their line breaks. Use a literal `|` block when line breaks matter, for example in SVG markup or text with several lines. A literal block keeps its final newline unless you write `|-`.

Identifier-like fields (`id`, `kind`, `key`, paths, package and plugin names, units and similar) must stay on one line without control characters. A `|` block would end in a newline and is rejected there; use `>-` or a plain scalar.

Multi-line plain, single-quoted and double-quoted scalars (a string continued on the next line without `|` or `>`) are not supported and fail with an error that suggests a block string.

## Repeating a row

A child node may carry `repeat` to appear once per item of a list the machine reports:

```yaml
repeat: {items: "machine.devices.fan", max: 16}
id: fan_switch
kind: switch
bindings: {value: "($item.value ?? 0) > 0"}
```

`$item` reads the current item, `$index` is its position, `$number` (as a whole string) becomes that position as a number, and each `id` gets the suffix `_0`, `_1`, and so on. Copies without an item are hidden. Every copy counts toward the screen's element limit.

## Unsupported constructs

There are no anchors, aliases, merge keys, custom tags, includes, executable templates or multi-document streams. Do not add `---` or `...` YAML document markers to a panel file. Tabs are not indentation. Flow values must stay on one line; trailing commas and empty flow entries are rejected.

```yaml
# Invalid panel syntax:
# shared: &button {kind: button}
# copy: *button
# root: !include home.yaml
```

The manual's Markdown pages use Jekyll front matter. That is documentation infrastructure, not part of the panel language.

## Numbers and keys

Numbers use decimal syntax with optional exponent. There is no hexadecimal, leading-plus form, NaN or Infinity. Integers must be exactly representable; an underflowing nonzero decimal is rejected rather than repaired to zero. Duplicate mapping keys and reserved keys `__proto__`, `prototype`, `constructor` and `<<` are rejected.

## Validate in two stages

Parsing verifies the data language. Typed decoding then verifies permitted fields, primitive-specific properties, ranges, paths and expressions. A syntactically valid mapping can still fail because `button.children` or `style.font_size` is unsupported.

The [field reference](../schema-reference/) describes accepted fields. Treat parser line/column information as the location of the rejected content, then correct the first error and retry. An editor's general YAML checker cannot establish compatibility by itself.
