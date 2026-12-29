# More controls — screen design history

**Source:** [extensions.yaml](extensions.yaml) · ID `lathe-extensions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5d9f6ba640bc0fdd5543f5d329ec798e6e611b921a0752bd95b88695a8309a20` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Catch-all menu of other tasks (status, jobs, preparation, motion, peripherals, tuning, settings).

- Route alias: `examples/shared-screens/machine-v1/extensions.yaml` · [extensions.md](../../shared-screens/machine-v1/extensions.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Presets] Override presets > [Available tools] More controls
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Fan] Cooling fan > [Available tools] More controls

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+906/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−906).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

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

3.49-inch bar, landscape lathe/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/extensions.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/lathe/extensions.md). Historic evidence; reconcile actual current revision before acting.

# Lathe extensions ## Browser initial 256×144 Four links fit and Motion / offsets begins at the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `8dd718398c4bd1ef91e58196b0bbf3b4cfab3fb30dc9cad9ccc74a044fd6aab7`. Historical round Lathe browser replay JPEG SHA-256 `1d09436cd29db34818827061d914f7a3fb47b69479edfa35bfc983077fa008bf`. The title ellipsizes. Three destinations fit above the footer. Historical desktop Lathe browser replay JPEG SHA-256 `a7b37e049380bf873ca4b4c27f3f17621d78fda872bf0943eb450dc3122ea0d7`. Eight destinations and the fixed Stop action fit.

Related proposals on resolved shared body: [extensions.md](../../shared-screens/machine-v1/extensions.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
