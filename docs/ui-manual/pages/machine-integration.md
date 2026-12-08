---
title: "Machine integration and authority"
section: "Guides"
description: "Content requests intents; the host owns authorization and transport."
permalink: /pages/machine-integration/
---

## The boundary

![Content intent through host policy to transport and terminal result]({{ '/assets/diagrams/machine.svg' | relative_url }})

A YAML button can declare `machine_request`. The machine service validates the intent, current profile, capabilities, ranges and host grant. It owns protocol serialization and completion. A package cannot supply a grant reference, origin identity, serial handle or browser permission.

```yaml
id: refresh
kind: button
text: Refresh status
a11y: {label: Request a fresh machine status snapshot}
events:
  activate:
    - kind: machine_request
      intent: {kind: refresh_status}
```

This fragment requires a configured host/machine session. Keep downloadable learning examples free of machine requests unless their purpose explicitly requires them.

## Complete intent inventory

| Intent | Additional fields |
| --- | --- |
| connect, disconnect, refresh_status, job_list | none |
| query | `query_kind` |
| home | `axes` string sequence |
| jog | `axis`, numeric `delta`, positive `feed_rate` |
| set_output | `output_id`, numeric `value`, `unit` |
| job_select | `path` |
| job_start, job_pause, job_resume, job_cancel, stop | none |
| console_command | `text` |
| set_override | `target` (`feed`, `speed` or `flow`), `percent` |
| set_babystep | `axis`, `delta` |
| set_z_offset | `value` |
| set_tool | `tool` |
| set_work_offset | `index`, optional `zero_axes` |

The last five are new in Wave 6. The numeric and text fields of these intents (and `jog.delta`, `jog.feed_rate`, `set_output.value`, `console_command.text`, `job_select.path`, `home.axes`, `query.query_kind`) may be written as `{expr: "..."}` in an action; see [Canvas draw reference](../canvas/#pointer-events) and [Expression reference](../expressions/). Library components that send these intents are described in the [Machine components guide](../machine-components/).
A typed decoder accepting a shape does not establish that a particular profile supports it. Axis/output limits, firmware generation, endpoint behavior and authorization are host policy. Content-side enable conditions improve usability but never replace service checks.

## Actual snapshot structure

Bindings read the supplied `MachineSnapshot`: `connection_state`, `machine_state`, timestamp, capabilities, axes, optional machine/work axes, homed/endstops, outputs, temperatures, job and alarms, plus optional fields that appear once observed: targets, overrides, spindle and laser readings, tool, work offset, probe, door, SD card, power, network, coolant, light and fans. Measurements have `value`, `unit`, `observed_at` and validity `known`, `unknown` or `stale`. There is no generic `machine.connected` boolean in this contract.

```yaml
enabled_when: 'machine.connection_state == "connected"'
```

Measurement names depend on the configured profile. Do not invent a universal heater ID or use stale values as current readings.

## Browser restrictions

Serial selection requires an explicit browser user gesture and permission. HTTP must satisfy readable CORS responses and mixed-content restrictions. WebSocket endpoints must meet origin/protocol policy; browsers do not expose arbitrary raw TCP sockets. A secure UI cannot silently bypass a controller's insecure-origin constraints. Select an approved connection profile in Setup rather than placing credentials in a package.

Use the supplied semantic snapshot for operator status. Show connection, operating mode, authority and relevant interlock signals as separate facts whenever the profile supplies them. A missing signal stays unavailable. Show a pending operation and avoid duplicate activation while its request is unresolved. Report acceptance and completion separately when the controller exposes both.

## Delivery and retries

A request can be `not_sent`, `partially_sent`, `sent_unacknowledged`, `acknowledged` or `outcome_unknown`. A lost connection after writing bytes does not prove the controller did nothing. An acknowledgement may mean protocol acceptance, not completed motion. Retiring a screen/plugin cannot undo a delivered command.

Do not automatically replay motion, output or job-start operations after uncertainty. Show the actual error and require an informed explicit recovery action. A UI stop request is not a certified hardware emergency-stop circuit.
