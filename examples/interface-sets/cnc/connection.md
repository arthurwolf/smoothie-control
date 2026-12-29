# Connection — screen design history

**Source:** [connection.yaml](connection.yaml) · ID `cnc-connection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fe8442e86286b7eab1e9fbd31f3c32bb05fbc184b97033ea4ebef7d11fe892e6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the controller connection state and firmware identification, with links to set up or detect the controller. This is where to go when the panel says disconnected.

- Route alias: `examples/shared-screens/machine-v1/common/connection.yaml` · [connection.md](../../shared-screens/machine-v1/common/connection.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Settings] Settings and information > [Connection] Connection
- CNC operating modes > [Job] Job > [Job recovery] Job recovery > [Connection] Connection
- CNC operating modes > [Settings] Settings and information > [Health] Machine health > [Connection] Connection

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+165/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3374/−300).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3910).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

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

3.49-inch bar, landscape cnc/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-17
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-17). Historic evidence; reconcile actual current revision before acting.

Connection: Connection exposes a firmware capability check where supported, with feedback for configured rotary and coordinated movement. Session transcript line 27142. Connection includes a firmware check on hosts where the configured controller supports it. The screen reports whether the check has enabled configured rotary or coordinated movement. Before route examples/interface-sets/cnc/connection.yaml · source SHA-256 a38a13dd07cbd2ae33270d92b1533e17ffb82d3cbcd84c395ee7e6eb851930b0 After route examples/interface-sets/cnc/connection.yaml · source SHA-256 1afc00bbd308cbcbe2baeaa358f6b054e0c791de60a0fe77a9a5f08e2c618c49 Selected rendered-source diff

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../docs/research/screen-reviews/cnc/connection.md). Historic evidence; reconcile actual current revision before acting.

# CNC — Connection The browser qualification capture for `examples/interface-sets/cnc/connection.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `239b4dce1e07cfdb83cc8af3492b8a6dd11848e7a91c6758b912e3f83fcbf0b8`. The title, connection state and explanatory text fit. The exposed pause between the Refresh status button and the Back/Stop footer is narrow. The scroll pill is centered underneath Refresh status and does not cover its text in this frame. This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending. ## Additional browser sizes Compact renders the full header and Refresh status. The scroll pill overlaps Read machine configuration. Wide shows both actions and host connection guidance. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`. - 144p original scene JPEG SHA-256 `822379be946502245d80b703187d62c097c8f91ebe9e69eedc3f5f2b9beb060e` - 720p original scene JPEG SHA-256 `0b7dfe0aab7a567454fb4291291e01e7f1222c9c4d938dbfd4b1120b87f85346` ## Native rectangular and long-bar initial states Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings. | Viewport | Observation | PNG SHA-256 | | --- | --- | --- | | 600×450 | Disconnected transport, disabled Refresh status, and configuration link are visible. The dark disabled treatment remains distinguishable from the link. | `ea42644669cdca04e2477112d571280f672fbd94ef2b215bb38a8a4897755e3b` | | 800×480 | Disconnected transport, disabled Refresh status, and configuration link are visible. The dark disabled treatment remains distinguishable from the link. | `3ff536192c6fd66f71736149b9dcd7c38056f55e1e88dae6f4a8164eb98b1caf` | | 640×172 | Only the transport card is above the scroll indicator. | `34c8e35c9b5d13904040620709532f3f60679ab755250177ac4ae166bc7fcf54` | | 172×640 | The title fits. The configuration link wraps on two lines and the disconnected controls fit. | `840119da5448df5970f669cefcb4248d83269ee23ed9d5bc22df0a6eb172ce13` | The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The connected state, host guidance and Refresh status fit. The scroll cue sits in the narrow gap above the footer. JPEG SHA-256 `ad1d12961835b2e325942fdc594b318997cc1ffc86bb5b7ee85141e2d6b18f1b`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [connection.md](../../shared-screens/machine-v1/common/connection.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
