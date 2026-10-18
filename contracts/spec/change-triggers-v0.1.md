# Authored change triggers 0.1

`on_change` is an additive screen/node facility. Existing screens without it retain their event, binding, timer and machine authorization behavior. Rendering bindings remain read-only; only an explicit trigger declaration runs actions. Older decoders reject the new field rather than silently ignoring it; packages using it require both updated cores.

```yaml
on_change:
  - id: latch_alarm
    watch: '(machine.alarms.0.code ?? "") != ""'
    initial: true
    then:
      - kind: set_state
        scope: screen
        key: alarm_latched
        value: true
        if: '(machine.alarms.0.code ?? "") != ""'
```

## Admission and dependencies

Each entry requires nonempty `id`, `watch` expression and `then` array; `initial` defaults false. IDs must be unique within their screen/node owner. Each selectable expanded tree plus screen declarations contains at most 32 triggers, including hidden declarations; each trigger contains at most 16 actions. The ordinary content, JSON, expression-depth/operation and state-storage limits also apply. Unknown ordinary fields are rejected. JSON Schema describes the shape; both runtime decoders additionally enforce dependency roots, aggregate counts, identifier uniqueness and action restrictions.

Component template trigger IDs support the existing plain-value placeholders, including `{{id}}`; watch, action-condition and assignment expressions use the existing namespaced expression substitutions. A declaration on a component use is attached once to its expanded root. IDs need only be unique within that root owner, so separate component instances remain independent.

Only `set_state` to `screen` or `session` is admitted. Conditions and expression-valued writes use the existing boolean and JSON assignment rules, restricted to data expressions. No navigation, timer, machine request, plugin, sound or dialog action is permitted, including from programmatically supplied trigger records. Trigger-driven state can affect presentation and future explicitly activated controls; it never grants a capability, issues or retries a machine command. Existing machine-service authorization and delivery-uncertainty rules remain authoritative. Plugin-owned views do not execute authored triggers.

The watch must contain at least one static lookup in `screen`, `session`, `machine` or `capabilities`. These same roots are available to conditions and value expressions (which may be constants). `time`, pointer/event locals, component drawing inputs and theme are excluded. Dependencies include all syntactic branches, including unselected branches of a conditional. Each dependency is observed using the existing flat dotted-state-key and nested JSON lookup rules. Thus replacing an ancestor object or updating a child invalidates the relevant observed path; unrelated siblings do not wake a scalar watch. There are no imperative subscriptions, wildcard expansion or dynamic indexing.

## Observation and ordering

A public dispatch remains serial and rejects reentrant dispatch. Ordinary event actions, lifecycle actions and due timers finish first. Triggers settle next, before the existing single render and model commit. There is no separate asynchronous trigger queue and no trigger-originated host operation.

For each wave, capture one coherent state/session/machine/capability snapshot. Enumerate screen declarations first, then visible nodes of the selected variant in tree preorder, each declaration array in source order. Compare each watch's static dependency values against its prior observation. Evaluate the watch only when newly mounted or at least one dependency differs. Commit all wave observations before executing the queued firings. A watch fires when its result differs, not whenever a dependency differs. On first observation `initial: false` only records the baseline; `initial: true` queues one firing, even if the watch is Unknown. A change trigger is not a rising-edge predicate: use an action `if` to act only when a boolean watch is true.

Known values compare structurally, preserving JSON type, array order and object key/value contents but ignoring object insertion order. Numbers compare by numeric value (`1` equals `1.0`, negative zero equals zero); booleans remain distinct from numbers. Null is known. All Unknown reasons compare equal; Known to Unknown and Unknown to Known are changes. An uninitialized subscription is distinct from an initialized Unknown baseline. Unknown action conditions skip their action; a nonboolean condition also skips. An Unknown expression-valued assignment is a trigger error, not a null assignment. Use `??` and guards deliberately when telemetry may be absent.

