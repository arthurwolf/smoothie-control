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
| `components` | no | object; max properties 256 |
| `ramps` | no | object; max properties 32 |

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
