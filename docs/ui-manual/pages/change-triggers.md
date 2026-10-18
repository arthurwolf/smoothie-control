---
title: "Reacting to changes"
section: "Reference"
description: "Latch alarms and disarm confirmations with bounded state-only reactions."
permalink: /pages/change-triggers/
---

A binding changes what a control displays. `on_change` changes local authored state when a watched value changes. Declare it on the screen or a node:

```yaml
state_defaults: {alarm_latched: false}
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

The latch stays true after telemetry clears. A separate explicit acknowledgement can clear it. A trigger fires on **any result change**, including true to false; its action condition decides whether to write. `initial: true` also evaluates the action on screen mount. Without it, mounting only records a baseline.

Only screen/session `set_state` actions are permitted. Watch explicit state, machine or capability fields; no timers, navigation, plugins or machine commands. Use `??` to handle missing values. For disarming, watch every prerequisite and conservatively treat missing or stale telemetry as unavailable. In the source checkout, `contracts/spec/change-triggers-v0.1.md` defines ordering, Unknown values, limits and retirement. The loadable screen examples are `examples/change-triggers/alarm-latching.yaml` and `examples/change-triggers/disarming.yaml`; neither performs a machine operation. These are repository paths, not files served by this manual.

The visible screen settles triggers after ordinary actions and before rendering. Equal results do not fire. Nested writes run in later bounded waves. Hidden owners retire; restored covered screens catch up to the latest snapshot. Feedback loops quarantine that screen's triggers with an actionable diagnostic; replace the screen after correcting the authored cycle. These are user-interface reactions, not machine safety interlocks.
