---
title: "State and editor drafts"
section: "Concepts"
description: "Separate screen state, session state, machine snapshots and settings."
permalink: /pages/state/
---

## State owners

| Owner | Lifetime | Written by |
| --- | --- | --- |
| `screen` | One screen instance; retained by push | `set_state` with scope screen; committed editor draft keys |
| `session` | One core runtime session | `set_state` with scope session |
| `machine` | Host-provided machine snapshot | Machine service; read-only to bindings |
| `capabilities` | Host capability snapshot | Host; read-only to content |
| `settings` | Persisted by the host (config.yaml on the device) | `set_setting`, validated and answered by the host; see [Settings](../settings/) |
| `network`, `live` | Host-owned, replaced as a whole | Host; read-only to content; see [Network status and live data](../network-and-live/) |
| Browser appearance/settings | Browser storage policy | Host setup tools |

An SD package is immutable content. None of these state scopes edits YAML on the card. Session values are not promised to survive a reload or a new runtime.

## Literal assignments

```yaml
state_defaults: {target: 0}
root:
  id: preset
  kind: button
  text: PLA preset
  events:
    activate:
      - {kind: set_state, scope: session, key: nozzle_target, value: 200}
      - {kind: set_state, scope: session, key: bed_target, value: 60}
```

`set_state.value` is literal JSON data. Writing `value: screen.draft_target` stores a string, not a lookup. To store a computed value, write the value as `{expr: "..."}`; the [expression](../expressions/) is evaluated when the event happens, in the event scope, and an unknown result skips that one action with a diagnostic (see [Actions and events](../actions/#conditions-and-expression-values)):

```yaml
- {kind: set_state, scope: screen, key: feed_percent, value: {expr: "clamp((screen.feed_percent ?? 100) + 10, 10, 200)"}}
```

Beyond that, a plugin or host integration is needed for workflows beyond the declared action model.

## Editor commit keys

When an editor or selection control activates with a draft, the core writes `screen.draft_<node_id>`. For a number input with ID `target`, a successful commit is readable as `screen.draft_target`. It does not implicitly write `screen.target`, a session key or a machine output.

```yaml
id: readback
kind: value
bindings:
  text: 'unit(screen.draft_target ?? 0, "°C", 0)'
```

This shows a local committed value. It is not actual measured temperature. Say “Draft target” in the label so operators can distinguish it from telemetry.

## Reset deliberately

A reset button can assign known session defaults using several `set_state` actions. It cannot enumerate and delete arbitrary keys. Reloading a package/runtime creates a new session under host control. Avoid lifecycle resets that silently erase a retained parent's edits.

## Unknown values

Missing lookups are unknown, not zero. Use `??` only when the fallback has valid meaning. `machine.temperature ?? 0` can misrepresent a disconnected sensor as cold; a clearly labelled unavailable state is usually better. See [bindings](../bindings/) for propagation and formatting.


## Follow an edit through its lifetime

<figure>
<img src="{{ '/assets/diagrams/editor-lifetime.svg' | relative_url }}" alt="Uncommitted target draft becomes screen.draft_target only on commit; cancellation discards the unfinished draft, with neither SD mutation nor implied machine output.">
<figcaption>Explanatory schematic; <a href="{{ '/assets/diagrams/editor-lifetime.svg' | relative_url }}">open the full-size vector diagram</a>. Activate the illustration for the image viewer.</figcaption>
</figure>

A number editor has a temporary interaction value and a committed state value. With node ID `target`, entering 217 changes the unfinished draft. Committing stores `217` at `screen.draft_target`; a binding such as `unit(screen.draft_target ?? 0, "°C", 0)` can then display **217 °C**. Canceling an unfinished edit discards that interaction value and leaves previously committed state alone.

| Moment | Owner | What changes |
| --- | --- | --- |
| Start or adjust an edit | Input/editor instance | Temporary draft value. |
| Commit | Screen instance | Its `draft_target` state key. |
| Binding reevaluation | Runtime | Display derived from committed state. |
| Cancel | Input/editor instance | Unfinished draft is discarded. |
| Screen retirement | Runtime lifecycle | Screen-owned drafts and local state end. |

The `draft_` prefix names the editor's commit key; it does not mean every keystroke is committed. Retained screens and newly reopened screens have different lifetimes, so choose `screen` and `session` ownership deliberately. The [editor guide](../editors/) explains the controls and links to a complete local-editor package. A machine command requires its own explicit action, authorization and delivery result; a displayed temperature is not proof that a heater accepted it.
