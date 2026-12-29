# Machine diagnostics — screen design history

**Source:** [diagnostics.yaml](diagnostics.yaml) · ID `prusa-diagnostics` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b91652f4b7ca85c34088d091fee66dadb2e6ad72e651329e17adbe27bf032783` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Machine health readings in one place, with links to alarms, inputs, power, network and detection.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/overview.yaml` · [overview.md](../../shared-screens/machine-v1/diagnostics/overview.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Settings] Settings and information > [Diagnostics] Machine diagnostics
- Home > [Info] Info > [Sensor info] Machine diagnostics
- Home > [Settings] Settings and information > [Health] Machine health > [Diagnostics] Machine diagnostics

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1218/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1218).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/diagnostics.yaml 10 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../docs/research/screen-reviews/prusa/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

# Machine diagnostics Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact initial browser screen at 256×144 (JPEG `dc33f04631856aa552b680b3a3962bf632d89f3931b2e0a1747d2a586055fdb3`). Inputs, Power, Network and the unavailable SD reading are legible. Back and Stop stay visible. Lower readings are outside the initial scroll window. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The header truncates at “Machine…”. Inputs, Power and Network fit. SD present reaches the lower body clip. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `629987fc5cabe7dd7e2d51504681fb3254af94d29fa5e773fe7e862db3225942`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `87136474516d9f450b200ef963b8defe0cf69d209344359e31efe234f3d34490` for prusa. Inputs, Power and Network and the four unset observations fit. Alarms and Axis observations fit, with further destinations below the scroll cue. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Related proposals on resolved shared body: [overview.md](../../shared-screens/machine-v1/diagnostics/overview.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B13
Actual synthetic static review at 256×144: Tiny Prusa diagnostics has six useful, readable action labels in two rows and the Host SD card state is explicitly unknown. Scroll cue sits immediately above the footer; only the first diagnostic row is visible. Test scrolling and focus at 256×144; do not infer other rows are unreachable. Existing status rows and compact navigation are promising. See docs/research/shift-notes.html#ref-R12-B13.
