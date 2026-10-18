---
title: Package field reference
section: Reference
permalink: /pages/package-reference/
---

These tables are generated from the canonical schema-0.1 JSON Schema. The typed core decoder additionally enforces semantic conditions such as ID uniqueness, legal primitive-specific fields, variant focus presence, action/path validation and resource budgets. A JSON Schema check alone does not establish package activation or machine authority.

[Download the exact JSON Schema]({{ '/assets/schemas/package.schema.json' | relative_url }}). The [format overview](../schema-reference/) links the practical guides and explains the relationship between these tables and runtime behavior.

## package

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `schema_version` | yes | exactly "0.1" |
| `package_id` | yes | string; min characters 1; max characters 16384 |
| `package_version` | yes | string; min characters 1; max characters 16384 |
| `entry_screen` | yes | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `files` | yes | array; min items 1; max items 4096; items: object; max properties 256 |
| `theme` | no | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `required_capabilities` | no | array; max items 4096; items: string; min characters 1; max characters 16384 |
| `plugins` | no | array; max items 4096; items: object; max properties 256 |

## package.files item

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `path` | yes | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `byte_length` | yes | integer; min 0; max 9007199254740991 |
| `sha256` | yes | string; pattern constrained (see schema download) |
| `media_type` | yes | string; min characters 1; max characters 16384 |

## package.plugins item

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `wasm_path` | yes | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `permissions` | yes | array; max items 13; items: scene / navigation / dialogs / state / assets / sound / machine.observe / machine.movement / machine.homing / machine.output / machine.console / machine.job / machine.connection |
| `limits` | no | object |

## package.plugins item.limits

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `max_module_bytes` | no | integer; min 1; max 9007199254740991 |
| `max_memory_pages` | no | integer; min 1; max 9007199254740991 |
| `max_stack_bytes` | no | integer; min 1; max 9007199254740991 |
| `max_guest_calls` | no | integer; min 1; max 9007199254740991 |
| `max_event_bytes` | no | integer; min 1; max 9007199254740991 |
| `max_queue_depth` | no | integer; min 1; max 9007199254740991 |
| `max_handles` | no | integer; min 1; max 9007199254740991 |
| `max_asset_bytes` | no | integer; min 1; max 9007199254740991 |
| `max_scene_nodes` | no | integer; min 1; max 9007199254740991 |
| `execution_timeout_ms` | no | integer; min 1; max 9007199254740991 |
