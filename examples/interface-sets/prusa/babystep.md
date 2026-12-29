# Live Z adjustment — screen design history

**Source:** [babystep.yaml](babystep.yaml) · ID `prusa-babystep` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d72e927e8974f5292055fce3f12f0c87faf6950218e540ce4c53126af850ae95` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Nudge the Z height in 0.01 mm steps while a job runs, typically to fix a first layer. Check the delivery status and the reported Z.

- Route alias: `examples/shared-screens/machine-v1/common/babystep.yaml` · [babystep.md](../../shared-screens/machine-v1/common/babystep.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Tune] Tune job > [Live Z adjustment] Live Z adjustment
- Home > [Control] Control > [Calibration and tests] Bed and calibration > [Live Z adjustment] Live Z adjustment
- Home > [Control] Control > [Move axis] Manual movement > [Z offset] Home Z offset > [Live Z adjustment] Live Z adjustment

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+543/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1825/−203).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−2170).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ['examples/interface-sets/universal-large/babystep.yaml', 'examples/interface-sets/universal-small/babystep.yaml', 'examples/interface-sets/prusa/babystep.yaml', 'examples/interface-sets/universal/babystep.yaml', 'examples/interface-sets/smoothie-glcd/babystep.yaml', 'examples/interface-sets/printer/babystep.yaml', 'examples/interface-sets/marlin/babystep.yaml', 'examples/shared-screens/machine-v1/common/babystep.yaml']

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

3.49-inch bar, landscape prusa/babystep.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/babystep.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/babystep.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/babystep.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-9
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-9). Historic evidence; reconcile actual current revision before acting.

Live Z adjustment: Live Z resolves the configured vertical axis and can stay available during a reported hold when the profile permits adjustment. The reading is labeled as reported position. Session transcript line 23389. Live Z adjustment uses the configured Z axis and remains available during a controller-reported hold when the profile allows in-job adjustment. Before route examples/interface-sets/prusa/babystep.yaml · source SHA-256 7151798db528a4a63b059f20a51716e572690fcbf4d4d689de9001f652767354 After route examples/interface-sets/prusa/babystep.yaml · source SHA-256 11b63a0d424c5306f8a1719d6a9120033cf16a4036f59ce734e7420a2e7f9fb2

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../docs/research/screen-reviews/prusa/babystep.md). Historic evidence; reconcile actual current revision before acting.

# Live Z adjustment Historical round browser first frame at 360×360 with the synthetic profile (JPEG `1a922fd3d920345707c029eb2b93b466e823cb01eea20a5258dca3e05e09ee93`). The historical title truncates, while the adjustment warning and both signed 0.01 mm labels fully fit. Both options were left untouched. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/babystep.md#browser-initial-256144-compact). SHA-256 `ee8f675415c2cc3c2e4617782a6ab1c1ac984140efd869eb5b014e705ac17eab`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/babystep.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `f451cfa098d901d5011600d468273a6c067c308908cad1879e394bd84fedecf8`.

Related proposals on resolved shared body: [babystep.md](../../shared-screens/machine-v1/common/babystep.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
