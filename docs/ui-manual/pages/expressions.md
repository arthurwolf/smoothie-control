---
title: "Expression reference"
section: "Component library guides"
description: "Scopes, roots, operators, the closed function table, unknown handling and numeric rules of the expression language."
permalink: /pages/expressions/
---

Expressions are small strings that the core parses and evaluates itself. They are not JavaScript: there is no assignment, loop, object, method call, string template or user function. Both cores (TypeScript and C++) implement the same grammar and the same function table, and share one set of test fixtures, so the results match on the browser and the ESP32. The older, shorter introduction is [Bindings and expressions](../bindings/).

## Where an expression can appear

| Place | Written as | Scope |
| --- | --- | --- |
| `bindings.<prop>` of a node (`text`, `value`, `visible`, `enabled`, `selected_key`, and the bindable props of a library component) | a string | data |
| `visible_when`, `enabled_when` | a string | data |
| Bindable layout sizes: `bindings.grow`, `shrink`, `basis`, `width`, `height`, `min_width`, `max_width`, `min_height`, `max_height`, `gap` | a string | data |
| Any numeric, text or color field of a [draw item](../canvas/), and `if` | a string that starts with `=` | draw |
| Action values `{expr: "..."}` and the `if` of an action | a string | event |

A different mechanism, `{% raw %}{{= expr}}{% endraw %}`, belongs to registry templates and is folded at decode time. It is not a runtime expression; see [Authoring a new component](../authoring-components/).

## Scopes and roots

| Root | Content | Data | Draw | Event |
| --- | --- | --- | --- | --- |
| `screen` | State of the current screen instance | yes | yes | yes |
| `session` | State of the session | yes | yes | yes |
| `machine` | The host's machine snapshot (read-only) | yes | yes | yes |
| `capabilities` | The host's capability snapshot (read-only) | yes | yes | yes |
| `settings`, `network`, `live` | Host-owned objects replaced as a whole (read-only here; `settings` is written with `set_setting`) | yes | yes | yes |
| `time` | `time.ms`, `time.s`, `time.frame` | yes | yes | yes |
| `theme` | Theme values | no | yes | no |
| `component` | `component.focused`, `.pressed`, `.enabled`, `.busy`, `.unknown` (booleans) of the node being drawn | no | yes | no |
| `pointer` | `x`, `y`, `u`, `v`, `dx`, `dy`, `pressed` | no | yes | yes |

A root used in a scope that does not define it is `invalid_binding` when the screen is decoded.

`pointer` is known only while a `press`, `drag` or `release` of the node is being dispatched. In every other dispatch (including keyboard `activate` and `adjust`) it is unknown. `pointer.x` and `pointer.y` are node-local pixels, `u` and `v` are `x/width` and `y/height` clamped to 0..1, `dx` and `dy` are movement since the previous event of the same gesture (0 at press), and `pressed` is false at release and cancel.

Bare identifiers (a name without a dot):

