# Spindle — screen design history

**Source:** [spindle.yaml](spindle.yaml) · ID `plotter-spindle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2561f66917956186b1f034c2e1f383e45d80b941c19a44debf6db5b7c5b6ab38` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the spindle speed or stop it.

- Route alias: `examples/shared-screens/machine-v1/common/spindle.yaml` · [spindle.md](../../shared-screens/machine-v1/common/spindle.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Spindle] Spindle
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindle] Spindle
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles > [Spindle] Spindle

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2013/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+282/−72).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4418/−774).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−5868).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../docs/research/screen-reviews/plotter/spindle.md). Historic evidence; reconcile actual current revision before acting.

# Spindle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `a5308398dc138f5b3429197228078816c2956dd51c4159a3c961e8c57370a6b5`). The normalized and RPM editors use similar Numeric setpoint labels. The normalized label wraps to two lines. The warning about the explicit output mapping continues below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The two setpoint destinations use the [shared spindle editor captions](../host/spindle-editor-captions.md). ### Historical desktop initial viewport Browser replay JPEG SHA-256 `01b430f8822fb23afdddb7e76b0341a3528353b5fe1aa82b592aad418929fe34` for plotter. Both numeric editors, the RPM choices, and the normalized-output warning fit. Further normalized choices continue below the initial edge. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `987079fb99cd161fa93223c9dd8ef8506de21971b807f4956a911ff8a4729610` for plotter. Both setpoint routes and the complete output-mapping warning fit. The mapping card begins at the scroll edge above Back and Stop. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `2e10c6c3f525bbb0b68ec7e63c493bf0487515730cfe94728c9b2d1649776fbe`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `65fb04095087230d7343fa9ec72d24e4199ef66763ffa0b761243bfc9f82d7df`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Related proposals on resolved shared body: [spindle.md](../../shared-screens/machine-v1/common/spindle.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
