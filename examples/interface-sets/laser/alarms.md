# Alarms — screen design history

**Source:** [alarms.yaml](alarms.yaml) · ID `laser-alarms` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b9f4d99099e587d645f6e7f9303e0e294a1cc30a34eeeef3aab225047d1eda88` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the alarms the controller reports, with machine state, probe and door readings, so you can see why the machine stopped or refuses to run.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/alarms.yaml` · [alarms.md](../../shared-screens/machine-v1/diagnostics/alarms.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Stop] Software stop > [Inspect alarms] Alarms
- Laser workflow > [Job] Job > [Job recovery] Job recovery > [Alarms] Alarms
- Laser workflow > [Settings] Settings and information > [Health] Machine health > [Alarms] Alarms

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+951/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−963).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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

3.49-inch bar, landscape laser/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Alarm unavailable is visible but its relationship to Idle is ambiguous: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 · cyberpunk-dark Observed: 360 square alarm screen: “Alarm status unavailable” is prominent, state Idle, Probe/Door No reading, Refresh and Connection visible. This is good unknown-state wording, but passive cards do not tell operator that Idle is not a readiness confirmation. Recommendation: Use persistent alert with plain distinction between job-motion state and unavailable alarm/door data; keep refresh and connection routes. No assertion of interlock or safe state. Same unknown-state cluster as laser home. Component: alert · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Alarm ambiguity reproduced on the same round-square fixture: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: The same laser alarm screen shows Idle beside unavailable alarm, probe and door readings; baseline comparison recaptured. Recommendation: The proposed alert failed to render; repair draft syntax, no UI improvement verified. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-1fd6e038cd875fb657372bd1
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-1fd6e038cd875fb657372bd1). Historic evidence; reconcile actual current revision before acting.

Wide alarm screen repeats R4 readiness ambiguity with spare space: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: 800×480 puts Alarm status unavailable prominently above Idle, Probe and Door no reading. All actions fit, ample space for local explanation. Recommendation: Use persistent short non-actionable explanation that Idle is not evidence of alarm/door readiness. Do not equate missing values with fault or unsafe state. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r6-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Laser alarm baseline reproduced: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: Idle remains next to unavailable alarm status and no probe/door reading. Recommendation: Repair candidate alert ID and re-render before judging usability. Never treat Idle as proof of readiness. Component candidate: alert. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../docs/research/screen-reviews/laser/alarms.md). Historic evidence; reconcile actual current revision before acting.

# Laser alarms ## Browser initial 256×144 Machine state and first alarm fit. An active alarm fixture remains open. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `94e5cb933f391047a941785df47c291007ab5a33cf5d8ffa284bb0dc356ce994`. No controller action was exercised. ## Browser initial 360×360 round The heading renders as “Alarms and…”. The frame predates the [shared two-line title repair](../shared-causes.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `c1105a1a75a3e6f03f78f5a31abcb20028c2598c20807a3a0ba571458bb5969a`. ## Browser initial 1280×720 desktop The full title, idle readouts and both alarm actions fit. Clearing an alarm was left inactive. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `a595c8b43eeb38eeef8384b94593c70a952f14b01d1f0909845e7e545d0e3b4f`.

Related proposals on resolved shared body: [alarms.md](../../shared-screens/machine-v1/diagnostics/alarms.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
