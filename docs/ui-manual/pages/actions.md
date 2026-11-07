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

The browser preview exposes a **Special presses** editor in Setup. It edits bindings and recognition timing per control scheme, then saves with authoritative readback. Its tester shows the recognized press and action label without executing the binding. ESP32 startup separately restores its validated gesture-preference record and configures the native input recognizer. An authored button can request the same command as a physical special press:

The initial timing is 650 ms for a long press and 300 ms between clicks. A normal activation waits until the click sequence is unambiguous, so a double or triple click cannot first trigger the single-click action. ESP32 button presses also use 25 ms electrical debounce; release edges are accepted immediately, separately from the gesture timers. The time from a recognized gesture to a physical LCD update has not been measured on hardware.

| Control profile | Press | Default action |
|---|---|---|
| Two buttons | Enter long | Contextual actions for the focused item |
| Two buttons | Enter double | History Back |
| Two buttons | Enter triple | Special-press help |
| Two buttons | Next long | Home |
| Two buttons | Next double | Parent towards root, one level |
| Two buttons | Next triple | Special-press help |
| Encoder or arrow keys with Back | Enter long | Contextual actions for the focused item |
| Encoder or arrow keys with Back | Enter double | Switch to the previous ordinary screen |
| Encoder or arrow keys with Back | Enter triple | Special-press help |
| Encoder or arrow keys with Back | Back single | History Back |
| Encoder or arrow keys with Back | Back long | Home |
| Encoder or arrow keys with Back | Back double | Parent towards root, one level |
| Encoder or arrow keys with Back | Back triple | Special-press help |

The editor keeps separate profiles for the supported control schemes. Its action catalogue includes Home, history and parent navigation, previous-screen switching, chosen screens, favorites, context and item help, special-press help, fine/coarse adjustment, input reset/revert, first/last, machine controls, brightness actions, macros and No action. Parameters are validated before save; unavailable screen or macro targets remain visible for correction.

| Action identifier | Parameters |
|---|---|
| `none`, `home`, `history_back`, `previous_screen`, `favorites`, `context_menu`, `item_help`, `gesture_help`, `fine_coarse`, `reset_default`, `revert_edit`, `first`, `last`, `machine_controls`, `brightness` | None |
| `parent` | `levels`: integer from 1 to 32 |
| `open_screen` | `path`: relative screen path within the selected package |
| `run_macro` | `macro_id`: 1–96 ASCII letters, digits, `_` or `-` |
| `increment` | `value`: positive finite number, at most 1,000,000,000 |
| `brightness_presets` | `values`: 1–16 finite percentages from 0 to 100 |

Long-press timing accepts 350–3,000 ms; the click gap accepts 150–1,000 ms. Screen paths and macros are checked against the active package at use time, and a machine-controls action only opens its screen.

Browser records use IndexedDB keys `gestures.v1.<scheme>`. ESP32 records are separate validated NVS documents (`gestures_two`, `gestures_wheel` and `gestures_cross`); missing records receive defaults, while malformed or future-version records are preserved and reported instead of being replaced. Gesture preferences are independent of appearance settings.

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

For contextual menus, the service projects origin label/help and applicable entries into session data. The originating screen extension may add `context_entries` with validated descriptors and stable keys; `machine_controls` and `gesture_help` are reserved built-in keys. A selected contextual macro executes against the retained originating screen through its normal macro/action pipeline. Close restores that screen's focus. The editable context screen is `shared/gestures-v1/context.yaml`; it is an ordinary utility screen using the reusable `configurable_entry_list` component. Only actions valid for the focused component are exposed; input adjustment/reset/help and collection reordering are contextual capabilities, not universal menu rows. Machine controls stays near the end of the projected menu and only opens its control screen. Browser context activation and responsive rendering have headless interaction evidence; firmware context/preferences wiring has source coverage but its current-source target and live panel behavior remain pending.

The editable reorder screen is `shared/gestures-v1/reorder.yaml`. Its internal `reorder` descriptors use `open`, `select` (with a stable entry `id`), `move_up`, `move_down`, `save` and `cancel`. The context service offers it only for an eligible list whose entries have unique stable identifiers. Moves change a draft; **Save** creates the normal screen-edit transaction, while **Cancel** leaves authored YAML unchanged.

### Saved favorites

The browser's Setup drawer includes a Favorites editor, including an Open Favorites button independent of gesture bindings. Add screen shortcuts or named macros, edit labels and destinations, move entries up/down, or remove them. Buttons and selections save immediately; text fields save after 600 ms and show their saving state. Opening the Favorites screen does not activate its entries. A macro identifier resolves against the originating screen's authored macros and retains normal permission and confirmation checks. The editable screen template is `shared/gestures-v1/favorites.yaml`; favorites data is stored separately from that presentation YAML and its list remains inert until the selected entry is activated. Browser persistence and mobile/desktop interaction have prior test evidence. Device favorites settings decoding is covered by firmware source/tests, but the current-source C6 build and physical rendering remain pending.

### Editing authored screen YAML

Remembered fine/coarse increments and collection ordering are authored screen edits, not a separate overlay. A change rereads the base screen and current active revision, validates the stable screen/component identifiers, updates only the requested YAML fields and preserves unrelated comments and text. If another revision of the same package was published after the editor opened, nonconflicting edits are merged onto that revision; a change to the same authored field or a different active package is reported as a conflict. The new immutable package revision is integrity-checked and selected only after every staged file has passed readback. Cancel, invalid identifiers, interrupted writes, quota/read-only storage and conflicts leave the previous selected revision intact.

In the browser, authoritative bytes live in the package repository in IndexedDB; this does not write arbitrary files on the host computer. Open **Screen graph** and use **Download YAML** beside a screen to read back its exact, manifest-verified bytes from the active revision. This downloads a copy through the browser and cannot overwrite the source folder. A stale revision, missing screen or integrity failure prevents export. On the ESP32, the edited immutable revision and its manifest live on the interface storage volume and are activated through the existing selected-revision record. The actual running panel's touch/reorder interaction and SD persistence still require device qualification; compilation or host storage tests alone do not establish that acceptance.

Preferences use this separate versioned shape, described by `contracts/schema/favorites.schema.json`:

```yaml
version: 1
entries:
  - id: preparation
    label: Prepare printer
    action: {kind: open_screen, path: prepare.yaml}
  - id: park
    label: Park safely
    action: {kind: run_macro, macro_id: park}
```

There are at most 32 entries. Identifiers are unique ASCII letters/digits/underscore/hyphen, at most 64 characters. Labels must contain a non-space character, exclude control characters and fit in 128 UTF-8 bytes. Only package-relative screen paths and named macros are accepted; arbitrary executable action arrays are rejected. Changing a label preserves its stable identifier. A target absent from the selected interface remains visible in the editor as unavailable; activation reports the normal content error. Automatic disabling of unavailable targets remains unfinished.

Browser preferences reside in IndexedDB under `favorites.v1`; native preferences use the settings store's `favorites_v1` record. Both preserve malformed or future-version records instead of silently overwriting them. Native persistence and startup loading are implemented, but the device-side Favorites editor is not yet implemented. The editable Favorites YAML controls presentation; it does not contain or overwrite the separate preference record.

### Special-press illustrations

Help entries derive from the active bindings and retain inert action-type metadata for the result illustration. Focusing an entry changes its caption and illustrated press; activating the help list does not run the configured command. The shared canvas uses the configured hold and inter-click timing. Browser startup reads the system reduced-motion preference and supplies `capabilities.motion`; when false the illustration remains static. A later system preference change currently requires reloading the application. Device preference controls and richer action-specific result animations remain under implementation.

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