Queued action conditions and values read live state after preceding actions; watch observations remain the wave snapshot. Consequently a later action can use a state write from an earlier trigger, even when its queued observation no longer equals the live value. Multiple ordinary writes within one dispatch coalesce to their final value; writes across all firings in one wave likewise coalesce before the next observation. Nested trigger writes are observed on the next wave, never recursively during assignment. A skipped action condition consumes that firing: changing only the condition's dependencies does not reschedule it. Include every prerequisite in the watch or use a separate trigger. Each admitted machine-snapshot dispatch settles independently: rapid snapshots are not combined across dispatches. Equal watched values suppress firings even if unrelated timestamp metadata changes.

No stale age is inferred from the clock. Watch actual host snapshot freshness/connection fields or a derived expression over them; stale metadata is data, not Unknown by default. This preserves existing snapshot admission and reconnect semantics, without inventing reorder rules or retries. Screens requiring invalid/old telemetry to disarm should use a conservative fallback such as `(machine.connection_state ?? 'disconnected') == 'connected' && (machine.axes.X.validity ?? 'unknown') == 'known'`.

## Ownership and retirement

Subscriptions belong to a concrete screen instance and node owner. Hidden nodes (including hidden ancestors) retire their subscriptions; state follows its existing lifetime and is not deleted by hiding. Binding `visible` takes precedence over `visible_when`, exactly as rendering does; Unknown visibility hides. Remount establishes a new baseline and repeats `initial: true`. A selected-root variant change retires node subscriptions even when node IDs are reused; screen declarations retain their observations.

Before each queued firing, recompute active ownership/visibility and discard retired entries, removing their baselines. A trigger already executing finishes its bounded action list; visibility changes take effect before the next queued firing or wave. Covered screens pause with baselines retained; on restoration they catch up once to the latest state/snapshot, after `on_enter`. They do not replay intermediate snapshots received while covered. Replaced/popped screens, package replacement and disposal drop all trigger state. Late replies are subject to existing request-owner checks and cannot revive a retired trigger owner. Do not use a covered-screen subscription as a global alarm logger; place a required latch in an always-visible screen or host service.

## Bounded settlement and diagnostics

Per public dispatch, allow at most 16 firing waves, 128 watch evaluations, 64 trigger firings and 128 trigger actions; actions also consume the existing total dispatch action budget. A skipped conditional action consumes action work. Dependency/visibility checks use the existing bounded expression evaluator and the validated bounded tree. No recursive dispatch is used.

A firing in wave 16 conservatively exhausts the wave budget, even if its last write would converge on a seventeenth observation. Authors must leave headroom. No heuristic claims to prove a cycle: exhaustion reports `trigger_budget_exceeded` with a possible feedback-cycle explanation. Malformed programmatic records, failed state writes and Unknown assignment expressions report `trigger_error`.

On a trigger failure, quarantine all triggers of that screen instance until replacement. Emit one nonretryable diagnostic containing screen, owner, trigger ID, watch expression, wave/evaluation/firing/action counters and the remedy. Do not retry on the next tick, reconnect or ordinary event. Preserve the admitted machine snapshot, ordinary event writes and successfully completed individual trigger assignments, including assignments before a later error in the same `then` list; stop before further trigger actions. This is intentionally a bounded partial cascade, not an atomic all-or-nothing group or an atomic per-firing transaction. Ordinary event failures, final scene admission or global effect-budget failures retain their existing transactional behavior; trigger diagnostics do not override those limits or reserve final-render capacity. Fix feedback by watching the prerequisite rather than the field being toggled, guarding writes or reducing cascade depth; reload/replace the screen to clear quarantine.

## Evidence and examples

`contracts/fixtures/change-triggers-v0.1.json` supplies explicit expected initialization/equality/rapid-update/Unknown/reconnect/stale/nested/cyclic/retirement/order/path traces. Both engines must independently match these expectations and each other; native qualification also exercises public dispatch lifetime behavior. `examples/change-triggers/alarm-latching.yaml` and `disarming.yaml` are state-only examples. They are interface behavior, not certified safety interlocks and not a replacement for machine-side authorization or physical protection.
