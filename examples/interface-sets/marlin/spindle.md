# Spindle — screen design history

**Source:** [spindle.yaml](spindle.yaml) · ID `marlin-spindle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cd6512f068daabe7e8ce19d748ffcbf36fe4d7ad9a4d6e5830f1b7d548c3a43b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/spindle-alt.yaml` · [spindle-alt.md](../../shared-screens/machine-v1/common/spindle-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Settings] Settings and information > [Health] Machine health > [All observations] Readings and controls > [Spindle] Spindle
- Info screen > [Menu] Main > [Configuration] Configuration > [More controls] More controls > [Installed peripherals] Installed peripherals > [Spindle] Spindle
- Info screen > [Menu] Main > [Configuration] Configuration > [More controls] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles > [Spindle] Spindle

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2013/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+282/−72).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4418/−774).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+9/−5869).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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


### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../docs/research/screen-reviews/marlin/spindle.md). Historic evidence; reconcile actual current revision before acting.

# Spindle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `da2f31ec712e6eb9da7eb8bfbd8c7599c3c46ab0a65cb1a53fac9829235b79d0`). The normalized and RPM editors use similar Numeric setpoint labels. The normalized label wraps to two lines. The warning about the explicit output mapping continues below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The two setpoint destinations use the [shared spindle editor captions](../host/spindle-editor-captions.md). ### Historical desktop initial viewport Browser replay JPEG SHA-256 `272d33bdfa186d978f48043ce7e0e3a047c7ca96a0e6bb28a29c353810835a2f` for marlin. The two numeric links, configured spindle label, RPM rows, normalized mapping note and first normalized preset are visible above the footer. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `d5b39bdb1e5751037423fcbf700d8d5fae0db4c7088ed44678db9c8f741a710b` for marlin. Both setpoint routes and the complete output-mapping warning fit. The mapping card begins at the scroll edge above Back and Stop. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `10d7db094e6efd125b0f893183726467f67a9cd7d2c7ef0ff0270dbeabe6f56a`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `b9b46cca1b30579390aa745d175681b11a5da6ad30192d4b6b00462e5a768ffe`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Related proposals on resolved shared body: [spindle-alt.md](../../shared-screens/machine-v1/common/spindle-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
