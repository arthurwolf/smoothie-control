---
title: Screen field reference
section: Reference
permalink: /pages/screen-reference/
---

These tables are generated from the canonical schema-0.1 JSON Schema. The typed core decoder additionally enforces semantic conditions such as ID uniqueness, legal primitive-specific fields, variant focus presence, action/path validation and resource budgets. A JSON Schema check alone does not establish package activation or machine authority.

[Download the exact JSON Schema]({{ '/assets/schemas/screen.schema.json' | relative_url }}). The [format overview](../schema-reference/) links the practical guides and explains the relationship between these tables and runtime behavior.

## screen

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `schema_version` | yes | exactly "0.1" |
| `id` | yes | string; min characters 1; max characters 16384 |
| `root` | yes | reference node |
| `parameters` | no | object; max properties 16 |
| `title` | no | string; min characters 1; max characters 16384 |
| `theme` | no | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `variants` | no | array; max items 4096; items: object; max properties 256 |
| `initial_focus` | no | string; min characters 1; max characters 16384 |
| `state_defaults` | no | object; max properties 256 |
| `on_enter` | no | array; max items 64; items: reference action |
| `on_leave` | no | array; max items 64; items: reference action |
| `extensions` | no | object; max properties 256 |
| `animate` | no | object; max properties 256 |
| `session_defaults` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## screen.variants item

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `when` | no | string |
| `priority` | no | integer; min -2147483648; max 2147483647; default 0 |
| `min_width` | no | number; min 0; max 16777216 |
| `max_width` | no | number; min 0; max 16777216 |
| `min_height` | no | number; min 0; max 16777216 |
| `max_height` | no | number; min 0; max 16777216 |
| `density` | no | number; min 0; max 16777216 |
| `shape` | no | rect / round |
| `root` | yes | reference node |

## screen.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## gesture_action alternative 1

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | none / home / history_back / previous_screen / favorites / context_menu / screen_context_menu / item_help / gesture_help / fine_coarse / reset_default / revert_edit / first / last / machine_controls / brightness |

## gesture_action alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "parent" |
| `levels` | yes | integer; min 1; max 32 |

## gesture_action alternative 3

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "open_screen" |
| `path` | yes | string; min characters 1; max characters 256; pattern constrained (see schema download) |

## gesture_action alternative 4

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "run_macro" |
| `macro_id` | yes | string; pattern constrained (see schema download) |

## gesture_action alternative 5

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "increment" |
| `value` | yes | number; max 1000000000 |

## gesture_action alternative 6

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "brightness_presets" |
| `values` | yes | array; min items 1; max items 16; items: number; min 0; max 100 |

## gesture_action alternative 7

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "reorder" |
| `operation` | yes | open / select / move_up / move_down / save / cancel |
| `id` | no | string; min characters 1; max characters 128; pattern constrained (see schema download) |

## intent alternative 1

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "connect" |

## intent alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "disconnect" |

## intent alternative 3

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "refresh_status" |

## intent alternative 4

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "query" |
| `query_kind` | yes | one of: string; min characters 1; max characters 16384; reference event_expression |

## intent alternative 5

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "home" |
| `axes` | yes | one of: array; max items 4096; items: string; min characters 1; max characters 16384; reference event_expression |

## intent alternative 6

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "jog" |
| `axis` | yes | one of: string; min characters 1; max characters 16384; reference event_expression |
| `delta` | yes | one of: number; min -16777216; max 16777216; reference event_expression |
| `feed_rate` | yes | one of: number; max 16777216; reference event_expression |

## intent alternative 7

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_output" |
| `output_id` | yes | string; min characters 1; max characters 16384 |
| `value` | yes | one of: number; min -16777216; max 16777216; reference event_expression |
| `unit` | yes | string; min characters 1; max characters 16384 |

## intent alternative 8

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "job_list" |

## intent alternative 9

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "job_select" |
| `path` | yes | one of: string; min characters 1; max characters 16384; reference event_expression |

## intent alternative 10

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "job_start" |

## intent alternative 11

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "job_pause" |

## intent alternative 12

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "job_resume" |

