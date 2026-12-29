# Job recovery — screen design history

**Source:** [recovery.yaml](recovery.yaml) · ID `machine-v1-jobs-recovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows what is known about an interrupted or failed job and links to connection, alarms and the active job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `container` (48), `navigate` (32), `text` (24), `back` (16), `machine_request` (8), `refresh_status` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Job recovery`, `Job state unavailable`, `Job path unavailable`, `Connection`, `Refresh`, `Refresh status`, `Alarms`, `Job`, `parameters.return_to == "job" ? "Return to job" : "Job"`, `Back`, `Stop`, `Recovery`, `Connect`, `Recovery instructions and last reported job`.
- Addressable binding references (sample): `(machine.job.path ?? "") == "" ? "Job path unavailable" : concat("Last reported: ", machine.job.path)`, `parameters.return_to == "job" ? "Return to job" : "Job"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 27}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Job recovery] Job recovery
- Prusa: Home > [Job] Job > [Job recovery] Job recovery
- CNC: CNC operating modes > [Job] Job > [Machining monitor] Machining monitor > [Job recovery] Job recovery

Outgoing authored navigation targets (sample): `connection.yaml`, `shared/machine-v1/diagnostics/alarms.yaml`, `job.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (8, not a reachability claim): [job.md](../../../interface-sets/cnc/job.md), [job.md](../../../interface-sets/laser/job.md), [job.md](../../../interface-sets/lathe/job.md), [job.md](../../../interface-sets/plotter/job.md), [job.md](../../../interface-sets/printer/job.md), [job.md](../../../interface-sets/universal/job.md), [job.md](../common/job.md), [workflow.md](workflow.md).

