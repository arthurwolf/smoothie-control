# Job timing — screen design history

**Source:** [live-job-time.yaml](live-job-time.yaml) · ID `lathe-live-job-time` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c2b1a4da86d70d92fe359648947bbffec297aeb960736fdc4a9cfb82983b6013` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Elapsed, remaining and processed amounts for the running job.

- Route alias: `examples/shared-screens/machine-v1/information/live-job-time.yaml` · [live-job-time.md](../../shared-screens/machine-v1/information/live-job-time.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Detailed timing] Job timing

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1137/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+6/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1143).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: .yaml tool-detail.yaml tools.yaml tune.yaml turning-preflight.yaml turning.yaml work-offset.yaml workspace-guide.yaml z-offset.yaml zero-confirm.yaml zero-g59-1.yaml zero-g59-2.yaml zero-g59-3.yaml zero-work-origin.yaml examples/interface-sets/lathe/live-job-time.yaml examples/interface-sets/universal-large/live-job-time.yaml examples/interface-sets/laser/live-job-time.yaml examples/interface-sets/universal-small/live-job-time.yaml examples/interface-sets/plotter/live-job-time.yaml examples/interface-sets/prusa/live-job-time.yaml examples/interface-sets/universal/live-job-time.yaml examples/interface-sets/smoot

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

3.49-inch bar, landscape lathe/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/live-job-time.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../docs/research/screen-reviews/lathe/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

# Live job time Source is `examples/interface-sets/lathe/live-job-time.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `41a990509d7b89e17594d88df1e8a7168fe4f0a38e3388316bd3ab54302275e7`). The timing note and both Unknown values fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `5cf14e410ec7c68b6bb29d5806628aa5a2f1db5d8df3f48e2cfc5e0c62fd96dc` for lathe. The initial viewport is byte-identical to the frame documented in the [universal-small live-job-time review](../universal-small/live-job-time.md). Interaction is tracked separately. Historical desktop Lathe browser replay JPEG SHA-256 `4214403732c04b7cbee532ed44b5f55a5fd1e97dd56daad89a2908873302ae43`. Historical heading repeats. Both unknown timing readings and byte counters fit.

Related proposals on resolved shared body: [live-job-time.md](../../shared-screens/machine-v1/information/live-job-time.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
