---
title: "Bindings and expressions"
section: "Reference"
description: "A small expression language reads data without executing arbitrary code."
permalink: /pages/bindings/
---

## Bindable properties

`bindings` accepts `text`, `value`, `visible`, `enabled` and `selected_key` on the primitives, the bindable props of a [library component](../component-library/), and the layout sizes described in [Layout additions](../layout-additions/#bindable-layout-sizes). `visible_when` and `enabled_when` are shorthand conditions. Expressions are strings parsed by the core, not JavaScript. This page is the short introduction; the [Expression reference](../expressions/) is the complete language: scopes, every function, unknown handling and numeric rules.

```yaml
id: target_value
kind: value
bindings:
  text: 'unit(session.nozzle_target ?? 0, "°C", 0)'
```

Permitted roots in a binding are `screen`, `session`, `machine`, `capabilities`, `time` and the host-owned `settings`, `network` and `live` ([Settings](../settings/), [Network status and live data](../network-and-live/)). The host replaces each of those three as a whole; a path it has not provided is unknown, so give every lookup a `??` fallback. Dot segments are simple identifiers or digits that pick a list element (`machine.alarms.0.code`); there is no bracket indexing, assignment, object construction, template string or method invocation. Only the **closed table of functions** in the expression reference can be called, never an arbitrary function. A lookup needs at least one property after the root. Draw expressions and action values have more roots (`theme`, `component`, `pointer`); see the reference.

## Operators and precedence

From lowest to highest precedence:

| Level | Operators | Meaning |
| --- | --- | --- |
| 1 | `c ? a : b` | Conditional; the condition must be a boolean, only the chosen branch is evaluated |
| 2 | `??` | Fallback for missing/unknown or null |
| 3 | `||` | Boolean OR, short-circuit |
| 4 | `&&` | Boolean AND, short-circuit |
| 5 | `==`, `!=` | Structural data equality |
| 6 | `<`, `<=`, `>`, `>=` | Numeric comparison |
| 7 | `+`, `-` | Numeric addition/subtraction |
| 8 | `*`, `/`, `%` | Numeric multiplication/division/remainder |
| 9 | `!`, unary `-` | Boolean NOT or numeric negation |

Parentheses override precedence. Operators at the same binary level associate left. Text is joined with the `concat` function, not `+`, and there is no implicit truthiness. Boolean operators require booleans; arithmetic and ordering require numbers. Division by zero, overflow, missing data or an invalid operand produce unknown with a diagnostic.

```yaml
enabled_when: 'machine.connection_state == "connected"'
visible_when: 'screen.expert == true'
```

Capability and machine property names must come from the host's actual snapshot. This condition is a presentation gate, not an authorization grant.

## Formatters

```text
number(session.speed, 1)
text(screen.ready)
unit(session.target, "°C", 0)
```

`number(value[, precision])` defaults to two decimal places. `unit(value, "unit"[, precision])` appends a space and the unit. Precision is an integer from 0 through 6. `text(value)` accepts representable scalars and takes no precision argument. Formatting is deterministic; there is no arbitrary locale call in the string grammar.

## Unknown behavior

An unknown text binding renders “Unknown”; an unknown value binding resolves to null. Unknown visibility is hidden and unknown enablement is disabled. A progress value outside its valid range is unknown. `??` catches both missing/unknown and null; use it only for meaningful defaults.

## Stable identity across variants

The runtime caches parsed bindings by node ID and property. Keep the same expression for the same ID/property in alternate roots. Use a distinct ID when a genuinely different semantic value is shown. Otherwise a display change can reuse the original expression.

## Performance

Expressions have depth and operation budgets. Prefer a few readable lookups over deeply nested arithmetic. Bindings never poll. Timers exist as actions (see [Timers, animation and the time root](../timers-animation/)), but they run action lists, not expressions. The host updates machine snapshots and the runtime invalidates subscriptions to affected paths.

For authored state reactions, use [Reacting to changes](../change-triggers/). This explicit facility is separate from read-only rendering subscriptions.
