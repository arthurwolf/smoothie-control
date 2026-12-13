---
title: Printer, CNC and laser interface patterns
section: Guides
description: Reuse the language while preserving the meaning of each machine workflow.
permalink: /pages/machine-patterns/
---

## Begin with the operator's task

The shared primitive vocabulary is general-purpose. The machine profile and service determine supported operations; a visual theme or an icon never makes a printer command appropriate for a laser or mill.

| Workflow | Show prominently | Keep distinct |
| --- | --- | --- |
| 3D printer | Job, thermal targets/observations, filament and preparation | A selected preset versus actual heating |
| Mill/router | Coordinate frame, units, homing state, selected job and tool context | Work coordinates versus machine coordinates |
| Laser | Selected job, work area/context, controller state and explicit output status | A positioning preview versus an emission request |
| Pick-and-place | Job/setup context, tool/head identity and relevant position | A local setup draft versus applied controller state |
| Lathe | Axis/frame context, units, tool and job state | Displayed speed target versus observed spindle behavior |

These are authoring patterns, not machine-specific operating instructions or certified interlocks.

## Truthful job progress

A machine job's progress is a measurement with validity. Only label it current when the snapshot says it is known. A missing snapshot must not become a plausible percentage.

```yaml
id: actual_job_progress
kind: progress
bindings:
  value: machine.job.progress.value
visible_when: 'machine.job.progress.validity == "known"'
min: 0
max: 1
a11y: {label: Current job progress reported by the machine service}
```

This is a node fragment for a host that supplies normalized 0–1 job progress. Confirm the profile/service convention before using it. Pair it with an unavailable/stale text state; do not hide the only explanation when the measurement disappears.

## Coordinate labels

Use labels such as “Work X · mm” or “Machine X · mm” rather than an unexplained number. The snapshot has axes plus optional work_axes/machine_axes; configured axis IDs depend on the profile. Homing state can be known_homed, known_unhomed or unknown. Unknown is not equivalent to unhomed or homed.

## Output controls

An output request uses a configured `output_id`, value and unit. Its allowed range and protocol mapping belong to the machine profile/service. A local number editor is a draft; transfer to a real output requires an explicit validated workflow and current authorization. Keep tutorials disconnected until the author understands this boundary.

## Icon vocabulary

Use printer/cube for additive manufacture, hammer-drill/tools for machining, focus-2/scan for laser-oriented pages, arrows-move and axis-x/axis-y for motion, ruler-measure for offsets, thermometer/flame for thermal controls, and folder/file-3d for job browsing. Keep visible labels: a focus symbol is not a universally understood laser-enable symbol.

## Operator awareness

Keep machine identity, relevant operating mode and local, remote or automated control authority visible when those distinctions affect a decision. Keep important faults perceivable while an operator visits settings or diagnostics. Show severity, affected subsystem and an actionable next step. Acknowledging a message and resolving the underlying condition are separate outcomes.

## Readiness and alarms

Show the prerequisites the controller can establish and explain unavailable checks. Keep review and controller selection separate from starting a job. For response-required alarms, describe the condition, affected subsystem, consequence and next action. Preserve active-alarm visibility and timestamp related events where the host supplies history.

## Failure recovery

Show a disconnected, stale, rejected or uncertain state in plain language. After partial/unacknowledged delivery, inspect actual controller state before retrying. The screen's disappearance, a guest shutdown or a closed browser tab cannot establish that physical motion/output stopped.

## Reading an axis by letter

`machine.axis_slots.X` to `machine.axis_slots.C` give the controller's axis frame, whatever ID the machine configuration maps to each letter. `axis` holds the same observation as `machine.axes` (`validity`, `value`, `unit`); `work`, `machine` and `limits` hold the matching entries when present.

```yaml
visible_when: 'machine.axis_slots.X.axis.validity == "known"'
bindings:
  text: 'fmt(machine.axis_slots.X.axis.value, 2)'
```
