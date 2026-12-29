# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `lathe-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cd517833cc7626217085ee5fb646db1f563fad0e437bbebd7276cab2653d312d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

Outgoing authored navigation targets (sample): `coordinate-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-3.md](coordinate-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2580/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+558/−424).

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

Catalogue case 177. The displayed target G59.3 is clear on all four panels. The consequence is legible at 800×480, but the actual-frame label is small and the Positions helper is an oversized full-width action. At 360 all four actions fit with a muted two-line consequence. At 256×144 and 640×172 the stacked Active system tile consumes height needed for the Z and XZ decisions. The third alternative may be reached through legitimate continuous scrolling, not necessarily an unreachable clipped button. Index 9 must not be confused with the G59 base index 6. Proposal 1: key_value · revise | n9 Active system | Use the compact inline key_value with tone foreground on short rectangles where measured. On 800 retain the pair if its caption is readable; otherwise use a bounded row of primitive foreground text beside the consequence. Preserve checked integral 1–9 conversion, distinguish stale from unknown, and keep G59.3 as the intended target regardless of current frame. | key_value.tone can strengthen the value, not the caption, which expands to muted caption text. A per-instance label-contrast prop does not exist. Proposal 2: alert · accept | locked_work_offset, locked-work-offset | Use a single nonclosable warning for the actual blocking prerequisite, including missing status, alarm, excluded job, non-Idle, unsupported capability or mapped-ID failure. For scope z identify the need for active G59.3; keep scope all behavior unchanged. Use a small titleless warning when height is constrained. | Gives meaning to the disabled surfaces instead of making the operator guess from No reading. Proposal 3: stack · accept | origin_context, zero_choices, n13 Positions | Retain separated equal-growth controls on 800; where measured, apply the same row layout with shortened but explicit Zero G59.3 XY/Z/XZ captions on 640, full scope in accessible names. Keep a readable single column in narrower variants. Give the verification link a smaller content-sized centered row and keep its exact coordinate-g59-3.yaml push. | Improves XZ discoverability and distinguishes navigation from a coordinate-changing request while retaining all legal choices. Proposal 4: label · revise | n10–n12 delivery feedback | Keep delivery visible using measured body labels or wrapping text, with separate pending/accepted/not sent/unconfirmed wording. Only match to G59.3 with verified operation, index 9, axis-set and controller context; otherwise state generic coordinate delivery. Positions remains navigation, not proof the new origin was applied. | A single label has no explicit wrap or line-limit props, and the supplied shared session field cannot identify a G59.3 zeroing result independently of another operation. Proposal 5: scroll_area · accept | zero_choices | Place commands and Positions in one vertical viewport when they cannot fit under the target context. Keep the exit rail/footer fixed and reveal focused actions completely, including the last command, with safe round inset. | Handles micro overflow without reducing hit sizes or hiding commands in pages. Proposal 6: empty_state · accept | zero_choices | For zero final visible commands, use a small centered No eligible axes for G59.3 state in the action area only. Keep Positions and Back available and retain the separate waiting/error reason. | Explains a missing Z or unsupported profile without suggesting an operation completed. Checks/uncertainties: Exercise known active 1, 6, 7, 8, 9, fractional, stale and null reports. Scope z allows only Z with known active 9; scope all retains authorized inactive-frame behavior. | Compare pure X/Z, eligible XY and missing-axis profiles. Check exact index 9 and mapped XY, Z or XZ arrays in nonactuating traces; no generic zero-all or automatic single-choice activation. | Check every Idle, timestamp, job, mapping, capability and pending predicate, host refusal, changed context and alarm after acknowledgment. Verify Stop remains available. | Measure compact command abbreviations with full accessible scope, round chords, contrast, touch separation, physical traversal to Positions and restoration after coordinate-g59-3.yaml. | No populated active-frame or enabled confirmation views are supplied. The actual correlation and conditional compact-container behavior remain unresolved.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/zero-g59-3.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/zero-g59-3.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/zero-g59-3.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/zero-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
