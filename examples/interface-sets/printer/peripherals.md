# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `printer-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3d0f3ba90e5b241e957403a607afb28ada3b5f6a6e62dc464d7e76081ec0f5f0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Route alias: `examples/shared-screens/machine-v1/common/peripherals.yaml` · [peripherals.md](../../shared-screens/machine-v1/common/peripherals.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [Installed peripherals] Installed peripherals

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+930/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1933/−423).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−2442).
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

3.49-inch bar, landscape printer/peripherals.yaml 5 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/peripherals.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/peripherals.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/peripherals.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/printer/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# Peripherals Source is `examples/interface-sets/printer/peripherals.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `e994e1b1ee23841c557985dec3e2ba9e6bf038b90acf79e5c23041414a028da0`). Precision output controls, Hotend and Heated bed fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `5870522cc704f19ed54b398995181a0eca4e6d81b53b4514adf20a85f86592c8`. Four peripheral destinations fit. Spindle starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `08da95916bf0b16b6e62fd973b8f42b5e489ab32840c68424f681bb6783158a8`. All six peripheral destinations fit.

Related proposals on resolved shared body: [peripherals.md](../../shared-screens/machine-v1/common/peripherals.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
