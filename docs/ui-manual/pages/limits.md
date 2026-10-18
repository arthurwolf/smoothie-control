---
title: Resource limits
section: Reference
permalink: /pages/limits/
---

## Shared defaults

Generated from `DEFAULT_LIMITS` in the canonical contracts. These are defaults, not a guarantee that every host admits the same memory/time budget. Hosts may choose tighter limits, and plugins/transports have additional budgets.

| Budget | Default |
| --- | --- |
| `max_document_bytes` | 262,144 |
| `max_depth` | 32 |
| `max_nodes` | 1,024 |
| `max_mapping_properties` | 256 |
| `max_sequence_items` | 4,096 |
| `max_string_bytes` | 16,384 |
| `max_binding_depth` | 32 |
| `max_binding_operations` | 2,048 |
| `max_navigation_depth` | 32 |
| `max_theme_depth` | 32 |
| `max_pending_effects` | 256 |
| `max_package_files` | 4,096 |
| `max_package_bytes` | 67,108,864 |
| `max_asset_bytes` | 8,388,608 |
| `max_actions_per_dispatch` | 64 |
| `max_dialogs` | 8 |
| `max_draw_primitives` | 4,096 |
| `max_dirty_regions` | 64 |
| `request_timeout_ms` | 30,000 |
| `max_path_segments` | 512 |
| `max_repeat_count` | 512 |
| `max_group_depth` | 8 |
| `max_expanded_nodes` | 512 |
| `max_expansion_depth` | 4 |
| `max_svg_bytes` | 16,384 |
| `max_draw_operations` | 262,144 |
| `max_flattened_points` | 2,048 |
| `max_animation_fps` | 10 |
| `max_timers` | 8 |
| `max_text_lines` | 16 |

## Settings and host roots

These bounds come from the settings contract rather than `DEFAULT_LIMITS`. A host may be tighter. See [Settings and config.yaml](../settings/) and [Network status and live data](../network-and-live/).

| Subject | Bound |
| --- | --- |
| `set_setting.key` | Dotted lowercase segments `[a-z][a-z0-9_]*`, at most 8 segments and 64 UTF-8 bytes |
| `settings`, `network`, `live` | One JSON object each, replaced as a whole and within the shared document limits above |
| `network.networks` | At most 16 entries, strongest first |
| `wifi.ssid` | 1 to 32 bytes |
| `wifi.password` | 0 to 63 bytes |
| `display.brightness` | 5 to 100 |
| `display.timeout_s` | 0 to 3600 |
| Live HTTP responses (device) | At most 4 KiB per body, 5 second timeout |

## What is counted

Document/string/asset/package sizes are byte budgets. Nodes include all variant roots during decoding. Mapping properties, sequence items and depth bound untrusted input. Binding operations/depth bound evaluation. Navigation/theme depth bound retained chains. Pending effects, actions, dialogs and drawing commands bound runtime work. `request_timeout_ms` is milliseconds in the host monotonic clock.

## Failure is explicit

An oversized document or image must fail before unbounded allocation. A saturated queue must not silently lose a terminal result. Do not increase limits simply to hide a malformed package; first reduce unnecessary duplication or asset dimensions. Native memory qualification remains target-specific.
