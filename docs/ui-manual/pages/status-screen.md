---
title: "Build a truthful status screen"
section: "Tutorials"
description: "Show a configured value, an unknown value and a disabled action honestly."
permalink: /pages/status-screen/
---

## Separate targets from observations

A session target is a requested value; a machine measurement is an observation with validity and time. In a standalone tutorial, show a target and a clearly unavailable observation rather than manufacturing telemetry.

```yaml
schema_version: "0.1"
id: local_status
root:
  id: page
  kind: container
  layout: {direction: column, padding: 16, gap: 10}
  children:
    - {id: title, kind: text, text: Local status example}
    - {id: target_label, kind: text, text: Requested nozzle target}
    - id: target
      kind: value
      bindings: {text: 'unit(session.nozzle_target ?? 0, "°C", 0)'}
    - {id: observed, kind: text, text: Actual temperature unavailable}
    - id: apply
      kind: button
      text: Apply to machine
      enabled_when: "false"
      a11y: {label: Apply target, disabled_reason: No machine integration in this example}
```

The zero fallback here means an unset local target, not a cold measured heater. The disabled Apply button has no hidden machine request.

## Add actual telemetry later

Use the selected profile's actual measurement IDs, check `validity`, and show stale/unknown distinctly. A `MachineSnapshot` connection field is `connection_state`. Capabilities come from the host/service and cannot be fabricated by content.

Choose the view by the operator's question. A labeled value answers what the reading is now, a target and range show how it compares, and a trend shows where it is going. Keep source and freshness visible when loss of live data changes the decision. Show unknown explicitly whenever a measurement is unavailable.

## Review before connecting

Every displayed number should answer: target or observation, what unit, what source, what freshness, and what happens if unavailable? If the UI cannot answer those questions, improve the labels and state before adding machine actions.
