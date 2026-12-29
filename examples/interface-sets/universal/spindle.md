# Spindle — screen design history

**Source:** [spindle.yaml](spindle.yaml) · ID `universal-spindle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5d214321cb93ba3f4de8cfb92ae0b6b118ace88a727a2228401e7bdc149582c3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/spindle-alt.yaml` · [spindle-alt.md](../../shared-screens/machine-v1/common/spindle-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation > [Turning setup] Turning setup > [Spindle] Spindle
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Spindle] Spindle
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindle] Spindle

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2013/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+282/−72).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4419/−774).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−5868).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/spindle.yaml 12 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/spindle.yaml 14 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/spindle.yaml 14 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/spindle.yaml 14 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved6
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved6). Historic evidence; reconcile actual current revision before acting.

Spindle: The next speed was cut off. Smaller gaps expose the complete 6000 rpm choice without touching the values or permissions.

### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../docs/research/screen-reviews/universal/spindle.md). Historic evidence; reconcile actual current revision before acting.

# Spindle Source is `examples/interface-sets/universal/spindle.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `d9d9b6e3a96e62bb28caf322974a1e4838d9b5c553ad46f23b3602b280a43f95`). The historical RPM editor caption omits its unit. See the [shared caption repair](../host/spindle-editor-captions.md). The mapping warning continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `c80c0f097638e6cce08c57e3d1186562b431d06209e8737006f71fdbb2175dcf`. Normalized output guidance wraps tightly; mapping card continues below scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `ff327801fdb2c76dd366ac04f626845985ea71e1fb044dcca6c0691175a085f4`. Mapping and RPM choices fit; normalized controls continue below the scroll edge. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `1a95068d360e83f91d4ac72746ac80b349d81ab25d85a6d89881cd569a4633fa`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `ce3babaa6e029de8634dd5482a529c7efb4c372ea20434b5c14f371d466778f6`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Related proposals on resolved shared body: [spindle-alt.md](../../shared-screens/machine-v1/common/spindle-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
