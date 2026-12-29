# Live Z adjustment — screen design history

**Source:** [babystep.yaml](babystep.yaml) · ID `universal-large-babystep` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `aa43cd2a960dea34d9630f295fa6600539fe6f25a6ea706fd178fd694eaa2f09` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Nudge the Z height in 0.01 mm steps while a job runs, typically to fix a first layer. Check the delivery status and the reported Z.

- Root kind: `container`.
- Component/node kinds in current source: `text` (39), `container` (36), `button` (12), `navigate` (11), `menu_link` (8), `machine_request` (6), `set_babystep` (6), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Live Z adjustment`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Reported Z`, `Unavailable`, `Steps may not show here`, `Total adjustment`, `Not reported`, `Ready`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(at(machine.capabilities, "babystep.during_job") ?? false) ? "Available during a job" : "Available only when Idle"`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Tune] Tune job > [Live Z adjustment] Live Z adjustment
- Universal workspace > [Motion] Manual movement > [Z offset] Home Z offset > [Live Z adjustment] Live Z adjustment
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration > [Live Z adjustment] Live Z adjustment

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [leveling.md](leveling.md), [tune.md](tune.md), [z-offset.md](z-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1461/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3658/−603).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+812/−4057).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+45/−70).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+107/−54).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+578/−79).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ['examples/interface-sets/universal-large/babystep.yaml', 'examples/interface-sets/universal-small/babystep.yaml', 'examples/interface-sets/prusa/babystep.yaml', 'examples/interface-sets/universal/babystep.yaml', 'examples/interface-sets/smoothie-glcd/babystep.yaml', 'examples/interface-sets/printer/babystep.yaml', 'examples/interface-sets/marlin/babystep.yaml', 'examples/shared-screens/machine-v1/common/babystep.yaml']

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 290. The 800×480 Live Z adjustment view already makes Reported Z 30 mm, Total adjustment Not reported and Live Z unsupported distinct. Preserve the signed button symbols, currently muted alongside 0.01 mm. The circle wraps the caveat and total but retains both actions; the bar hides the step pair below the first fold, and 144p shows only workspace facts. Those are eligibility concerns for Universal Large, not evidence that this machine supports babystepping. This is a guarded incremental adjustment, not a jog or an editable absolute value. Proposal 1: alert · revise | n24 | Use separate titleless nonclosable warnings for absent versus false capability, missing snapshot, unusable Z and actual state blockers. Preserve the exact Idle/during-job logic; require a non-null known mm reading and valid mapped Z before either dispatch. Use explicit host denial only when reported and keep recovery system-owned. | The source currently treats unreported capability as unsupported and checks known/mm without explicitly proving a non-null value or resolved ID. A local alert cannot establish fresh telemetry or authorization. Proposal 2: label · revise | n5, n23, n28, n29 | Keep centered primitive Reported Z with exact value and unit, caveat only for a valid observation, and separate Not reported total. Bind a distinct delivery line to session.live_z_delivery. Suppress unqualified Ready while pending or unresolved. Display capability scope with truthful short labels, not a promise of current eligibility. | Generic label does not guarantee centered numeric paint; n29's visibility currently makes its Idle-only branch unreachable. Ready may otherwise appear beside a pending request. Proposal 3: stack · accept | n26, n27 | Use an equal-width row with small gap, contrasting disabled outlines, current sign extensions and accessible signed names. Keep the measured readout and caveat together above it; on short wide variants place observations beside the step pair after reserving exits. | Protects the two clear signed targets without introducing a dial or accidental continuous movement. Proposal 4: scroll_area · revise | reported-z-name, n24 | Audit family eligibility first. Use one labeled vertical area for overflow on supported rectangles with status and step pair first, then secondary details. Keep fixed workspace navigation and exits; verify focus restoration on delivery changes. | The small previews cannot establish that compact Universal Large layouts are supported. Checks/uncertainties: Check 800×600, 1024×600 and larger eligibility and availability of a suitable alternative family. Compare rail geometry with Job and Motion. | Exercise timestamp, connection, capability, permission, known mm Z and mapping. Test Idle without excluded jobs, running/paused with babystep.during_job and Run/Hold prefixes, paused Idle, transitional jobs, alarms and stale/null readings. | Verify exactly one set_babystep to the resolved axis with −0.01 or +0.01, pending suppression, denial, accepted without observable Z change, uncertainty and no automatic retry. Never sum requests into a total. | Check actual hit separation, signed accessible names, translated amounts, touch, keyboard, encoder, joystick and two-button input, detours and resize. | No supported running fixture, accumulated adjustment observation, verified freshness rule or physical activation behavior is provided.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/babystep.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/babystep.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/babystep.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/babystep.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/babystep.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-13
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-13). Historic evidence; reconcile actual current revision before acting.

Live Z adjustment: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #babystep-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#babystep-3-1). Historic evidence; reconcile actual current revision before acting.

Put the reported Z on the fulcrum: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the reported value over the equal negative and positive steps so the operator can read the starting point and choose a direction in one glance. Give the steps more usable height, especially on the round display and landscape bar. Stack the two steps only on the narrow portrait bar, where full-width labels protect the sign, decimal and unit. Keep the warning adjacent, preserve disabled states and leave Back and Stop anchored. On Universal Large, center the state and put progress beside its percentage heading to expose more navigation. The shortest display retains its compact controls. The unpictured short-height and large fallback roots receive conservative alignment changes only. Verify unavailable readings, enabled controls, observation refresh, round-edge clearance and large-resolution spacing in additional frames. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum, and request companion destination frames to assess rail movement.

### Historical comparison or proposal — screen-layout-trials.html #saved9
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved9). Historic evidence; reconcile actual current revision before acting.

Live Z adjustment: The current position was lost beside two prominent jog controls. Increase its type and retain the adjustment caveat.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Live Z adjustment: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../docs/research/screen-reviews/universal-large/babystep.md). Historic evidence; reconcile actual current revision before acting.

# Live Z adjustment Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4224e186f7dffb80f23885d7cecdc122a994822b500429be755e83a03a4633c1`). The historical title truncates, while the adjustment warning and both signed 0.01 mm labels fully fit. Both options were left untouched. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/babystep.md#browser-initial-256144-compact). SHA-256 `ee8f675415c2cc3c2e4617782a6ab1c1ac984140efd869eb5b014e705ac17eab`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic controller fixture. The clearance advisory and both incremental Z actions fit above the footer. This fixture records the initial layout. No control was activated. JPEG SHA-256 `f860cfec8784be58270df9d2e1844e5e7bcd790835c450db1948a84a6a59dc9c`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M154/M155/M156 cloud replay
Thirteen native runtime viewport/family cases show mapped Reported Z, the steps caveat and separate total adjustment (not reported). In two tiny 256 × 144 layouts capability scope is entirely clipped when Ready. Isolated proposal adds scope to the existing Ready line; both show it and preserve Idle-only blocking, all recorded controls and bounds. No motion activation or shared YAML edits. [Runtime replay and exact patch](../../../docs/research/shift-notes-iris-20261224/M154-M156-LIVE-Z-CLOUD-20261229.json). M155 point-of-choice navigation and visual/hardware evidence remain pending.