Shared body for 9 explicit aliases: [cnc/job-recovery.yaml](../../../interface-sets/cnc/job-recovery.md), [laser/job-recovery.yaml](../../../interface-sets/laser/job-recovery.md), [lathe/job-recovery.yaml](../../../interface-sets/lathe/job-recovery.md), [marlin/job-recovery.yaml](../../../interface-sets/marlin/job-recovery.md), [plotter/job-recovery.yaml](../../../interface-sets/plotter/job-recovery.md), [printer/job-recovery.yaml](../../../interface-sets/printer/job-recovery.md), [prusa/job-recovery.yaml](../../../interface-sets/prusa/job-recovery.md), [smoothie-glcd/job-recovery.yaml](../../../interface-sets/smoothie-glcd/job-recovery.md), [universal/job-recovery.yaml](../../../interface-sets/universal/job-recovery.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2342/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+67/−193).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+190/−63).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+168/−57).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n32 'Job recovery' [heigh=48] ['shared/machine-v1/jobs/recovery.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/jobs/recovery.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 70. Job recovery remains identifiable in the supplied idle images, but a compact title binding can replace it with Checking or Not sent during refresh. The wide 800×480 layout gives four useful actions, though Job is left-stranded. At 360 and 256×144 the missing-path line is more prominent than No active job. The 640×172 faces have tiny icons and captions despite generous width. This screen reports evidence and offers recovery routes; it is not a resume control and does not need a progress wizard. Proposal 1: label · accept | n4/n6 | Keep Job recovery as the title throughout refresh. Use a distinct foreground job-state label mapped from machine.job.state, explicitly handling failed and known transition states where supported. Keep selected-not-started distinct from running. When confirmed idle with no path, omit the redundant missing-path line; otherwise label the full path Last reported or state that it is unavailable. | Keeps the operator oriented and prioritizes the state over the absent filename. Proposal 2: alert · accept | n6 | Separate refresh delivery from job evidence. Use a small nonclosable warning for unconfirmed/no-reply or not-sent refresh; show checking separately and keep last-known data qualified. Preserve the manual refresh_status request and pending guard. | Avoids losing the interrupted job's state while checking it and avoids confusing delivery with recovery. Proposal 3: panel · revise | Job recovery | Reserve a bounded reading region and measure status, then use a plain column panel with stretch alignment and two equally growing row stacks. Retain the separate right rail at 640×172. When paths expand on a short screen, give the reading region continuous scrolling rather than shrinking buttons below usable minima. | A plain panel defaults to clipping and its inner content does not automatically size the two action rows. An unbounded path can consume all available height. Proposal 4: stack · accept | n9/n10/n12/n13 | Use two stretching row stacks with equal growing peers and center icons and captions as one unit. Retain Connection, Refresh, Alarms and the parameter-aware Job action; use Connection rather than Connect when it only navigates. | Makes the two action types predictable and removes the left-stranded Job caption. Proposal 5: scroll_area · revise | n7 | Use a single named vertical viewport with character-wrapped mono path text, no line cap and fade:false where a continuation cue exists. Keep Last reported as a separate caption and show the unavailable state only when relevant. Preserve the refresh outcome outside long text when possible. Require explicit physical reading verification. | A text-only scroll_area is not proof of physical reading access, and its default gradient would obscure the path ending. Checks/uncertainties: Exercise idle with no path and with a last path, selected-not-started, failed, paused, suspended, running, complete, transitions and unknown. Do not infer a job from historical path alone. | For return_to:job verify exactly one Back; dashboard pushes job.yaml. Check local connection.yaml and shared alarms navigation on every host, including restoration after a detour. | Check manual refresh_status once while eligible, pending lock and late, denied or uncertain response; acknowledgment alone must not change job evidence. No automatic restart or resend. | Read near-identical long filename suffixes via touch, wheel and encoder; check joystick/buttons, 144p status height, round chords and bar action fit. | No interrupted or failed-job render, actual return_to:job history or independent freshness timestamp for the last file is shown.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-recovery.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: No active job and path unavailable are clear, but the four recovery shortcuts occupy almost the entire portrait body. recommendation: Use smaller shortcut rows and keep recovery status/prominent next steps first; consider explanation of why recovery is unavailable.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-recovery.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Round recovery view communicates No active job and job path unavailable; buttons occupy almost all body, footer cramped. recommendation: Condense shortcuts, retain prominent unavailable/no-active-job distinction.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-recovery.yaml: 3.49-inch bar, landscape cnc/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-recovery.yaml: 3.49-inch bar, landscape laser/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-recovery.yaml: 3.49-inch bar, landscape lathe/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-recovery.yaml: 3.49-inch bar, landscape marlin/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-recovery.yaml: 3.49-inch bar, landscape plotter/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-recovery.yaml: 3.49-inch bar, landscape printer/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-recovery.yaml: 3.49-inch bar, landscape prusa/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-recovery.yaml: 3.49-inch bar, landscape smoothie-glcd/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-recovery.yaml: 3.49-inch bar, landscape universal/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-recovery.yaml: 2.41-inch cnc/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-recovery.yaml: 2.41-inch laser/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-recovery.yaml: 2.41-inch lathe/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-recovery.yaml: 2.41-inch marlin/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-recovery.yaml: 2.41-inch plotter/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-recovery.yaml: 2.41-inch printer/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-recovery.yaml: 2.41-inch prusa/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-recovery.yaml: 2.41-inch smoothie-glcd/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-recovery.yaml: 2.41-inch universal/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-recovery.yaml: 1.85-inch round cnc/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-recovery.yaml: 1.85-inch round laser/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-recovery.yaml: 1.85-inch round lathe/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-recovery.yaml: 1.85-inch round marlin/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-recovery.yaml: 1.85-inch round plotter/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-recovery.yaml: 1.85-inch round printer/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-recovery.yaml: 1.85-inch round prusa/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-recovery.yaml: 1.85-inch round smoothie-glcd/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-recovery.yaml: 1.85-inch round universal/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-recovery.yaml: 3.49-inch bar, portrait cnc/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-recovery.yaml: 3.49-inch bar, portrait laser/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-recovery.yaml: 3.49-inch bar, portrait lathe/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-recovery.yaml: 3.49-inch bar, portrait marlin/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-recovery.yaml: 3.49-inch bar, portrait plotter/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-recovery.yaml: 3.49-inch bar, portrait printer/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-recovery.yaml: 3.49-inch bar, portrait prusa/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-recovery.yaml: 3.49-inch bar, portrait smoothie-glcd/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-recovery.yaml: 3.49-inch bar, portrait universal/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-38
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-38). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-recovery.yaml: After an interruption: The recovery route fits the status, guidance and first action together on a short display. Session transcript line 59790. Job and running screens keep the completion status, guidance and first action visible together on short displays. Before route examples/interface-sets/printer/job-recovery.yaml · source SHA-256 5ba1befdf9f2c6723cfcd2c36fbb5b9c5d4c62394636449fe40dad6722e5fa28 After route examples/interface-sets/printer/job-recovery.yaml · source SHA-256 50f572c5402a754239f57ee87c6f1c4303feba32df1665f6b27014cc9ee704ec

