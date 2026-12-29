# Probe and reference — screen design history

**Source:** [probe.yaml](probe.yaml) · ID `cnc-probe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c7b6c6e8aa2baec44985b4fa4ec8b199e720b0cbd87127432ec00ac18fe453e3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Probe signal and Z reference readings.

- Route alias: `examples/shared-screens/machine-v1/common/probe.yaml` · [probe.md](../../shared-screens/machine-v1/common/probe.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Probe] Probe and reference
- CNC operating modes > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Probe and reference] Probe and reference
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Probe] Probe and reference

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1224/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2367/−506).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−3088).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: for f in ('examples/shared-screens/machine-v1/common/z-offset.yaml','examples/interface-sets/cnc/probe.yaml','examples/interface-sets/universal/milling-preflight.yaml','examples/interface-sets/universal/operation-center.yaml'):
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ## examples/interface-sets/cnc/probe.yaml [('smoothie-control:route-alias', {'kind': 'navigate', 'target': 'shared/machine-v1/common/probe.yaml', 'arguments': {}})]

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Reported Z is displayed separately from unavailable probe signal and active system. All three actions and footer fit. recommendation: Preserve explicit unknown values; keep signal readiness distinct from coordinate readback.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-12
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-12). Historic evidence; reconcile actual current revision before acting.

Probe and reference: The probing screen follows the profile’s configured axis map for its position observations. Reported units travel with the readings. Session transcript line 27972. Reference axes, machine status, dashboards, job monitors, probing and calibration use configured axis identifiers. Homing sends the selected configured axis, and position readings show their reported units. Before route examples/interface-sets/cnc/probe.yaml · source SHA-256 81c21f950a7fce8dfe44381826e731784167e2e8433444608afb15745007526b After route examples/interface-sets/cnc/probe.yaml · source SHA-256 8626f9350f7efb74813696ff00c90c3b566490a7acae1f38438042593e3aa28e

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../docs/research/screen-reviews/cnc/probe.md). Historic evidence; reconcile actual current revision before acting.

# CNC — Probe Browser qualification of `examples/interface-sets/cnc/probe.yaml` with the synthetic loopback controller and 360×360 round preset. The retained scene is a 540×541 JPEG from build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `b85bdbad4db06aa1df9fdddfc208e8236e8e1b5df6401058af175999aaf909d5`. The header truncates to “Probe an…”. Probe input uses the missing-data dash, Z position and Refresh probe state are readable, and the footer actions remain distinct. The next card is barely visible behind the indicator. Initial frame only. Alternate geometry, empty and focused states, native fonts, scrolling and physical input remain pending. ## Additional browser sizes The full Probe and reference title fits at both rectangular presets. At the compact preset, the scroll pill overlays the Refresh probe state label; the wider preset exposes the disabled Run probing cycle action and its explanation. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`. - 144p original scene JPEG SHA-256 `c60ac71312086544bd85d9a6727642b8dd5c7a1403700b9fa8fd5b1dcdaf64b4` - 720p original scene JPEG SHA-256 `cd03c426c9dc6aad413960052a99fea6bcf363c61b82ff4f470d4ca4999b1c08` The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-2.md) was also inspected at logical panel size. The heading ellipsizes. The missing probe input, Z value and refresh action fit above the scroll marker. JPEG SHA-256 `f6a30747a240fa53203e6489c56ccb5c4a11cd7397fcca5895cf038f6653794f`.

Related proposals on resolved shared body: [probe.md](../../shared-screens/machine-v1/common/probe.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
