# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `lathe-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `296927959b6c20bb1b87f9b9bc7d43c4850e926d6565f039ad7170cfea83a94f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Change one running override (feed, flow or laser speed, chosen by parameter) in steps.

- Route alias: `examples/shared-screens/machine-v1/overrides/without-extruder/override-adjust.yaml` · [override-adjust.md](../../shared-screens/machine-v1/overrides/without-extruder/override-adjust.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment
- Lathe operating modes > [Job] Job > [Turning monitor] Turning monitor > [Adjust feed] Override adjustment
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Presets] Override presets > [Review draft] Override adjustment

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2847/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4804/−1752).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−5886).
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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/override-adjust.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../docs/research/screen-reviews/lathe/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

# Lathe override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../lathe/adjust-feed.md). SHA-256 `b0177fb1c8c70cece3da5a3c710615c99e8b22e866fd21ef03218c7d247ccbc9`. Alternate states and interactions need separate evidence. Historical compact Lathe browser replay JPEG SHA-256 `e63d98af715ff3a580810c476b31a2fd164b689cbef6e302047abebef2f72e2d`. The requested percentage, two presets and Apply fit. Historical round Lathe browser replay JPEG SHA-256 `6e52f152a6692c208b74f2d539dffa1ed6c4364c75658e24895177b8407220dc`. The percentage, presets and Apply fit.

Related proposals on resolved shared body: [override-adjust.md](../../shared-screens/machine-v1/overrides/without-extruder/override-adjust.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