## intent alternative 13

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "job_cancel" |
| `path` | no | one of: string; min characters 1; max characters 124; reference event_expression |

## intent alternative 14

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "stop" |

## intent alternative 15

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "console_command" |
| `text` | yes | one of: string; min characters 1; max characters 16384; reference event_expression |

## intent alternative 16

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_override" |
| `target` | yes | feed / speed / flow |
| `percent` | yes | one of: number; min 1; max 1000; reference event_expression |

## intent alternative 17

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_babystep" |
| `axis` | yes | string; min characters 1; max characters 16384 |
| `delta` | yes | one of: number; min -16777216; max 16777216; reference event_expression |

## intent alternative 18

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_z_offset" |
| `value` | yes | one of: number; min -16777216; max 16777216; reference event_expression |

## intent alternative 19

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_tool" |
| `tool` | yes | one of: number; min 0; max 255; reference event_expression |

## intent alternative 20

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_work_offset" |
| `index` | yes | one of: number; min 1; max 6; reference event_expression |
| `zero_axes` | no | one of: array; max items 16; items: string; min characters 1; max characters 16384; reference event_expression |

## intent alternative 21

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "move_absolute_xy" |
| `feed_rate` | yes | one of: number; max 16777216; reference event_expression |
| `absolute_target` | yes | object |

## intent alternative 21.absolute_target

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `x` | yes | one of: number; min -16777216; max 16777216; reference event_expression |
| `y` | yes | one of: number; min -16777216; max 16777216; reference event_expression |
| `origin_x` | yes | one of: number; min -16777216; max 16777216; reference event_expression |
| `origin_y` | yes | one of: number; min -16777216; max 16777216; reference event_expression |
| `session_id` | yes | one of: integer; min 1; max 4294967295; reference event_expression |
| `work_offset` | yes | one of: integer; min 1; max 6; reference event_expression |

## dialog

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `text` | yes | string; min characters 1; max characters 16384 |
| `cancelable` | no | boolean; default false |
| `choices` | yes | array; min items 1; max items 4096; items: object; max properties 256 |
| `input` | no | object; max properties 256 |

## dialog.choices item

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `label` | yes | string; min characters 1; max characters 16384 |

## dialog.input

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | text / number |
| `max_length` | no | integer; min 1; max 16384 |
| `min` | no | number; min -16777216; max 16777216 |
| `max` | no | number; min -16777216; max 16777216 |

## action alternative 1

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "invoke_entry" |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "gesture" |
| `action` | yes | reference gesture_action |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 3

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "navigate" |
| `target` | yes | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `arguments` | no | object; max properties 16 |
| `mode` | no | push / replace; default "push" |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 4

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "back" |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 5

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_state" |
| `scope` | yes | screen / session |
| `key` | yes | string; min characters 1; max characters 16384 |
| `value` | yes | one or more: reference json; reference event_expression |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 6

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_setting" |
| `key` | yes | string; max characters 64; pattern constrained (see schema download) |
| `value` | no | one or more: reference json; reference event_expression |
| `value_expr` | no | string; min characters 1; max characters 16384 |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 7

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "run_plugin" |
| `plugin_id` | yes | string; min characters 1; max characters 16384 |
| `entry` | yes | string; min characters 1; max characters 16384 |
| `payload` | no | reference json |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 8

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "machine_request" |
| `intent` | yes | reference intent |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 9

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "play_sound" |
| `asset` | no | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `tone` | no | object; max properties 256 |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 9.tone

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `frequency_hz` | yes | number; min 20; max 20000 |
| `duration_ms` | yes | number; min 1; max 60000 |

## action alternative 10

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "show_dialog" |
| `dialog` | yes | reference dialog |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 11

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "close_dialog" |
| `dialog_id` | yes | string; min characters 1; max characters 16384 |
| `result` | no | reference json |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 12

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "start_timer" |
| `key` | yes | string; min characters 1; max characters 64; pattern constrained (see schema download) |
| `delay_ms` | yes | integer; min 1; max 86400000 |
| `repeat` | no | boolean |
| `then` | no | array; max items 64; items: reference action |
| `if` | no | string; min characters 1; max characters 16384 |

