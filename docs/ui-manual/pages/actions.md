---
title: "Actions and events"
section: "Reference"
description: "Actions express navigation, gesture commands, state, settings, timers and host requests, with optional conditions and expression values."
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
| `gesture` | validated `action` descriptor | `if` | Invoke the shared special-press command dispatcher |
| `invoke_entry` | none | `if` | Validate and invoke the selected configurable-list entry |
| `set_state` | `scope`, `key`, `value` | none | Assign literal inert data, or the result of an `{expr}` |
| `set_setting` | `key`, and exactly one of `value` or `value_expr` | `if` | Ask the host to store a persisted setting; see [Settings](../settings/) |
| `run_plugin` | `plugin_id`, `entry` | `payload` | Start a declared admitted guest |
| `machine_request` | `intent` | none | Ask the authorized machine service |
| `play_sound` | exactly asset or tone | none | Ask platform audio |
| `show_dialog` | `dialog` | none | Open bounded modality |
| `close_dialog` | `dialog_id` | `result` | Close an owned live modal |
| `start_timer` | `key`, `delay_ms` | `repeat`, `then` | Run an action list after a delay; see [Timers](../timers-animation/) |
| `cancel_timer` | `key` | none | Remove a timer |

## Gesture commands in authored screens

The gesture feature is being integrated; its utility screens and Settings editor are not yet available in released builds. An authored button can request the same command as a physical special press:

```yaml
id: home_shortcut
kind: button
text: Home
events:
  activate:
    - kind: gesture
      action: {kind: home}
```

The outer `kind: gesture` is an ordinary screen action. Its inner `action` is a validated command descriptor, shared with gesture settings. `home` resolves the active interface entry. `history_back` follows visited screens; `previous_screen` alternates the two most recent ordinary screens. `parent` takes a positive `levels` count and follows the explicitly authored hierarchy; directories are not a hierarchy.

```yaml
- {kind: gesture, action: {kind: parent, levels: 2}}
- {kind: gesture, action: {kind: open_screen, path: prepare.yaml}}
- {kind: gesture, action: {kind: run_macro, macro_id: prepare}}
```

Macros are action sequences declared under the screen extension `smoothie:gestures.macros`. They share the normal action-chain budget, confirmations and host permissions; recursive macros fail when the budget is exhausted. Plugin-owned screens cannot use gesture actions to bypass their service permissions. Gesture navigation is rejected during lifecycle navigation, and commands unavailable for the current item produce a diagnostic. Merely displaying a help preview never invokes this action.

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

## Configurable list entries

`configurable_entry_list` expands into an ordinary list. Bind its `source` to a bounded array of `{key, text, value}` records; `key` is stable and unique, and `value` is a validated gesture command descriptor. Malformed or duplicate lists are cleared and disabled. Entries are inert until activated.

```yaml
kind: configurable_entry_list
id: shortcuts
label: My shortcuts
bindings: {source: session.favorite_entries}
```

Its `activate` and `change` events use `invoke_entry`, which reads the actual resolved selected item, validates its descriptor, and calls the shared gesture dispatcher. It cannot run arbitrary action arrays or bypass machine permissions. Plugin-owned views cannot invoke it. A custom primitive list can use the same action explicitly.

The shared templates live in `examples/shared-screens/gestures-v1/` and are addressed as `shared/gestures-v1/*.yaml` inside a package. They are ordinary editable YAML. After changing these authored files, run `python3 examples/shared-screens/sync_gesture_manifests.py` and its `--check` mode to refresh only their hash/length records in the twelve first-party package manifests. This does not regenerate other screens.

For contextual menus, the service projects origin label/help and applicable entries into session data. The originating screen extension may add `context_entries` with validated descriptors and stable keys; `machine_controls` and `gesture_help` are reserved built-in keys. A selected contextual macro executes against the retained originating screen through its normal macro/action pipeline. Close restores that screen's focus. These utility templates and host integration are still under qualification.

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
