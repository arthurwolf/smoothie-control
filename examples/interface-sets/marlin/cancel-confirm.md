# Cancel job? — screen design history

**Source:** [cancel-confirm.yaml](cancel-confirm.yaml) · ID `marlin-cancel-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5d99b54a413308a6f97b8e210402b2d81a04ca971f44c6cb91e8d4d6d832458a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before ending the running job. It should make clear which job is affected and offer an obvious way to keep it.

- Route alias: `examples/shared-screens/machine-v1/common/cancel-confirm.yaml` · [cancel-confirm.md](../../shared-screens/machine-v1/common/cancel-confirm.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Choose file] Files > [Current job] Job > [Cancel job…] Cancel job?
- Info screen > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Review cancellation] Cancel job?
- Info screen > [Menu] Main > [Choose file] Files > [Review] Review job > [Print monitor] Print monitor > [Cancel…] Cancel job?

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+519/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+32/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1853/−188).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−2197).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: M examples/interface-sets/marlin/cancel-confirm.yaml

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

3.49-inch bar, landscape marlin/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-23
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-23). Historic evidence; reconcile actual current revision before acting.

Cancel job?: Cancellation is tied to the job being reviewed. If controller playback changes before the request is sent, the old confirmation cannot cancel the replacement job. Session transcript line 15049. Cancel confirmation checks that the reviewed job still matches controller playback when the command is sent. Before route examples/interface-sets/marlin/cancel-confirm.yaml · source SHA-256 3530243a405317b19de52750b040b4de4e799c98e970281d3606bb80acc6f07e After route examples/interface-sets/marlin/cancel-confirm.yaml · source SHA-256 c38f47f851a6b4b1d9c8d739942f14068e0d0481bd5d7f7def834b773f4487d3

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../docs/research/screen-reviews/marlin/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Marlin cancel confirm ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`. Alternate states and interactions need separate evidence. ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning wraps across two lines. The disabled cancel and return captions are legible. No machine action was exercised. JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. ## Round browser consequence copy 360×360 round viewport. Complete warning and both choices fit. The heading is truncated to “Cancel…”. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The heading, full warning and both choices are visible. Cancel remains disabled in this state. No machine action was exercised. JPEG SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`.

Related proposals on resolved shared body: [cancel-confirm.md](../../shared-screens/machine-v1/common/cancel-confirm.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