## action alternative 13

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "cancel_timer" |
| `key` | yes | string; min characters 1; max characters 64; pattern constrained (see schema download) |
| `if` | no | string; min characters 1; max characters 16384 |

## layout

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `direction` | no | row / column; default "column" |
| `width` | no | one of: number; min 0; max 16777216; object; max properties 256; exactly "auto" |
| `height` | no | one of: number; min 0; max 16777216; object; max properties 256; exactly "auto" |
| `basis` | no | one of: number; min 0; max 16777216; object; max properties 256; exactly "auto" |
| `grow` | no | number; min 0; default 0 |
| `shrink` | no | number; min 0; default 1 |
| `min_width` | no | one of: number; min 0; max 16777216; object; max properties 256 |
| `max_width` | no | one of: number; min 0; max 16777216; object; max properties 256 |
| `min_height` | no | one of: number; min 0; max 16777216; object; max properties 256 |
| `max_height` | no | one of: number; min 0; max 16777216; object; max properties 256 |
| `gap` | no | number; min 0; max 16777216 |
| `padding` | no | one of: number; min 0; max 16777216; object; max properties 256 |
| `align` | no | start / center / end / stretch; default "stretch" |
| `justify` | no | start / center / end / space_between; default "start" |
| `wrap` | no | boolean; default false |
| `overflow` | no | clip / scroll; default "clip" |
| `outer_circle` | no | boolean; default false |
| `focus_order` | no | number; min -16777216; max 16777216 |
| `position` | no | relative / absolute; default "relative" |
| `top` | no | one of: number; min -16777216; max 16777216; object; max properties 256 |
| `right` | no | one of: number; min -16777216; max 16777216; object; max properties 256 |
| `bottom` | no | one of: number; min -16777216; max 16777216; object; max properties 256 |
| `left` | no | one of: number; min -16777216; max 16777216; object; max properties 256 |
| `z` | no | integer; min -32768; max 32767; default 0 |
| `overlay` | no | boolean; default false |
| `margin` | no | one of: number; min 0; max 16777216; object; max properties 256 |
| `aspect_ratio` | no | number; max 1024 |

## layout.width alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min 0; max 100 |

## layout.height alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min 0; max 100 |

## layout.basis alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min 0; max 100 |

## layout.min_width alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min 0; max 100 |

## layout.max_width alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min 0; max 100 |

## layout.min_height alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min 0; max 100 |

## layout.max_height alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min 0; max 100 |

## layout.padding alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `top` | yes | number; min 0; max 16777216 |
| `right` | yes | number; min 0; max 16777216 |
| `bottom` | yes | number; min 0; max 16777216 |
| `left` | yes | number; min 0; max 16777216 |

## layout.top alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min -100; max 100 |

## layout.right alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min -100; max 100 |

## layout.bottom alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min -100; max 100 |

## layout.left alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `percent` | yes | number; min -100; max 100 |

## layout.margin alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `top` | yes | number; min 0; max 16777216 |
| `right` | yes | number; min 0; max 16777216 |
| `bottom` | yes | number; min 0; max 16777216 |
| `left` | yes | number; min 0; max 16777216 |

## style

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `foreground` | no | string; min characters 1; max characters 16384 |
| `background` | no | string; min characters 1; max characters 16384 |
| `border_color` | no | string; min characters 1; max characters 16384 |
| `text_role` | no | string; min characters 1; max characters 16384 |
| `border_width` | no | number; min 0; max 16777216 |
| `radius` | no | number; min 0; max 16777216 |
| `opacity` | no | number; min 0; max 1 |

## event_expression

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `expr` | yes | string; min characters 1; max characters 16384 |

## draw_point

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |

