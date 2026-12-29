# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `printer-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2088f6e6f012d58c5973692db50fa4229f70f0b9c2f4a91ed5ff5e0c4c89b233` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Route alias: `examples/shared-screens/machine-v1/common/prepare.yaml` · [prepare.md](../../shared-screens/machine-v1/common/prepare.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [All preparation] Prepare machine

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+924/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2210/−210).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−2920).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root marlin/heaters.yaml marlin/fans.yaml marlin/fan.yaml marlin/home.yaml printer/prepare.yaml printer/babystep.yaml universal/status.yaml | cut -c1-420 # nofilter

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/prepare.yaml 8 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/prepare.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/prepare.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/prepare.yaml 3 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-154a772b8b3638856dddd947
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r6-screen-154a772b8b3638856dddd947). Historic evidence; reconcile actual current revision before acting.

Preparation list hides its continuation cue: prepare.yaml → shared/machine-v1/common/prepare.yaml · synthetic-connected-idle-v1 Observed: Preparation, Reference, Move axes, Temperature and Filament are visible; a tiny clipped down cue at the very bottom suggests more content. The labels and hit targets are otherwise readable. Recommendation: Reserve a dedicated scroll affordance above the fixed footer; group navigation by prerequisite versus inspect-only actions, without inventing required steps. Component candidate: None. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../docs/research/screen-reviews/printer/prepare.md). Historic evidence; reconcile actual current revision before acting.

# Prepare Source is `examples/interface-sets/printer/prepare.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `528d53db4c9c0d128350a23b35799ceee3e580d333e4290afe94a527a9567e10`). Guided preparation and Reference axes fit. Move axes begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `2fe415575927f40951694e4a33ac98da6667e953ea06190f6d2a7067fd7cfb49`. Guided preparation, Reference axes and Move axes fit. Historical desktop Printer browser replay JPEG SHA-256 `618b2b6a6c08eafab0c206cdba83daebd3a6057505ccdcfbe21a25229952a3c2`. The guided card and all seven setup links fit.

Related proposals on resolved shared body: [prepare.md](../../shared-screens/machine-v1/common/prepare.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