| Scope | Identifiers |
| --- | --- |
| data | none |
| draw | `w`, `h` (view-box size when `view_box` is set, otherwise the node box), and inside `repeat` the variables `i`, `j`, `k` and `n` (the repeat's count) |
| event | `w`, `h` (the node box at dispatch time), and in `adjust` events `delta` (signed step count) |

An identifier with no value at evaluation time is unknown.

### Lookups

A lookup is a root followed by dot segments: `machine.temperatures.T.value`, `screen.target`, `capabilities.sd`. A segment is a simple identifier, or digits to select a list element (`machine.alarms.0.code`). State keys may themselves contain dots (library component keys are `<id>.<name>`); the evaluator resolves the longest matching key, so `screen.speed.value` finds a state key `speed.value` before descending into a key `speed`. A lookup needs at least one segment after the root. There is no bracket indexing.

After a lookup, a parenthesised expression or a call, `.name` selects a record member and `.<digits>` a list element: `at(machine.alarms, 0).code`, `(screen.job ?? machine.job).state`. For configured output names, use `at(machine.temperatures, machine.interface_profile.hotend_output).value`. A missing member or a value of the wrong kind is unknown. The names `__proto__`, `constructor` and `prototype` are rejected.

## Literals

Numbers are finite decimals; integers must be exactly representable. Booleans are `true` and `false`. Text is either `"..."`, a JSON string with JSON escapes, or `'...'`, which allows only the escapes `\\` and `\'` plus `\n` for a line feed. In YAML, put the whole expression in quotes, and prefer single quotes inside:

```yaml
bindings:
  text: 'concat(fmt(machine.axes.x.value, 1), " mm")'
```

Text must fit `max_string_bytes` (16384). There is no `null` literal, no `unset` and no `if(...)` function; use the ternary.

## Operators

From lowest to highest precedence:

| Level | Operators | Notes |
| --- | --- | --- |
| 1 | `c ? a : b` | Right associative. The condition must be a boolean. Only the chosen branch is evaluated. |
| 2 | `??` | Right associative and lazy. |
| 3 | `\|\|` | Short-circuits on `true`. |
| 4 | `&&` | Short-circuits on `false`. |
| 5 | `==`, `!=` | Structural equality of known values. |
| 6 | `<`, `<=`, `>`, `>=` | Numbers only. |
| 7 | `+`, `-` | Numbers only. |
| 8 | `*`, `/`, `%` | Numbers only. `%` is the truncated remainder (the sign of the left operand), unlike `mod()`. |
| 9 | `!`, unary `-` | Boolean not, numeric negation. |

Text is joined with `concat`, not `+`. There is no implicit truthiness: `!`, `&&`, `||` and the ternary condition need booleans, otherwise the result is unknown. Division or remainder by zero is unknown with an `arithmetic_error` diagnostic, as is any non-finite or non-safe-integer result. Negative zero becomes zero.

### Unknown values

Unknown is a value the language carries, never zero, empty text or false.

- An unknown operand makes an arithmetic, comparison or `==` result unknown. `&&` is false when its left side is false, and `||` is true when its left side is true, even if the right side would be unknown; otherwise an unknown side makes the result unknown.
- The ternary evaluates its condition first; an unknown or non-boolean condition gives unknown. The branch that is not chosen may be unknown without effect.
- `a ?? b` is `a` when `a` is known and not null, otherwise `b`. `b` is evaluated only when needed. Known falsy values (`0`, `""`, `false`) are known and are kept. If every alternative is unknown, so is the result.
- This is the way to test for absence: `(machine.temperatures.T.value ?? -1) < 0`.
- A function with an unknown argument is unknown, except where its table row says otherwise.

What an unknown means for the consumer depends on where it appears:

| Place | Effect |
| --- | --- |
| Text binding | Shows “Unknown”. |
| Value binding | Resolves to null. |
| `visible` | Hidden. |
| `enabled` | Disabled. |
| Bindable layout size | Keeps the authored value, silently. |
| Draw item field | The item is left out, with an `unknown_value` diagnostic at `<node id>.draw[n].<field>`. |
| Action `{expr}` | That action is skipped with a diagnostic; the other actions of the event still run. |
| Action `if` | False or unknown skips the action silently. |

## Functions

The table is closed. Calling anything else is `invalid_binding` at decode time, as is a wrong number of arguments.

### Numbers

| Function | Args | Result |
| --- | --- | --- |
| `min(a, b, ...)`, `max(a, b, ...)` | 2 to 8 | Smallest or largest. |
| `clamp(x, lo, hi)` | 3 | `x` limited to the range. |
| `abs(x)`, `sign(x)` | 1 | Absolute value; -1, 0 or 1. |
| `floor(x)`, `ceil(x)`, `trunc(x)` | 1 | Rounding down, up, toward zero. |
| `round(x)` | 1 | Half up: `floor(x + 0.5)`, so `round(-2.5)` is -2. |
| `sqrt(x)` | 1 | Square root; negative gives unknown. |
| `pow(x, n)` | 2 | Integer `n` from -64 to 64 only, by repeated squaring. |
| `mod(a, b)` | 2 | Floored: `a - b * floor(a / b)`; `b = 0` is `arithmetic_error`. |
| `mix(a, b, t)` | 3 | `a + (b - a) * t`; `t` is not clamped. |
| `map(x, a, b, c, d)` | 5 | `(x - a) * (d - c) / (b - a) + c`; `a = b` is `arithmetic_error`. |
| `lerp_angle(a, b, t)` | 3 | Interpolates along the shorter way round, in degrees. |
| `sin(d)`, `cos(d)`, `tan(d)`, `atan2(y, x)` | 1, 1, 1, 2 | Degrees. Computed by fixed series, never by the system math library, so TypeScript and C++ agree to the last bit. `tan` where `cos` is 0 is `arithmetic_error`; `atan2(0, 0)` is 0. |
| `pi()` | 0 | 3.141592653589793. |

Results of arithmetic and these functions are limited to finite numbers, and integers to the safe-integer range.

### Text and lists

| Function | Args | Result |
| --- | --- | --- |
| `len(x)` | 1 | Number of Unicode scalars of text, or length of a list. There is no `.length`. |
| `at(x, i)` | 2 | Text scalar/list element at a non-negative integer index, or own mapping value at a non-empty string key. Missing entries and invalid indices/keys are unknown; `__proto__`, `prototype`, and `constructor` are forbidden. Keys obey `max_string_bytes`. |
| `fmt(x)`, `fmt(x, p)` | 1 or 2 | Text of a scalar; with `p` (integer 0 to 6) a number with that many decimals. |
| `concat(a, ...)` | 1 to 16 | The scalars' text joined. Over `max_string_bytes` is `limit_exceeded`. |
| `substr(text, start[, length])` | 2 or 3 | Unicode scalars; a negative or fractional `start` or `length` is unknown; a start past the end is `""`. |
| `split(text, sep)` | 2 | List of parts; `sep` must be non-empty; at most `max_sequence_items` parts. |
| `join(list[, sep])` | 1 or 2 | Scalars joined by `sep` (default empty). |
| `contains(text, text)`, `contains(list, scalar)` | 2 | Substring test, or strict equality with any element. |
| `lower(text)`, `upper(text)` | 1 | Change ASCII letters only; other scalars are untouched, identically in C++. |
| `sum(list[, field])`, `min_of`, `max_of`, `avg` | 1 or 2 | Over a list of numbers, or the text `field` of a list of records. Left-to-right sum; the empty list gives 0 for `sum` and unknown for the others. A non-number entry or missing field is unknown. |

The older formatters are also available in every scope: `number(x[, p])` (default two decimals), `unit(x, "unit"[, p])` (appends a space and the unit) and `text(x)`.

### Colors

Allowed in every scope, not only draw. A theme is needed only for token names.

| Function | Result |
| --- | --- |
| `color(name)` | Normalised lowercase hex of a literal hex or a theme color token (`transparent` is `#00000000`). |
| `token(name)` | Like `color`, but the name must be a theme token or `transparent`. |
| `alpha(c, a)` | The color with alpha byte `floor(clamp(a, 0, 1) * 255 + 0.5)`. |
| `mix_color(a, b, t)` | Per-channel blend with `t` clamped to 0..1. |
| `ramp(name, t)` | Samples a theme ramp (`heat`, `viridis`, `plasma`, `diverging`, `temperature`, or your own) at `t` clamped to 0..1, blending the two nearest stops. An unknown ramp name is unknown. |

See [Theming components](../theming-components/) for ramps and tokens.

## Time

`time.ms` is the monotonic millisecond clock of the event that is being handled, `time.s` is `time.ms / 1000` (not rounded), and `time.frame` is the number of the frame being built. The three values are frozen for a whole transaction, so one frame never sees two clocks. A host that supplies no clock makes them unknown, so `time.ms ?? 0` is safe. `time` has no other members and a bare `time` is invalid. Nothing is rebuilt merely because time passes; see [Timers, animation and the time root](../timers-animation/).

## Numbers, precision and snapping

All numbers are IEEE binary64 and arithmetic is performed in the order written, with no reassociation. Results in the data and event scopes are not rounded. Rounding to 1/64 of a pixel (`snap(x) = floor(x * 64 + 0.5) / 64`) is applied to the *outputs* of rendering: draw coordinates when a shape is emitted, layout sizes and positions, and the pointer coordinates `pointer.x`, `pointer.y`. Intermediate values in an expression keep full precision.

## Budgets

| Limit | Default | Meaning |
| --- | --- | --- |
| `max_binding_depth` | 32 | Nesting depth of one expression. |
| `max_binding_operations` | 2048 | Work charged per evaluation. |
| `max_draw_operations` | 262144 | Extra charge per `=` expression in a draw list, one per item, per rebuild. |
| `max_string_bytes` | 16384 | Text values. |
| `max_sequence_items` | 4096 | List results such as `split`. |

Exceeding an operation budget stops that evaluation with a diagnostic; it never hangs the display.

## Examples

A percentage that is safe while the job is unknown:

```yaml
bindings:
  value: 'clamp(machine.job.percent.value ?? 0, 0, 100)'
```

A status label with a fallback:

```yaml
bindings:
  text: 'machine.connection_state == "connected" ? concat("Ready ", fmt(machine.temperatures.T.value ?? 0, 0), " C") : "Offline"'
```

A bindable layout size: the left pane takes 40 percent while the sidebar is open:

```yaml
bindings:
  basis: 'screen.sidebar == true ? "40%" : 0'
```

A draw color that goes from blue to red with temperature:

```yaml
color: "=ramp('heat', clamp(map(machine.temperatures.T.value, 20, 260, 0, 1), 0, 1))"
```

An action value:

```yaml
- {kind: set_state, scope: screen, key: target, value: {expr: "clamp((screen.target ?? 0) + delta * 5, 0, 300)"}}
```