## draw alternative 1

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "rect" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `width` | yes | reference draw_number |
| `height` | yes | reference draw_number |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "rounded_rect" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `width` | yes | reference draw_number |
| `height` | yes | reference draw_number |
| `radius` | no | reference draw_number |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 3

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "line" |
| `points` | yes | array; min items 2; max items 4096; items: reference draw_point |
| `width` | no | reference draw_number |
| `color` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 4

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "polyline" |
| `points` | yes | array; min items 2; max items 4096; items: reference draw_point |
| `width` | no | reference draw_number |
| `color` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 5

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "polygon" |
| `points` | yes | array; min items 3; max items 4096; items: reference draw_point |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 6

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "triangle" |
| `points` | yes | array; min items 3; max items 3; items: reference draw_point |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 7

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "circle" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `radius` | yes | reference draw_number |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 8

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "ellipse" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `rx` | yes | reference draw_number |
| `ry` | yes | reference draw_number |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 9

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "arc" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `radius` | yes | reference draw_number |
| `start_angle` | yes | reference draw_number |
| `end_angle` | yes | reference draw_number |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 10

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "ring" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `radius` | yes | reference draw_number |
| `thickness` | yes | reference draw_number |
| `start_angle` | no | reference draw_number |
| `end_angle` | no | reference draw_number |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 11

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "path" |
| `d` | yes | string; max characters 16384 |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `stroke` | no | reference draw_color |
| `stroke_width` | no | reference draw_number |
| `opacity` | no | reference draw_number |
| `dash` | no | reference draw_pair |
| `cap` | no | butt / round / square |
| `join` | no | miter / round / bevel |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 12

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "text" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `text` | yes | string; max characters 16384 |
| `text_role` | no | string; min characters 1; max characters 16384 |
| `color` | no | reference draw_color |
| `fill` | no | reference draw_color |
| `anchor` | no | start / middle / end |
| `baseline` | no | top / middle / bottom / alphabetic |
| `opacity` | no | reference draw_number |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 13

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "image" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `width` | yes | reference draw_number |
| `height` | yes | reference draw_number |
| `asset` | yes | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `opacity` | no | reference draw_number |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 14

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "gradient_rect" |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `width` | yes | reference draw_number |
| `height` | yes | reference draw_number |
| `from` | yes | reference draw_color |
| `to` | yes | reference draw_color |
| `direction` | no | horizontal / vertical; default "horizontal" |
| `opacity` | no | reference draw_number |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 15

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "group" |
| `transform` | no | object; max properties 256 |
| `clip` | no | object; max properties 256 |
| `draw` | yes | array; max items 4096; items: reference draw |
| `opacity` | no | reference draw_number |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## draw alternative 15.transform

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `translate` | no | reference draw_pair |
| `rotate` | no | reference draw_number |
| `scale` | no | one of: reference draw_number; reference draw_pair |

## draw alternative 15.clip

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `x` | yes | reference draw_number |
| `y` | yes | reference draw_number |
| `width` | yes | reference draw_number |
| `height` | yes | reference draw_number |

## draw alternative 16

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "repeat" |
| `var` | no | i / j / k; default "i" |
| `count` | yes | one of: integer; min 0; max 512; string; max characters 16384; pattern constrained (see schema download) |
| `items` | yes | array; max items 4096; items: reference draw |
| `if` | no | one of: boolean; number; string; max characters 16384; pattern constrained (see schema download) |

