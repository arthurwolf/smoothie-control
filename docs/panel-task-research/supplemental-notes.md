# Supplemental canonical task demand ledger

The supplemental JSON models all **148 distinct canonical task identifiers**, with three explicit workload profiles each (444 baseline profile records), normalized to the fourteen machine-family identifiers used in `usage-model.json`. No canonical identifier is intentionally omitted. Existing `usage-model.json` is unchanged.

This is a coverage appendix, not empirical time-and-motion research. Every numerical value is an **analyst assumption**. The input taxonomy describes what people may do; manuals support task existence and selected maintenance prescriptions, not these demand rates. User-profile prevalence is unknown. Profile weights must never be described as measured population percentages.

## Schema and interpretation

`canonical_task_models` has one row per canonical task. `profiles` contains expected occurrence ranges per 30 calendar days, active human minutes per occurrence and the fraction of that time spent interacting with the panel. `machine_ids` restricts applicability. `machine_profile_overrides`, where present, replaces the named baseline profile for that machine; absent overrides inherit the baseline. The three profiles correspond to occasional operator, frequent varied-job prototyper and repeat-production operator. The last two typically use higher event-count envelopes and shorter per-task active time; configuration changes and rare incidents are deliberately not scaled directly with production throughput.

Installation tasks have zero steady-state monthly frequency and one event per commissioning episode. Their minutes remain meaningful for a setup timeline. Other configuration tasks recur only on changes and also occur during initial setup; these are not automatically monthly mandatory chores. Automatic self-test, preheat, homing, calibration or transfer may eliminate human panel visits on a specific machine. Apply actual feature/support and automation flags before use.

All 148 tasks have explicit task-specific count and duration overrides rather than relying on a single category average. Some examples:

- Supported firmware update: 0–0.5 events/month across profiles, 3–20 active minutes before experience multiplier. This is a hypothetical demand envelope, not a recommendation to update every two months. Automated transfer/reboot waiting is excluded.
- Limited manual command entry: occasional 0–16 events/month, 0.2–3 active minutes. Frequent/production profiles increase event counts; applicability excludes embroidery. The model does not authorize unrestricted machine commands.
- Emergency response: 0–0.05 events/month planning envelope, not an observed incident rate, with zero panel fraction for the physical emergency procedure. Never derive emergency accessibility from operational score.
- Watching machine processing: zero active/panel minutes in this ledger. That does not imply a machine can be left unattended; appropriate supervision is a separate safety requirement.
- Jog increment selection is a supporting subtask: do not add its duration again when a measured or composite jog episode already includes selecting the increment.

Physical-only and off-machine task rows use panel fraction exactly zero. Mixed rows reserve only a bounded fraction for the panel; loading stock, changing a tool, lubricating or washing resin must not be converted wholesale into screen dwell. Screen rows use a fraction below or up to one to allow visual checking and attention switching.

## Machine normalization

`mill` maps to CNC mill and router as a family hypothesis; actual per-graph identity and supported operations still govern. Laser engraver aliases laser. `plotter` expands into distinct vinyl, pen and inkjet families, but blade force is vinyl-only, pen selection pen-only, and blade/pen replacement excludes inkjet. Generic media loading can apply across those plotters.

`other-cnc` in the canonical taxonomy is broad and must **not** be mistaken for evidence that every such graph is a waterjet or embroidery machine. The graph-by-graph reconciliation in the immutable usage model is authoritative for choosing applicable scenario families. Universal tasks may be considered in contextual foam/waterjet/embroidery extensions; specific probing is restricted to mill/router/lathe. Generic controller screens are capabilities, not proof of a particular installed process.

## Integration without double counting

Do not simply add this ledger to the 966-row scenario timelines. Several timeline rows deliberately bundle material handling, readiness, diagnosis or maintenance; canonical tasks decompose those bundles. For each task or episode choose either its existing composite allocation or its supplemental decomposition, and record which was used. A whole-timeline frequency multiplied by every canonical subtask can manufacture demand that never happened.

Navigation menus, route selection, keyboards, confirmation dialogs and error/help overlays are **support transitions**, not separately generated jobs. Inherit their visits and panel-time allocation from the task that invoked them. A page requiring three navigation clicks does not create three independent user needs. Modal time is part of the initiating task's panel-time budget, not extra time. Keep physical completion and acknowledgement separate where supported.

Use a canonical task's frequency × active time × panel fraction as its total panel-time budget. Split that budget among task screens/support screens with allocation fractions summing to one. Visits/task can exceed one, but minutes must not be duplicated. A screen not mapped to any justified task stays unscored with a stated mapping gap; do not assign invented independent navigation demand to force 100% numeric coverage.

## Uncertainty and plausibility

These are broad conditional envelopes, not confidence intervals, observations, or quantiles. Upper endpoints for all 148 tasks cannot be summed into a feasible single-operator calendar; tasks are alternatives and triggered subsets. For realistic timelines constrain total operator hours, job counts, new-setup counts, maintenance schedules and fault events together. Commissioning must remain a separate horizon. Declared service cadence anchors are copied separately and do not assert observed adherence.

Recommended scoring presentation: show task count/time ranges and evidence labels, retain per-profile rankings, vary profile mix and frequency/time weights, and display safety criticality/discoverability independently. High-ranking frequent navigation is a symptom of routes, not proof it deserves more interface space than the underlying task.
