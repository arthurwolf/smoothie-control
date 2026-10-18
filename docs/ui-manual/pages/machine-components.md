---
title: "Machine components guide"
section: "Component library guides"
description: "What the 52 machine components read and send, how to wire the ones that only raise events, the safety patterns, and what is and is not supported for Smoothie, Marlin and GRBL."
permalink: /pages/machine-components/
---

The machine category of the [component library](../component-library/) holds 52 components for jogging, homing, temperatures, outputs, jobs, status and alarms. They are ordinary registry templates built from primitives. They add no machine access of their own:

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

**None of the shipped machine components reads the Wave 6 fields on its own.** Status components take the value as a bindable prop, so you bind it:

```yaml
- id: door
  kind: door_status
  bindings: {door: machine.door}
- id: job
  kind: job_progress
  bindings:
    percent: machine.job.percent.value
    job_state: machine.job.state
    file: machine.job.path
```

A bound prop that is unknown renders the component's documented unknown state. A prop that is both set literally and bound is an error.

## What each group sends

### Intents sent by the components

| Intent | Components |
| --- | --- |
| `jog {axis, delta, feed_rate}` | `axis_control`, `axis_pad`, `jog_cluster`, `jog_pad`, `joystick`, `xy_pad`, `z_control`, `extruder_control` |
| `home {axes}` | `axis_control`, `axis_pad`, `home_buttons`, `jog_cluster`, `jog_pad`, `z_control` |
| `stop` | `emergency_stop` |
| `set_output {output_id, value, unit}` | `coolant_control`, `fan_control`, `laser_control`, `laser_test_fire`, `light_control`, `spindle_control`, `temperature_control` |
| `console_command {text}` | `alarm_banner` (the Clear button), `console_log`, `filament_control`, `macro_grid` (which can also run a plugin), `tool_selector`, `work_offset_selector` |