## node alternative 1

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "container" |
| `children` | no | array; max items 1024; items: reference node |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 1.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 1.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 1.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 1.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 2

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "text" |
| `text` | no | string; max characters 16384 |
| `animate` | no | object; max properties 256 |
| `wrap` | no | one of: boolean; word / char / none |
| `max_lines` | no | integer; min 1; max 16 |
| `overflow` | no | clip / ellipsis |
| `text_align` | no | start / center / end |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 2.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 2.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 2.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 2.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 3

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "image" |
| `asset` | no | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 3.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 3.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 3.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 3.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 4

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "icon" |
| `asset` | no | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 4.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 4.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 4.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 4.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 5

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "button" |
| `text` | no | string; max characters 16384 |
| `asset` | no | string; min characters 1; max characters 1024; pattern constrained (see schema download) |
| `animate` | no | object; max properties 256 |
| `wrap` | no | one of: boolean; word / char / none |
| `max_lines` | no | integer; min 1; max 16 |
| `overflow` | no | clip / ellipsis |
| `text_align` | no | start / center / end |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 5.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 5.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 5.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 5.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 6

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "value" |
| `value` | no | reference json |
| `text` | no | string; max characters 16384 |
| `animate` | no | object; max properties 256 |
| `wrap` | no | one of: boolean; word / char / none |
| `max_lines` | no | integer; min 1; max 16 |
| `overflow` | no | clip / ellipsis |
| `text_align` | no | start / center / end |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 6.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 6.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 6.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 6.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 7

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "progress" |
| `value` | no | ['number', 'null'] |
| `min` | no | number; min -16777216; max 16777216 |
| `max` | no | number; min -16777216; max 16777216 |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 7.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 7.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 7.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 7.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 8

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "toggle" |
| `value` | no | boolean |
| `text` | no | string; max characters 16384 |
| `animate` | no | object; max properties 256 |
| `wrap` | no | one of: boolean; word / char / none |
| `max_lines` | no | integer; min 1; max 16 |
| `overflow` | no | clip / ellipsis |
| `text_align` | no | start / center / end |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 8.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 8.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 8.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 8.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 9

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "number_input" |
| `value` | no | number |
| `min` | no | number; min -16777216; max 16777216 |
| `max` | no | number; min -16777216; max 16777216 |
| `step` | no | number; max 16777216 |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 9.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 9.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 9.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 9.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 10

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "text_input" |
| `value` | no | string |
| `max_length` | no | integer; min 1; max 16384 |
| `placeholder` | no | string; max characters 16384 |
| `secret` | no | boolean |
| `charset` | no | text / ssid / password / hostname / number |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 10.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 10.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 10.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 10.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 11

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "list" |
| `items` | no | array; max items 4096; items: object; max properties 256 |
| `window_start` | no | integer; min 0; max 4096 |
| `window_size` | no | integer; min 1; max 4096; default 32 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `children` | no | array; max items 1024; items: reference node |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 11.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 11.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 11.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |

## node alternative 11.items item

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `key` | yes | string; min characters 1; max characters 16384 |
| `text` | yes | string; min characters 1; max characters 16384 |
| `value` | no | reference json |

## node alternative 11.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 12

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "canvas" |
| `draw` | no | array; max items 4096; items: reference draw |
| `view_box` | no | array; min items 4; max items 4; items: number; min -16777216; max 16777216 |
| `fit` | no | meet / slice / stretch / none; default "meet" |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 12.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 12.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `items` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 12.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |
| `press` | no | array; max items 64; items: reference action |
| `drag` | no | array; max items 64; items: reference action |
| `release` | no | array; max items 64; items: reference action |
| `adjust` | no | array; max items 64; items: reference action |

## node alternative 12.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## node alternative 13

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `a11y` | no | object; max properties 256 |
| `bindings` | no | object; max properties 256 |
| `events` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | exactly "svg" |
| `draw` | no | array; max items 4096; items: reference draw |
| `view_box` | no | array; min items 4; max items 4; items: number; min -16777216; max 16777216 |
| `fit` | no | meet / slice / stretch / none; default "meet" |
| `markup` | no | string; min characters 1; max characters 16384 |
| `animate` | no | object; max properties 256 |
| `on_change` | no | array; max items 32; items: reference change_trigger |

## node alternative 13.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |

## node alternative 13.bindings

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `text` | no | string; min characters 1; max characters 16384 |
| `value` | no | string; min characters 1; max characters 16384 |
| `visible` | no | string; min characters 1; max characters 16384 |
| `enabled` | no | string; min characters 1; max characters 16384 |
| `selected_key` | no | string; min characters 1; max characters 16384 |
| `grow` | no | string; min characters 1; max characters 16384 |
| `shrink` | no | string; min characters 1; max characters 16384 |
| `basis` | no | string; min characters 1; max characters 16384 |
| `width` | no | string; min characters 1; max characters 16384 |
| `height` | no | string; min characters 1; max characters 16384 |
| `min_width` | no | string; min characters 1; max characters 16384 |
| `max_width` | no | string; min characters 1; max characters 16384 |
| `min_height` | no | string; min characters 1; max characters 16384 |
| `max_height` | no | string; min characters 1; max characters 16384 |
| `gap` | no | string; min characters 1; max characters 16384 |

