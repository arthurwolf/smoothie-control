---
title: "Actions and events"
section: "Reference"
description: "Eleven action kinds express navigation, state, settings, timers and host requests, with optional conditions and expression values."
permalink: /pages/actions/
---

## Event routing

A node accepts `activate`, `change`, `submit` and `cancel`, each containing an ordered action sequence. Ordinary button activation uses activate. When a node has a draft, activation normally uses change. Enter selects submit if that handler exists. Escape cancels an unfinished text edit before Back and can run cancel. A handler accepted by the schema does not imply it fires on every keystroke.

```yaml
events:
  activate:
    - {kind: set_state, scope: session, key: material, value: PLA}
    - {kind: navigate, target: prepare.yaml, mode: replace}
```

The assignment runs before the navigation request. Action chains have a budget; they are not loops or scripts.

## Complete action inventory

| Kind | Required payload | Optional payload | Purpose |
| --- | --- | --- | --- |
| `navigate` | `target` | `mode` push/replace; default push | Load a package screen |
| `back` | none | none | Return/cancel pending navigation |
| `set_state` | `scope`, `key`, `value` | none | Assign literal inert data, or the result of an `{expr}` |
| `set_setting` | `key`, and exactly one of `value` or `value_expr` | `if` | Ask the host to store a persisted setting; see [Settings](../settings/) |
| `run_plugin` | `plugin_id`, `entry` | `payload` | Start a declared admitted guest |
| `machine_request` | `intent` | none | Ask the authorized machine service |
| `play_sound` | exactly asset or tone | none | Ask platform audio |
| `show_dialog` | `dialog` | none | Open bounded modality |
| `close_dialog` | `dialog_id` | `result` | Close an owned live modal |
| `start_timer` | `key`, `delay_ms` | `repeat`, `then` | Run an action list after a delay; see [Timers](../timers-animation/) |
| `cancel_timer` | `key` | none | Remove a timer |

## Conditions and expression values

Every action may carry an `if`, an event-scope [expression](../expressions/). When it is false or unknown the action is skipped silently and the rest of the sequence runs:

```yaml
- {kind: set_state, scope: screen, key: armed, value: true, if: 'screen.armed != true'}
```

A value that must be computed when the event happens is written `{expr: "..."}` (a mapping with that single key). It is accepted in `set_state.value` and in these fields of a `machine_request` intent: `jog` (`delta`, `feed_rate`), `set_output` (`output_id`, `value`, `unit`), `console_command.text`, `job_select.path`, `home.axes`, `query.query_kind`, `set_override.percent`, `set_babystep.delta`, `set_z_offset.value`, `set_tool.tool` and `set_work_offset.index`.

```yaml
- kind: machine_request
  intent: {kind: set_override, target: feed, percent: {expr: "screen.feed_percent"}}
```

The expression sees the roots of the event scope, which include the pointer position during canvas `press`, `drag` and `release` events and `delta` in `adjust` events ([Canvas draw reference](../canvas/#pointer-events)). If it is unknown, that one action is skipped with a diagnostic and the other actions of the event still run.

No ordinary action accepts an origin, grant token, transport handle or credentials. Those are host-owned identities.

## set_setting

```yaml
- {kind: set_setting, key: display.brightness, value_expr: screen.draft_brightness}
- {kind: set_setting, key: sound.enabled, value_expr: '!(settings.sound.enabled ?? true)'}
- {kind: set_setting, key: wifi.password, value: "", if: 'network.networks.0.secure == false'}
```

`key` is dotted lowercase segments (`[a-z][a-z0-9_]*`, at most 8 segments and 64 bytes). The payload is exactly one of an inert `value` or an event expression `value_expr`. The core writes the value into the host-owned `settings` root at once, so the screen reacts in the same frame, and emits a `setting_write` effect. The host validates it against its registry, saves it and replaces the `settings` root with the authoritative object. A refused write is reported as a `setting_rejected` diagnostic and reverted by that replacement. It never creates a machine request and is denied on plugin-owned views. A control commits a draft and runs `change`, so a settings control is `events: {change: [{kind: set_setting, key: ..., value_expr: screen.draft_<id>}]}` with no Save button. Keys, ranges and the file they are saved in are on [Settings and config.yaml](../settings/).

## State and plugin actions

```yaml
- {kind: set_state, scope: screen, key: ready, value: true}
- kind: run_plugin
  plugin_id: alignment
  entry: main
  payload: {mode: inspect}
```

The plugin must be declared in the manifest and pass binary admission. `entry` is initialization metadata delivered to the guest; it is not a promise that a Wasm export with that name exists. The ABI's exports remain fixed.

## Sound

```yaml
- kind: play_sound
  tone: {frequency_hz: 880, duration_ms: 100}
```

For content actions the decoder accepts frequency 20–20,000 Hz and duration 1–60,000 ms; platform policy may impose a tighter budget. The guest ABI has its own stricter sound duration ceiling. Exactly one `asset` or `tone` is required. Autoplay policy and user settings can deny sound; completion does not guarantee the speaker was audible.

## Dialogs

```yaml
- kind: show_dialog
  dialog:
    id: notice
    text: This is a local demonstration.
    cancelable: true
    choices:
      - {id: understood, label: Understood}
```

Dialogs have a required ID, text and nonempty unique choices, optional cancelability and optional text/number input bounds. The platform returns actual submit/cancel/failure. The current YAML model has no choice-to-action mapping or automatic result binding. For branching confirmation use separate screens, or an admitted plugin that handles the terminal result. Do not attach machine execution to merely opening a dialog.

## Failure semantics

Host requests are asynchronous and keyed. Busy controls, timeouts, cancellation and diagnostics belong to the owning screen instance. A retry is an explicit action; the runtime must not replay a mutating machine request automatically. See [machine failures](../machine-integration/) for delivery uncertainty.
