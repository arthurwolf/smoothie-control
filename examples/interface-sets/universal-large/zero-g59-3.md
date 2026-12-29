# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `universal-large-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `58f44d8513d646bfdb5e11bb556c6a1ebcdf769b355af25f39aa31bddcccb450` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `container` (27), `button` (18), `text` (18), `navigate` (14), `machine_request` (9), `set_work_offset` (9), `menu_link` (8), `divider` (4), `alert` (3), `back` (3), `icon` (3), `key_value` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Universal workspace > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.3 Z origin…] Zero G59.3
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `coordinate-g59-3.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-g59-3.md](coordinate-g59-3.md), [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1490/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+119/−63).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+326/−191).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 374. G59.3 is legible in the 800×480 title and the XY/Z commands. The active-frame pair is visually quiet apart from its accent No reading, and the gray controls have no visible blocker in this fixture. The 360 circle shows both commands but not the Positions link above the continuation cue. At 640×172 the frame and consequence fill the body, while 256×144 begins with State/File. The decimal suffix is essential target identity, not expendable text. Proposal 1: key_value · revise | n25 | Use foreground value tone, a direct validity-aware binding and the exact 1–9 conversion including 9 → G59.3. Distinguish stale, missing and differing active frame. If normal-contrast term text is required, compose a local two-text stack with explicit styles rather than relying on unsupported key_value options. Keep the fixed target prominent on every root. | The existing key_value supports a foreground value but has a fixed muted term. No documented property independently emphasizes its caption. Proposal 2: alert · accept | locked_work_offset | Add non-dismissable local variants for missing status, Alarm, job blocking, non-Idle, unavailable capability and Z scope requiring active G59.3. Include durable work-coordinate delivery feedback separate from readiness, preserving pending, not sent, uncertain and accepted without asserting verified zero. | Gives the operator an actionable reason instead of silent gray controls. Proposal 3: empty_state · accept | n28 | When the final XY/Z/XZ visibility predicates are all false, show a compact explanation specific to G59.3 and the unavailable axis group; keep Positions and exits available. Do not turn an empty action region into automatic navigation. | Identifies the missing function even on a machine with no matching axes. Proposal 4: scroll_area · accept | n29 | Place the confirmation controls before secondary workspace facts in cramped layouts and provide a single labeled continuous viewport with visible overflow. Keep Positions secondary, leave exits fixed and give disabled commands a readable border. Fit full G59.3 labels rather than shortening the frame identity. | Improves access to the last inspection action without obscuring the affected frame. Checks/uncertainties: Compare all and laser-focus z scopes, matching active 9, adjacent 8, ordinary G59, fractional, stale and unknown frames. Scope z must require known 9 and never expose XY or XZ. | Exercise no configured axes, partial mappings, normal mapped XY, independent Z, pure-lathe XZ and mixed-role configurations. Capture only the reviewed set_work_offset index 9 and exact axis array from an authorized simulated activation. | Check all seven excluded job states, timestamp and Idle gates, capability false/unknown, host denial, pending inhibition and uncertainty. Distinguish accepted from observed zero, and do not automatically replay on recovery. | Check the coordinate-g59-3.yaml push, safe focus on return, full translated frame captions and manual scrolling to Positions by touch and every available physical input. Audit Universal Large boundaries before compact production changes. | Only the idle simulated all-scope view is supplied. Inactive-frame controller semantics, readiness beyond shown guards and per-request correlation remain unresolved; presence of Positions alone is never grounds to skip a confirmation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/zero-g59-3.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/zero-g59-3.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/zero-g59-3.yaml 10 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/zero-g59-3.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-38
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-38). Historic evidence; reconcile actual current revision before acting.

Zero G59.3: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #zero-g59-3-10-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-3-10-1). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Zeroing G59.3 changes the selected axes without selecting that coordinate system. Compact the reported active system into a centered horizontal readout so the operator can distinguish the displayed G54 from the G59.3 target. Tighten oversized gaps on standard and wide panels, and on the landscape bar where the readout currently disappears below the fold. Preserve equal axis controls, the consequence warning, disabled states, scrolling, Back and Stop. Give the narrow portrait bar taller axis tiles to use its conspicuous empty space, while retaining the stacked readout for its limited width. Leave the well-balanced round and Universal Small square layouts alone. The narrow portrait observation label remains truncated and its title lacks a symbol, which presentation edits cannot reliably repair. The shortest display still needs scrolling. Verify horizontal readouts with longer reported values, unpictured short-panel variants and the unpictured Universal Large fallback. Check observation refresh, combined-axis support and rail consistency with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No changed render or additional state was supplied for verification.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Zero G59.3: Job progress stays visible in the workspace while this page is open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
