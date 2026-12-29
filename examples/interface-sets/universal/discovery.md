# Detected hardware — screen design history

**Source:** [discovery.yaml](discovery.yaml) · ID `universal-discovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `37f224a6806fe21d472304601eca7b670f99fff8d6154eae90fb118b18558eab` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Reads the controller's configuration and shows which machine types and peripherals were detected. The rest of the interface adapts to this.

- Route alias: `examples/shared-screens/machine-v1/connection/discovery.yaml` · [discovery.md](../../shared-screens/machine-v1/connection/discovery.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Prepare] Connection > [Detect] Detected hardware
- Machine dashboard > [Settings] Settings and information > [Detect machine] Detected hardware
- Machine dashboard > [Tasks] Print preparation > [Detect machine] Detected hardware

Direct incoming source references (6, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [laser-preflight.md](laser-preflight.md), [milling-preflight.md](milling-preflight.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md), [turning-preflight.md](turning-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1857/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+30/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1878).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-14
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-14). Historic evidence; reconcile actual current revision before acting.

Machine and peripherals: Machine and peripherals explains when a read is unavailable or still in progress and puts Connection next to the read action. Session transcript line 48722. Machine and peripherals explains when configuration reads are unavailable or in progress and puts the Connection link next to the read action. Before route examples/interface-sets/universal/discovery.yaml · source SHA-256 c900c60a5b0db0b8222d36712eb8241e48313329c7a03cb9bcc389fd8c59bc26 After route examples/interface-sets/universal/discovery.yaml · source SHA-256 5172f504a13396186ee2122d2769b1b91cf95b5fa9190eebd4acb6e139e0c7ca

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../docs/research/screen-reviews/universal/discovery.md). Historic evidence; reconcile actual current revision before acting.

# Machine and peripherals Historical compact browser first frame at 256×144 (JPEG `5c494bb849b2a5e04271bf905ad1a073e193d6f55e88514c62f0e84ae77f0656`). The machine capability explanation, Read machine configuration and ready status are legible. The action was not invoked. Historical round browser first frame at 360×360 (JPEG `9563c122ba7ee95efe9bcffd935613bc8fb33634908615a2b38f4ad8a5343fcc`). The two-line heading, explanation and query fit. The query label uses two lines and ends above the footer. Result rows require scrolling. Back and Stop remain separately visible. Interaction was not invoked in this capture. Historical desktop Universal browser replay JPEG SHA-256 `4c67744dd8a782cf2f190c3b4ff4b9c2231513e396f9ec19d457c36e992e60ec`. Configuration source and detection results fit down to the last partially visible card; scroll cue marks more. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

Related proposals on resolved shared body: [discovery.md](../../shared-screens/machine-v1/connection/discovery.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
