# Select work system — screen design history

**Source:** [work-offset.yaml](work-offset.yaml) · ID `cnc-work-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5fdf33e1e3e28afcff3e328bc5c102243b6357a20f7c77ab712372209786322c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See the active work coordinate system, switch between G54 to G59 and start setting an origin.

- Route alias: `examples/shared-screens/machine-v1/motion/work-offset.yaml` · [work-offset.md](../../shared-screens/machine-v1/motion/work-offset.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system
- CNC operating modes > [Setup] Milling preparation > [Select work system] Select work system
- CNC operating modes > [Jog] Manual movement > [Z offset] Home Z offset > [Set a work origin] Select work system

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1041/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+63/−21).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1083).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-09 · Agent report (not independent verification), Claude 9ba034a7-866d-43b2-b5af-aaa5b0fc309c item 04f36426-0726-4f26-94b5-6916f6761735: Both runs fail the same way, because `cnc/work-offset.yaml` is already missing there. So no real-screen test exercises the forwarding redirects. I'm adding one.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; rg -n "'Select'|\"Select\"|Select work system|Select system" examples/interface-sets/*.py examples/shared-screens/author.py | cut -c1-220 | head; rg -n "text: .?Select.?$|Select work|title:" examples/interface-sets/cnc/work-offset.yaml | head -20; cat /media/arthur/tmp/smoothie-control-shift-fixes/rv23.count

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

3.49-inch bar, landscape cnc/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-14
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-14). Historic evidence; reconcile actual current revision before acting.

Work coordinate shortcuts: The short Work coordinate screen exposes all six systems and retains separate access to G54 zeroing. The reported active system stays above the choices. Session transcript line 58520. Short rectangular Work origin screens retain access to all six coordinate-system details and their zero confirmations. Before route examples/interface-sets/cnc/work-offset.yaml · source SHA-256 a388fcf22c747aa144dc9370bd8375ae042c3fa4d01bd4b72b944a4b888a19ab After route examples/interface-sets/cnc/work-offset.yaml · source SHA-256 599fe560cad9927d788eb914b9e0ad5f733b485a0bfc709819f57d89f3f70f39

### Historical comparison or proposal — panel-design-study.html #s21
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s21). Historic evidence; reconcile actual current revision before acting.

Work coordinate system: A target identifies the active work frame. The highlighted system stays separate from the action that opens zeroing.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../docs/research/screen-reviews/cnc/work-offset.md). Historic evidence; reconcile actual current revision before acting.

# CNC Work coordinate system Historical default-theme browser replay of `work-offset.yaml` with the synthetic profile. The [capture matrix](browser-capture-matrix-2.md) records the 256×144, 360×360 round and 1280×720 evidence. The first compact option label touches the old marker, and round truncates the title while keeping the separation between selection and zeroing readable. Landscape displays the six coordinate selections and the separate zeroing route. No command was activated. Additional themes, native rendering and physical input remain open. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

Related proposals on resolved shared body: [work-offset.md](../../shared-screens/machine-v1/motion/work-offset.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