### Historical comparison or proposal — panel-design-study.html #s1
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s1). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-recovery.yaml: Job recovery: A lone play symbol looked like a command. The heading now identifies recovery, and both rows of controls share the space below the reported job.

### Historical comparison or proposal — astra-screen-design.html #job-recovery-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#job-recovery-0-3). Historic evidence; reconcile actual current revision before acting.

Make recovery actions a coherent four-tile cluster: Refresh status · 80 × 262 → 166 × 126 px The paused state and last reported file establish what needs recovery. Centering and stacking the lower pair matches the upper pair on roomy displays, making Alarms and Active job easier to find. On the narrow portrait bar, four full-width actions replace cramped half-width tiles while retaining the fixed Back and Stop row. Compact landscape and round layouts keep inline labels where height or edge clearance is limited. The smallest round and short unpictured variants need rendered checks for wrapping, key hints and focus reveal. The portrait title lacks a symbol, which cannot be restored through presentation fields. Verify observation refresh, populated alarms, unavailable states and rail continuity separately. Universal Large needs a size-policy review against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #job-recovery-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#job-recovery-0-0). Historic evidence; reconcile actual current revision before acting.

Make recovery actions a coherent four-tile cluster: Layout changes · icon stack, text align The paused state and last reported file establish what needs recovery. Centering and stacking the lower pair matches the upper pair on roomy displays, making Alarms and Active job easier to find. On the narrow portrait bar, four full-width actions replace cramped half-width tiles while retaining the fixed Back and Stop row. Compact landscape and round layouts keep inline labels where height or edge clearance is limited. The smallest round and short unpictured variants need rendered checks for wrapping, key hints and focus reveal. The portrait title lacks a symbol, which cannot be restored through presentation fields. Verify observation refresh, populated alarms, unavailable states and rail continuity separately. Universal Large needs a size-policy review against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #job-recovery-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#job-recovery-0-1). Historic evidence; reconcile actual current revision before acting.

Make recovery actions a coherent four-tile cluster: Layout changes · icon stack, text align The paused state and last reported file establish what needs recovery. Centering and stacking the lower pair matches the upper pair on roomy displays, making Alarms and Active job easier to find. On the narrow portrait bar, four full-width actions replace cramped half-width tiles while retaining the fixed Back and Stop row. Compact landscape and round layouts keep inline labels where height or edge clearance is limited. The smallest round and short unpictured variants need rendered checks for wrapping, key hints and focus reveal. The portrait title lacks a symbol, which cannot be restored through presentation fields. Verify observation refresh, populated alarms, unavailable states and rail continuity separately. Universal Large needs a size-policy review against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #trial4
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial4). Historic evidence; reconcile actual current revision before acting.

Job recovery: My assessment Accept. Alarms and Active job now follow the same icon and label arrangement as the two controls above. All four are easy to pick out at both sizes. Kilo Centered icons above each label in the tiles version make the four cards read as distinct touch targets, improving the card grid over the left-aligned icon rows in the original.

### Historical comparison or proposal — screen-layout-trials.html #trial4
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial4). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-recovery.yaml: Job recovery: My assessment Accept. Alarms and Active job now follow the same icon and label arrangement as the two controls above. All four are easy to pick out at both sizes. Kilo Centered icons above each label in the tiles version make the four cards read as distinct touch targets, improving the card grid over the left-aligned icon rows in the original.

### Historical comparison or proposal — shift-notes.html #iris-r7-screen-17fde6e005686cb96e852b13
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r7-screen-17fde6e005686cb96e852b13). Historic evidence; reconcile actual current revision before acting.

printer · job-recovery.yaml: shared/machine-v1/jobs/recovery.yaml · synthetic-connected-idle-v1 Observed: No active job and path unavailable are clear, but the four recovery shortcuts occupy almost the entire portrait body. Recommendation: Use smaller shortcut rows and keep recovery status/prominent next steps first; consider explanation of why recovery is unavailable.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-9fc0d4fd165a14056d78a7b0
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-9fc0d4fd165a14056d78a7b0). Historic evidence; reconcile actual current revision before acting.