## node alternative 13.events

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `activate` | no | array; max items 64; items: reference action |
| `change` | no | array; max items 64; items: reference action |
| `submit` | no | array; max items 64; items: reference action |
| `cancel` | no | array; max items 64; items: reference action |
| `press` | no | array; max items 64; items: reference action |
| `drag` | no | array; max items 64; items: reference action |
| `release` | no | array; max items 64; items: reference action |
| `adjust` | no | array; max items 64; items: reference action |

## node alternative 13.animate

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `fps` | yes | integer; min 1; max 60 |

## change_trigger

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `watch` | yes | string; min characters 1; max characters 16384 |
| `initial` | no | boolean; default false |
| `then` | yes | array; max items 16; items: object; max properties 256 |

## change_trigger.then item

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `kind` | yes | exactly "set_state" |
| `scope` | yes | screen / session |
| `key` | yes | string; min characters 1; max characters 16384 |
| `value` | yes | one or more: reference json; reference event_expression |
| `if` | no | string; min characters 1; max characters 16384 |

## library_component

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `id` | yes | string; min characters 1; max characters 16384 |
| `layout` | no | reference layout |
| `style` | no | reference style |
| `visible_when` | no | string; min characters 1; max characters 16384 |
| `enabled_when` | no | string; min characters 1; max characters 16384 |
| `on_change` | no | array; max items 32; items: reference change_trigger |
| `a11y` | no | object; max properties 256 |
| `extensions` | no | object; max properties 256 |
| `kind` | yes | accordion / alarm_banner / alert / app_bar / autocomplete / avatar / avatar_group / axis_control / axis_jog_steps / axis_pad / axis_position / babystep_control / badge / banner / bar_chart / bed_view / bottom_nav / bottom_sheet / breadcrumbs / button_group / card / carousel / checkbox / chip / clock / code / color_picker / combobox / configurable_entry_list / console_log / context_menu / coolant_control / data_table / date_picker / definition_list / divider / donut_chart / door_status / drawer / dropdown_button / emergency_stop / empty_state / endstop_status / extruder_control / fab / fan_control / feed_override / fieldset / filament_control / flow_override / footer / gauge / gcode_preview / heading / heater_card / histogram / hold_button / home_buttons / icon_button / io_status / job_progress / jog_cluster / jog_pad / joystick / kbd / key_value / keyboard / knob / label / laser_control / laser_test_fire / layer_progress / leveling_heatmap / light_control / line_chart / listbox / machine_state_badge / macro_grid / menu / menu_link / meter / multiselect / navigation_rail / network_status / numeric_keypad / page_indicator / pagination / panel / password_input / pie_chart / pin_input / popover / power_status / print_status / probe_status / progress_circular / progress_steps / radio / radio_group / range_slider / rating / rating_display / scroll_area / sd_status / search_input / section / segmented_control / select / sheet / skeleton / slide_to_confirm / slider / snackbar / spacer / sparkline / speed_dial / speed_override / spindle_control / spindle_gauge / splitter / stack / stat / status_bar / status_led / step_selector / stepper / stepper_input / switch / table / tabs / tag / tag_input / temperature_control / temperature_graph / temperature_view / textarea / time_picker / time_remaining / timeline / timeline_chart / toast / toggle_button / tool_selector / toolbar / toolpath_view / tooltip / tree_view / wifi_status / wizard / work_offset_selector / xy_pad / z_control / z_offset_control |

## library_component.a11y

Unknown ordinary fields are rejected.

| Field | Required | Shape and constraints |
| --- | --- | --- |
| `label` | no | string; min characters 1; max characters 16384 |
| `description` | no | string; min characters 1; max characters 16384 |
| `disabled_reason` | no | string; min characters 1; max characters 16384 |
| `role` | no | string; min characters 1; max characters 64 |
