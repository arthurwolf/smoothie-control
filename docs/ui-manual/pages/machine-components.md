---
title: "Machine components guide"
section: "Component library guides"
description: "Active machine controls, readings and controller capabilities."
permalink: /pages/machine-components/
---

The machine category of the [component library](../component-library/) holds 14 components for jogging, homing, temperatures, status and diagnostics. They are ordinary registry templates built from primitives. They add no machine access of their own:

- A component that acts on the machine does it by running the existing `machine_request` actions with the existing intents. Each request still goes through the host's authorization port, the machine arbiter and the request validation of the machine service. A component can never skip a permission, and a permission can never be granted by content.
- A component that shows machine data shows the value you bind to it, or a default read from the machine snapshot. When data is unknown it shows `--` or a hatch, never a plausible number.
- The page of each component lists its props, events, state keys and a **Safety** paragraph. This guide ties them together.

## Reading the machine snapshot

Every expression sees the host's snapshot as the `machine` root. Paths used by the components, with their types from `MachineSnapshot` (`packages/contracts/src/machine.ts`):

| Path | Type | Notes |
| --- | --- | --- |
| `machine.connection_state` | `disconnected`, `connecting`, `connected`, `closing`, `error` | Nearly every actuating component is disabled unless this is `connected`. |
| `machine.machine_state` | text such as `Idle`, `Run`, `Hold`, `Alarm` | Motion and offset controls require `Idle`. |
| `machine.axes.<a>`, `machine.machine_axes.<a>`, `machine.work_axes.<a>` | Measurement | Axis names are lower case (`x`, `y`, `z`, ...). A Measurement has `value` (the number, or null), `unit`, `observed_at` and `validity` (`known`, `unknown`, `stale`), so a number is `machine.axes.x.value`. |
| `machine.homed.<a>` | `known_homed`, `known_unhomed`, `unknown` | |
| `machine.endstops.<id>` | `triggered`, `open`, `unknown` | |
| `machine.temperatures.<id>` and `machine.targets.<id>` | Measurement, celsius (number: `.value`) | Ids come from the machine profile; Smoothie uses `T` (hotend) and `B` (bed). |
| `machine.outputs.<id>` | Measurement (`.value`, `.validity`) | Spindle, heater and fan outputs the profile maps. |
| `machine.job.state`, `.path` | text | |
| `machine.job.progress`, `.total`, `.percent`, `.elapsed_s`, `.remaining_s`, `.layer`, `.layer_count` | Measurement | The numbers are `.value`. Extras appear only once observed. |
| `machine.alarms` | list of `{code, message}` | |

Fields added with Wave 6, each optional and absent until observed: `machine.overrides.feed|speed|flow`, `machine.spindle.speed`, `machine.laser.power`, `machine.tool`, `machine.work_offset`, `machine.probe`, `machine.door`, `machine.sd_present`, `machine.power`, `machine.network`, `machine.coolant`, `machine.light`, `machine.fans`. The Smoothie wire protocol carries the first few; the others (door, SD card, power rail, probe, wifi, coolant, light, fans, tool, layer, speed and flow overrides) exist only when the platform that owns them reports them with a `host_observation` event. Their source and validation are in `docs/implementation/05-machine-services.md`.

## Active machine components

See the [component catalogue](../components/) for properties and examples. Historical definitions in `contracts/components/archive/` are excluded from the registry. A screen that names an archived component must be updated before compiling.

| Task | Components |
| --- | --- |
| Jogging and homing | `axis_pad`, `axis_jog_steps`, `joystick`, `z_control` |
| Temperature and leveling | `temperature_view`, `temperature_graph`, `leveling_heatmap` |
| Diagnostics | `console_log`, `network_status`, `power_status`, `sd_status`, `wifi_status` |
| Time | `clock`, `time_remaining` |

For example, bind a temperature readout to an observed channel.

```yaml
- id: bed_reading
  kind: temperature_view
  label: Bed
  bindings:
    value: machine.temperatures.B.value
    target: machine.targets.B.value
  a11y: {label: Bed temperature}
```

The optional step row in `z_control` uses its own buttons. Set `show_steps` to true with `direct_steps` false to display the row. The selected distance is stored under `step_key`.

Read each actuating component’s safety notes and check the controller profile. The console sends commands specified by the author. Review their effect on the target machine before use.

## Smoothie, Marlin and GRBL

The machine service today supports **Smoothieware only**; `resolve_profile` rejects every other family. What this means for the components:

| Subject | Smoothie | Marlin | GRBL |
| --- | --- | --- | --- |
| Jog, home, stop, outputs, job control, console | Mapped by the machine service. | Not mapped. | Not mapped. |
| `set_override feed` | `M220 S<n>` | Not mapped. | Real-time override bytes are not mapped. |
| `set_override flow` | `M221 S<n>` | Not mapped. | Not mapped. |
| `set_override speed` | `M221 S<n>` on the laser module, power scale only. No spindle RPM override. | Not mapped. | Not mapped. |
| `set_babystep`, `set_z_offset`, `set_tool`, `set_work_offset` | `G43.2`, `M206 Z`, `T<n>`, `G54`..`G59` or `G10 L20`. | Not mapped. | Not mapped. |

Intents for override and offsets also need the matching capability set to true in the profile (`override.feed`, `babystep`, `z_offset`, `tool`, `work_offset`), as described in `docs/implementation/05-machine-services.md`. A request whose capability is false is refused by the machine service rather than sent.

### Plugins

A plugin that issues `machine.request` needs the `machine.output` grant for `set_override`, `set_z_offset`, `set_tool` and `set_work_offset`, and `machine.movement` for `set_babystep`. A plugin-owned view cannot start timers or set state; it uses the authorized service operations.

## What is not done yet

- The C++ machine service on the ESP32 is not extended with the Wave 6 intents, queries or `host_observation`; firmware cannot send the new requests until it is. The native core does not yet mirror the new snapshot fields either.
- Hardware behavior of the machine components has not been verified on a physical panel with a machine attached.
- Marlin and GRBL adapters, a spindle RPM override and anchored overlays are deferred (see `contracts/spec/components-gaps-disposition.md`).
- Several machine component YAML files still use `sqrt(-1)` to skip a draw item; behavior is correct, but new content should use the `if` field of the draw item.