Console text is authored G-code (or the controller's own command language) put in props such as `clear_command`, `load_command` and the macro entries. The library sends exactly what you wrote and does not check it against the machine state.

### Components that only raise events

These never send anything. They keep a value in state, raise `change` while it moves and `commit` when it settles, and **you attach the machine action to `commit`**:

| Component | Events | Intent you attach |
| --- | --- | --- |
| `feed_override`, `speed_override`, `flow_override` | `change`, `commit` | `set_override {target: feed|speed|flow, percent}` |
| `babystep_control` | `change`, `reset` | `set_babystep {axis, delta}` |
| `z_offset_control` | `change`, `save`, `revert` | `set_z_offset {value}` |
| `step_selector` | `change` | none. It stores the chosen step in state for the jog controls to read. |

```yaml
id: feed
kind: feed_override
value_key: feed_percent
a11y: {label: Feed rate}
events:
  commit:
    - kind: machine_request
      intent: {kind: set_override, target: feed, percent: {expr: "screen.feed_percent"}}
```

The `a11y.label` is required: the decoder refuses a `feed_override` without one.

Attach to `commit`, not `change`: dragging a bar fires `change` for every pixel, and each would become a machine request.

The intents `set_override`, `set_babystep`, `set_z_offset`, `set_tool` and `set_work_offset` are new in Wave 6, and the YAML text of some component pages still describes the older workaround of sending `M220` as a console command. Both work on Smoothie; the intent form is validated and bounded by the machine service, the console form is not.

### Read-only status components

Bind these yourself; none sends anything: `temperature_view`, `heater_card`, `axis_position`, `job_progress`, `print_status`, `layer_progress`, `time_remaining`, `machine_state_badge`, `network_status`, `wifi_status`, `door_status`, `sd_status`, `power_status`, `probe_status`, `io_status`, `endstop_status`, `bed_view`, `gcode_preview`, `toolpath_view`, `leveling_heatmap`, `spindle_gauge`, `clock`, `temperature_graph`.

`clock` draws only the text you give it; it has no clock of its own. `gcode_preview` and `toolpath_view` draw the path data you bind to them; they do not read G-code files.

## Safety patterns

The page of every component that can move or energise a machine has a Safety paragraph, and the registry refuses an entry that declares `actuates: true` without one. The patterns you will meet:

- **Two-tap confirmation.** Homing, jog steps above the component's `confirm_above`, spindle Start (then Confirm), filament load and unload, tool change, and the alarm Clear button need a second deliberate tap. The pending state is kept in screen state and is cancelled by changing the setting. There is no timeout unless you add one with a [timer](../timers-animation/).
- **Bounded values.** Steps above `max_step` are never sent. `z_control` refuses to move Down below `min_z`. Spindle speed is limited to its configured maximum.
- **Hold to fire.** `laser_test_fire` fires only while a finger holds the control. `interlock_ok` defaults to false, so you must bind it to a real interlock fact. The component sends zero power on release, on cancel and when touch is lost.
- **Latching stop.** `emergency_stop` sends the existing `stop` request on the first touch, so a stray touch stops the machine (the intended failure direction). The latch only records that the operator asked for a stop; it does not hold the machine stopped, and Reset clears only the panel latch and never starts, resumes or homes anything. The host's authorization port decides whether the stop is sent, and a refused or failed request is reported rather than shown as success. This software button never replaces a wired emergency stop.
- **Gating.** Actuating components disable themselves unless `machine.connection_state` is `connected`, and motion controls also need `machine.machine_state` to be `Idle`. This is a presentation gate; the machine service enforces the real rule again.
- **Console text is trusted.** `macro_grid`, `console_log` and `filament_control` send what the author wrote. Keep dangerous sequences behind an explicit confirm and review them like firmware.

## Smoothie, Marlin and GRBL

The machine service today supports **Smoothieware only**; `resolve_profile` rejects every other family. What this means for the components:

| Subject | Smoothie | Marlin | GRBL |
| --- | --- | --- | --- |
| Jog, home, stop, outputs, job control, console | Mapped by the machine service. | Not mapped. | Not mapped. |
| `set_override feed` | `M220 S<n>` | Not mapped. | Real-time override bytes are not mapped. |
| `set_override flow` | `M221 S<n>` | Not mapped. | Not mapped. |
| `set_override speed` | `M221 S<n>` on the laser module, power scale only. No spindle RPM override. | Not mapped. | Not mapped. |
| `set_babystep`, `set_z_offset`, `set_tool`, `set_work_offset` | `G43.2`, `M206 Z`, `T<n>`, `G54`..`G59` or `G10 L20`. | Not mapped. | Not mapped. |

A component page may mention Marlin or GRBL command text, such as `M999` or `$X` as the Clear command of `alarm_banner`. Those are defaults of console props that you may change. They are not support: with a console command you take over the dialect, the timing and the failure handling yourself.

Intents for override and offsets also need the matching capability set to true in the profile (`override.feed`, `babystep`, `z_offset`, `tool`, `work_offset`), as described in `docs/implementation/05-machine-services.md`. A request whose capability is false is refused by the machine service rather than sent.

### Plugins

A plugin that issues `machine.request` needs the `machine.output` grant for `set_override`, `set_z_offset`, `set_tool` and `set_work_offset`, and `machine.movement` for `set_babystep`. A plugin-owned view cannot start timers or set state; it uses the authorized service operations.

## What is not done yet

- The C++ machine service on the ESP32 is not extended with the Wave 6 intents, queries or `host_observation`; firmware cannot send the new requests until it is. The native core does not yet mirror the new snapshot fields either.
- Hardware behavior of the machine components has not been verified on a physical panel with a machine attached.
- Marlin and GRBL adapters, a spindle RPM override and anchored overlays are deferred (see `contracts/spec/components-gaps-disposition.md`).
- Several machine component YAML files still use `sqrt(-1)` to skip a draw item; behavior is correct, but new content should use the `if` field of the draw item.
