# Filament — screen design history

**Source:** [filament.yaml](filament.yaml) · ID `printer-filament` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `800608f188de6efb31fe06ecec58b789b770895d3e9cecd083c3b39fe4ed0b92` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Entry point for printer filament work, leading to preheating and extrusion override.

- Route alias: `examples/shared-screens/machine-v1/common/filament.yaml` · [filament.md](../../shared-screens/machine-v1/common/filament.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Prepare] Print preparation > [Filament] Filament
- Printer dashboard > [Move] Manual movement > [Filament setup] Filament
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [All preparation] Prepare machine > [Filament] Filament

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1101/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3213/−337).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3983).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−3).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root cnc/coordinate-systems.yaml cnc/live-network.yaml cnc/axis-info.yaml cnc/cancel-confirm.yaml printer/override-adjust.yaml printer/override-presets.yaml printer/filament.yaml | cut -c1-420 # nofilter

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

2.41-inch printer/filament.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/filament.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/filament.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-28
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-28). Historic evidence; reconcile actual current revision before acting.

Filament preparation: Filament controls suppress numeric readings when the controller is disconnected or the configured output units do not match the panel. Session transcript line 24844. Filament and output panels hide numeric readings when the controller is disconnected or the configured output units do not match the panel. Before route examples/interface-sets/printer/filament.yaml · source SHA-256 85a8f29cacd1251c5859e0acbd4d9181c8ea5a8907b0337c644f919a880fb494 After route examples/interface-sets/printer/filament.yaml · source SHA-256 b5f38e9b69e17a6f7f44c710435368fb36db50984c0cfe448e7a36e6045a9762

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../docs/research/screen-reviews/printer/filament.md). Historic evidence; reconcile actual current revision before acting.

# Filament Source is `examples/interface-sets/printer/filament.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `f88d3b69e14d5552751916e08afbf2e19971f09bbcd09eae72b0dffa20e5009b`). Both navigation links fit under the two-line heading. The extruder requirement continues below the visible scroll region. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `4013ca679864565221d2c4a038a6d0e2356cecaf5f0d309c379539d66d4413ba`. Both navigation links, the load policy and subdued action fit. Historical desktop Printer browser replay JPEG SHA-256 `6f68457aca4f2e03eee9fc09c42373236310d396b2f5e84e1c011c4a8545979a`. Both preparation links, subdued action and policy explanation fit.

Related proposals on resolved shared body: [filament.md](../../shared-screens/machine-v1/common/filament.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · A12/A13 manual feed and mapped hotend
18/18 passive native journeys show correct measured/target, unsupported feed blocked. Isolated V2 labels manual instructions and selected controller output in dual-tool fixture, hides both unsupported feed groups only when explicitly false; 9/9 unverified feed cases unchanged. Initial Hotend/Print flow visibility improves, 54/54 fully visible after focus, no activation. [Evidence and exact proposal](../../../docs/research/shift-notes-iris-20261224/A12-A13-FILAMENT-MANUAL-MODE-CLOUD-20261229.json). No owner adoption or compositor review.
