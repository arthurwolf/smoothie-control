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

Literal `|` and folded `>` block strings support ordinary, strip (`-`) and keep (`+`) chomping. Folded strings join suitable adjacent lines with spaces; use literal strings when line breaks matter. Comments outside quoted strings begin with `#`.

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
