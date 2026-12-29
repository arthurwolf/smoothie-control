# Live inputs — screen design history

**Source:** [live-inputs.yaml](live-inputs.yaml) · ID `universal-large-live-inputs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4a5b1a664de399ecc3cae435dca70de99b97758d13e7eacfd2a85e69c289dfef` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Live readings of probe, door, coolant and light inputs.

- Root kind: `container`.
- Component/node kinds in current source: `container` (28), `text` (24), `button` (6), `navigate` (6), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `machine_request` (2), `refresh_status` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Live inputs`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Refresh`, `Refresh observations`, `Probe`, `concat(text(machine.probe ?? "No reading"), "")`, `Door`, `concat(text(machine.door ?? "No reading"), "")`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `concat(text(machine.probe ?? "No reading"), "")`, `concat(text(machine.door ?? "No reading"), "")`, `concat(text(machine.coolant ?? "No reading"), "")`, `concat(text(machine.light ?? "No reading"), "")`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Inputs] Live inputs

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [diagnostics.md](diagnostics.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1719/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3360/−847).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+114/−3398).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+63/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+72/−26).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 324. Preserve the restored 800×480 appearance: four rounded white surfaces, muted centered captions and larger centered values beneath the broad Refresh action. The 360 variant instead compresses Probe, Door and Coolant into three cells showing No r… while Light occupies the full next row. This is genuine in-cell truncation, not scroll continuation. At 640×172 only Refresh fits; at 256×144 State and File displace the readings. This page is passive observation with a manual status request, not a bank of toggles or alarm lamps. Proposal 1: stack · accept | n25–n35 | Keep the 800×480 tile surfaces, captions and typography unchanged. In the round root use two row stacks of two equally growing existing tiles, small gaps and centered contents; measure the complete missing-state phrase and allow a second line when necessary. | Makes the four states equally readable without substituting LEDs or redesigning the restored view. Proposal 2: scroll_area · revise | n22 | Keep the wide and fitting round Refresh-first appearance. On genuinely short retained roots prioritize a complete reading pair and place the labeled Refresh alongside or after the group as fit permits. Use one labeled vertical fill scroll_area only for overflow, with fade false when a continuation cue exists and fixed exits. Preserve refresh_status and all delivery labels; guard duplicate pending activation against screen.status_refresh_delivery. | Putting Refresh last on every compact layout would regress the existing round flow, and a default 20 px fade can obscure the final focusable control. The supplied n22 has no explicit pending lockout. Checks/uncertainties: Require a matched wide visual comparison preserving tile radius, surface, alignment, type hierarchy and ordering. On 360 inspect two equal rows with full No reading values and actual top/bottom chord clearance. | Use fixture values including false, zero, open, triggered, null, empty and longer reported strings. Preserve the identity and profile visibility of each tile; do not conflate false with missing. | Inspect one refresh_status request per deliberate activation, pending, uncertain, not_sent and fresh/unchanged return, with no automatic replay after system recovery. | Verify passive-content access by physical controls and wheel, swipe without refresh, Back to Diagnostics, preserved scroll on resize and the actual Universal Large eligibility boundary. | The local variant parent conditions are not fully supplied, and the separate shared Live inputs example cannot establish their layout. No evidence justifies the historical status_led substitution, a definition_list, or replacing the restored appearance with new card styling.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/live-inputs.yaml 3 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/live-inputs.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/live-inputs.yaml 7 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/live-inputs.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-36
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-36). Historic evidence; reconcile actual current revision before acting.

Live inputs: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Live inputs: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../docs/research/screen-reviews/universal-large/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

# Live inputs Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `19944995301d853517424397eadf99a4bb94238ea6792aa20f106267b1251e47`). The observation-only guidance and Probe and Door labels are readable. Their values begin below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `f5c3d31fe5d1eca5dc33dad99820afdcf9356de75e7b909518cf3224b735f87b`). Live inputs, guidance and the Probe and Door placeholders fit. Coolant and Light values continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `949a0b9c6d6f890c3230369a3673fee3b20df0c006364d05b859372430422643` for universal-large. Four missing input readings and Refresh observations fit. The status sidebar is visible. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
