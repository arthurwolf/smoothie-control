# Axis observations — screen design history

**Source:** [observe-axis.yaml](observe-axis.yaml) · ID `universal-large-observe-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7a6405fde94fc71e282c6c33789d554602cb8109144e207d6f3f762aff6c1a5b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only details of one axis (given as a parameter).

- Root kind: `container`.
- Component/node kinds in current source: `container` (37), `text` (32), `button` (15), `navigate` (14), `menu_link` (4), `back` (3), `icon` (3), `banner` (2), `divider` (2), `machine_request` (2), `refresh_status` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Axis observations`, `Axis unavailable.`, `Machine status`, `Back`, `Stop`, `Position is stale`, `Refresh`, `Displayed position`, `Machine position`, `Work position`, `Reference`, `Endstops`, `Fine movement`, `Coarse movement`, `Work system`, `State`.
- Addressable binding references (sample): `concat(parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X", " observations")`, `(machine.timestamp ?? 0) <= 0 ? "Waiting for status" : "Axis not available"`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(mach`; `{"when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machine.configured_axes ?? null) == nul`.

Authored navigation examples:
- Universal workspace > [Coordinates] Axis positions > [X] Axis observations

Outgoing authored navigation targets (sample): `status.yaml`, `stop.yaml`, `move-axis.yaml`, `work-offset.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [axis-info.md](axis-info.md), [move-axis.md](move-axis.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2879/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4097/−2840).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1728/−4102).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+12/−2).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+54/−26).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+10/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+319/−58).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 336. At 800×480 the warning Position is stale appears above three separate numerical 10 mm readings, and Reference says Unknown rather than the excerpt's Not reported. The 360 view cuts all three coordinate captions and units inside their cells. At 640×172 the warning is visible but no coordinate, and at 256×144 rail facts occupy the body. The highest priority source defect is the title and configured lookup treating B and C as X. The direct fallback lower-case axis and mapped fallback can therefore disagree. Navigation to movement forwards the original parameter, creating a serious observation/target mismatch. Proposal 1: key_value · accept | n4, n11–n25 | First make axis resolution exhaustive for x/y/z/a/b/c in the title, configured ID, all three position sources, homed and endstop keys; reject invalid parameters rather than defaulting to X. Use three inline mono pairs with short Displayed, Machine and Work labels in compact roots, stacking a value only if needed. Keep reported units, signs, validity and stale age. Show separate Min and Max reports when both are available and different, retaining direct aggregate precedence where authoritative. | Eliminates the risk of reading X while preparing B/C and makes complete values more useful than a three-column ellipsis grid. Proposal 2: banner · revise | position_stale | Keep a compact nonclosable warning banner bound to the OR of the three stale checks after fixing all six mapped IDs. Use the established orange warning token and a verified information asset. Add a short Help action only if an applicable existing explanation route is identified; a second icon would require a separately measured control. Preserve independent stale-age text at each affected position and remove the banner only when the actual stale condition clears. | The supplied banner condition is evidence of stale detection, but the numerical contradiction may come from different variant expressions or data timing. The current component has one optional text action, not separate information and help icon slots. Proposal 3: scroll_area · accept | Refresh | Use one vertical viewport with coordinate comparison first, then reference/endstops, Refresh and movement/work-system links; reserve compact warning and exits outside where feasible. Preserve the existing capability-gated axis_readback query timer and separate manual refresh_status feedback. | Prioritizes actual observations and permits full offscreen reading and navigation. Proposal 4: empty_state · accept | unavailable-reason | Use a centered small empty_state with the bound availability reason and Machine status action pushing status.yaml; retain the correctly resolved task title. | Distinguishes an absent axis from a slow status report without inventing coordinates. Checks/uncertainties: Use different synthetic Displayed, Machine and Work values for x/y/z/a/b/c, custom IDs, invalid arguments and missing mappings. Verify the same ID is used by the title, all observations, banner, homed and direct/min/max endstop logic. | Check each independently stale channel, zero, long signed positions, missing units, future timestamps, simultaneous triggers and authoritative aggregate precedence; reconcile the pictured Unknown Reference text with the effective root. | Inspect one-second axis_readback lifetime, query.status capability, repeated entry and exit, manual refresh_status pending/uncertain/not-sent and no duplicate polling. No jog on any observation action. | Verify Fine/Coarse pushes, work-offset route and fallback status route; test full physical reading, swipe, Back and resize. | No timer cancellation or host observation-subscription contract is supplied. Current status freshness, alternate roots and the warning/report inconsistency require trace evidence. A definition_list would require a separately maintained value array and cannot simply bind its literal items to these observations.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/observe-axis.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/observe-axis.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/observe-axis.yaml 9 0.0 x 9.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/observe-axis.yaml 9 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-06
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-06). Historic evidence; reconcile actual current revision before acting.

Axis observations: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Axis observations: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../docs/research/screen-reviews/universal-large/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

# A observations Historical round browser first frame at 360×360 with the synthetic profile (JPEG `bd59850bb27f43e3b86a531981c2ba0c5240ab0d43fb0baeea6431a48df26d3a`). The title is abbreviated to A… in the historical frame. The synthetic displayed and missing machine readings are distinct. The Work block starts below the initial viewport. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `568503dfa49a14d4ea70f544dc3b293eb3cfcdd7c00887ee9f790c2b1931d45d` for universal-large. A observations, refresh and both movement links fit beside the sidebar. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `b4e51d52d832af4aae335cd9b6ee999630596dfe9893a603deab9442b0ec7120` for universal-large. The position and reference heading and refresh advisory fit. The measurement cards begin at the scroll edge above Back and Stop. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S16 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 7a6405fde94fc71e282c6c33789d554602cb8109144e207d6f3f762aff6c1a5b. R19-S16-F3: X observations: 110 mm machine, 10 mm work, reference/endstops unreported.; R19-S16-F4: Actual separate readbacks verified; stale warning visible.; R19-S16-F5: Blocked return; unchanged X observations.. See docs/research/shift-notes.html#ref-R19-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S17 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 7a6405fde94fc71e282c6c33789d554602cb8109144e207d6f3f762aff6c1a5b. R19-S17-F3: X detail separates displayed 10, machine 110, work 10; stale warning.; R19-S17-F4: Verified separate readbacks and unreported reference/endstops.. See docs/research/shift-notes.html#ref-R19-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S5 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 7a6405fde94fc71e282c6c33789d554602cb8109144e207d6f3f762aff6c1a5b. R22-S5-F3: X detail machine110/work10, referenced, Max triggered.; R22-S5-F4: Blocked because expected open text absent; raw min/open and max/triggered both observed.. See docs/research/shift-notes.html#ref-R22-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S14 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 7a6405fde94fc71e282c6c33789d554602cb8109144e207d6f3f762aff6c1a5b. R22-S14-F3: X observation Referenced, Max triggered, distinct work/machine values.; R22-S14-F4: Raw min open / max triggered and homing flag verified.. See docs/research/shift-notes.html#ref-R22-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S15 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 7a6405fde94fc71e282c6c33789d554602cb8109144e207d6f3f762aff6c1a5b. R22-S15-F3: Y observation Both open, Not referenced.; R22-S15-F4: Verified actual Y telemetry.. See docs/research/shift-notes.html#ref-R22-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S17 actual operator navigation
Synthetic read-only browser preview cnc, 1440p; staged YAML SHA-256 7a6405fde94fc71e282c6c33789d554602cb8109144e207d6f3f762aff6c1a5b. R22-S17-F3: A observation Not referenced, Triggered, work40/machine140.; R22-S17-F4: Verified A state and direct switch flag.. See docs/research/shift-notes.html#ref-R22-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R28 astra-335-1: isolated comparison
Passive axis facts only: wrapped known/stale/missing readings, foreground measured text and reference tag to primitive text. Exact binding expressions, IDs, guards, typed actions and source wording retained. No coordinate resolver change, no machine actions. 3/3 matching static pairs. Full signed values wrapped onto two lines and Unknown now readable, but abbreviated heading and three fact labels still clip. Partial only. Pixel-identical entry: all readings below the shallow viewport; warning and exit visible. No meaningful entry improvement. All five facts already fit, and smaller candidate weakens hierarchy without useful benefit. Keep original. No production change or workflow approval. Baseline `7a6405fde94fc71e282c6c33789d554602cb8109144e207d6f3f762aff6c1a5b`; draft `52eca600de31854dfa92222f47054f40eb12fe80316f24a127dac40a9bdd9349`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r28-astra-335-1).