laser/job-recovery.yaml: shared/machine-v1/jobs/recovery.yaml · synthetic-connected-idle-v1 Observed: Round recovery view communicates No active job and job path unavailable; buttons occupy almost all body, footer cramped. Recommendation: Condense shortcuts, retain prominent unavailable/no-active-job distinction.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-9fc0d4fd165a14056d78a7b0
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-9fc0d4fd165a14056d78a7b0). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-recovery.yaml: laser/job-recovery.yaml: shared/machine-v1/jobs/recovery.yaml · synthetic-connected-idle-v1 Observed: Round recovery view communicates No active job and job path unavailable; buttons occupy almost all body, footer cramped. Recommendation: Condense shortcuts, retain prominent unavailable/no-active-job distinction.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/cnc/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-recovery.yaml: # CNC Job Recovery Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). Round truncates the heading but repeats it in the body. Part of the review action is visible under the marker. Landscape shows the full action. See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/laser/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-recovery.yaml: # laser job-recovery ## Exact browser initial frame match at 1280×720 desktop This image matches an [inspected initial capture](../marlin/job-recovery.md) by JPEG SHA-256 `a531eb0eb5d88ca76d54f6e9bcb3ba7165076e053d0a13b573a31b0144cdc71f`. Review of interaction and alternate states remains separate. Historical compact Laser browser replay JPEG SHA-256 `7c88dc7aba6e8d9e98371caf52ee595a95db76f3acd86dcf479a687a2097e23e`. Historical heading repeats. The disconnected-job warning and reconnection guidance fit. Historical round Laser browser replay JPEG SHA-256 `e410188aaa92b53d102856ce23cd2e0e67b06acfeea67a31d3e4dd9463a11e8c`. The historical heading ellipsizes. The interrupted-job warning and reconnect guidance fit.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/lathe/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-recovery.yaml: # Job recovery Source is `examples/interface-sets/lathe/job-recovery.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `7fe7090bda2ade0602ea8e3d21add3b9cf18e1703d4f37e5ea62dc201bb3fe33`). The historical title truncates, but both reconnection and inspection cards fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `8a23b2031bafb8d8b57798710a14e534e7035c3cc943b9e55b063c7fefc29c90`. Historical heading repeats. The warning and reconnection guidance fit. Historical desktop Lathe browser replay JPEG SHA-256 `c01e9dddfb0e17bbcd935303ca552e31d55eef7a32ddf9e4c7bd2f06cf23e91b`. Historical heading repeats. Recovery warning and control link fit.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/marlin/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-recovery.yaml: # marlin job recovery ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning and first inspection instruction fit. The initial down marker indicates additional content. Later cards still require a scroll check. No machine action was exercised. JPEG SHA-256 `d54308631c529f0a3b40b423cc7cbe875453f55ceca4caa238649db123e56b62`. ## Compact browser wheel replay A wheel scroll exposed the full 18 px Open relevant controls button after its initial clip showed 8.48 px. Back and Stop retained their positions. The browser screenshot shows the inspection instructions and final link. PNG SHA-256 `0eca99dea46f8d7fe4c1ab3479bbbe4fc784cbae0080584857296760d3dee7e0`. The headless browser closed when the replay moved on to another family, so this interaction evidence covers Marlin only. ## Round browser consequence copy 360×360 round viewport. The heading is truncated to “After an…”. The complete warning and inspection instructions remain legible. The down marker indicates more content, and a small key hint from the final link is visible before its caption. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `b3a4253f1a1f3692cbc2e09d6c393e506bbb3d2ebd2de0e55d09ee27e31626c4`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning, inspection instruction and Open relevant controls are visible simultaneously. No machine action was exercised. JPEG SHA-256 `a531eb0eb5d88ca76d54f6e9bcb3ba7165076e053d0a13b573a31b0144cdc71f`.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/plotter/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-recovery.yaml: # plotter job recovery ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning and first inspection instruction fit. The initial down marker indicates additional content. Later cards still require a scroll check. No machine action was exercised. JPEG SHA-256 `b33a8854672840a658075bdcd5c3cbc32244ad40dd75a1b8e845155971473b09`. ## Round browser consequence copy 360×360 round viewport. The heading is truncated to “After an…”. The complete warning and inspection instructions remain legible. The down marker indicates more content, and a small key hint from the final link is visible before its caption. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `6b39f9325f15cac9b69f4bb692d127fa7cf7c8b8d565da5e0b0e700ce2a6ccf9`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning, inspection instruction and Open relevant controls are visible simultaneously. No machine action was exercised. JPEG SHA-256 `a531eb0eb5d88ca76d54f6e9bcb3ba7165076e053d0a13b573a31b0144cdc71f`.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/printer/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-recovery.yaml: # Job recovery Source is `examples/interface-sets/printer/job-recovery.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `df94e15de6419e895643260bc3987ac7a50ebfc9e245090a3ef17468178b21fc`). Both cards fit. Reconnection and inspection guidance is readable. The lower link needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `03909fe6155cec05d967b7c0fdf63c04e0cb33daa88ee82407411ad32850d5ba`. Historical heading repeats. The reconnection guidance continues below the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `421d597cea322bf9b7655d2e100837301371a4c748455c1b16aa8d622e739ab4`. Historical heading repeats. Both recovery guidance cards fit.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/prusa/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-recovery.yaml: # prusa job recovery ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning and first inspection instruction fit. The initial down marker indicates additional content. Later cards still require a scroll check. No machine action was exercised. JPEG SHA-256 `b7ab342177a37bb8c87f0f889736cedf3986f0712b84665eaca228f653e28b46`. ## Round browser consequence copy 360×360 round viewport. The heading is truncated to “After an…”. The complete warning and inspection instructions remain legible. The down marker indicates more content, and a small key hint from the final link is visible before its caption. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `b3a4253f1a1f3692cbc2e09d6c393e506bbb3d2ebd2de0e55d09ee27e31626c4`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning, inspection instruction and Open relevant controls are visible simultaneously. No machine action was exercised. JPEG SHA-256 `a531eb0eb5d88ca76d54f6e9bcb3ba7165076e053d0a13b573a31b0144cdc71f`.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/smoothie-glcd/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-recovery.yaml: # smoothie-glcd job recovery ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning and first inspection instruction fit. The initial down marker indicates additional content. Later cards still require a scroll check. No machine action was exercised. JPEG SHA-256 `879d0adc609d1f29180b4a14f45a59eaa9de8e9174b77d3e1400d83378fdb627`. ## Round browser consequence copy 360×360 round viewport. The heading is truncated to “After an…”. The complete warning and inspection instructions remain legible. The down marker indicates more content, and a small key hint from the final link is visible before its caption. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `5e6a3aad6b6028f85af43c6109293a79839d7cf83596f925c8b7ba4ac94eeca0`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning, inspection instruction and Open relevant controls are visible simultaneously. No machine action was exercised. JPEG SHA-256 `a531eb0eb5d88ca76d54f6e9bcb3ba7165076e053d0a13b573a31b0144cdc71f`.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../../docs/research/screen-reviews/universal/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-recovery.yaml: # Job recovery Source is `examples/interface-sets/universal/job-recovery.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `4aa1314cfb422c73670d0591ef964d505ce2fbaaabea2ec8effdc30c2e40d3b0`). Both cards fit. Reconnection and inspection guidance is readable. The lower link needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `fb21ed4e6ed73c95a2d45301542b3e4101c8bcd7925e245416c78988e30012df`. Historical heading repeats. Reconnection guidance continues below the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `421d597cea322bf9b7655d2e100837301371a4c748455c1b16aa8d622e739ab4`. Recovery copy and related controls fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R20 R20-S6 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1. R20-S6-F3: Recovery reports paused, path unavailable.; R20-S6-F4: Paused state verified.. See docs/research/shift-notes.html#ref-R20-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S7 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1. R20-S7-F3: Recovery says running, path unavailable.; R20-S7-F4: Read-only state verified.. See docs/research/shift-notes.html#ref-R20-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S8 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1. R20-S8-F6: Recovery state unconfirmed, path unavailable.; R20-S8-F7: Unknown state verified.; R20-S8-F10: Back to recovery.. See docs/research/shift-notes.html#ref-R20-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S12 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1. R20-S12-F4: Recovery unconfirmed, no path.; R20-S12-F5: Unknown state verified.. See docs/research/shift-notes.html#ref-R20-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1. R20-S15-F3: Recovery controller reports paused.; R20-S15-F4: Paused state and absent path verified.. See docs/research/shift-notes.html#ref-R20-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S14 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1. R25-S14-F5: Recovery explicitly unconfirmed state and unavailable path.; R25-S14-F6: Verified limitations.. See docs/research/shift-notes.html#ref-R25-S14, exact trace and actual capture. No production change or physical qualification.
