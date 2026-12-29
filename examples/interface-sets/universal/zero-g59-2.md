# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `universal-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5b91edcdbbf47909e5d81e8463b70b52827758fa9c34d685f6c48d36bbf8f483` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.2 Z origin…] Zero G59.2
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `coordinate-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md), [laser-focus.md](laser-focus.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+594/−428).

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

Catalogue case 514. The 800×480 simulation shows a fixed G59.2 consequence, a small accent Active system value of No reading, two disabled commands and an oversized Positions strip. The 360 circle keeps all three actions visible, whereas 256×144 and 640×172 have a partial lower Z row and no initial Positions link. That may be legitimate overflow, but the tall bar context is avoidable. G59.2 is always command index 8, not the current-frame binding. A single Z choice reached from Focus is still a consequential confirmation, never a safe destination to auto-activate. Proposal 1: alert · revise | locked_work_offset / locked-work-offset | Use a nonclosable small warning for the first verified blocker, distinguishing missing status, capability not reported or unavailable, non-Idle/excluded job, missing configured axis, pending and only for scope:z unknown active frame or confirmed non-8 frame. Preserve all current enable/visibility expressions, and only show rejected/uncertain outcomes from a verified matching request. Do not infer rejection or completed zero from frame selection. | The provided delivery binding proves a pending lock only. No request-specific denial field is shown, and the common capability predicate can include an unresolved capability. Proposal 2: key_value · accept | n9 / n8 | Use one Active system pair with foreground emphasis and a validated work_offset binding, inline on 800 and 640 and where possible on 144p. Display Stale distinctly; retain No reading for invalid/nonintegral indices. Keep the G59.2 target in the consequence and button names. | Makes comparison with the fixed target faster than the tiny accent metadata and frees height on the bar. Proposal 3: stack · accept | origin_context / zero_choices / Positions | Use a tight row for the consequence and current-frame pair where measured to fit. Give zero choices equal growth and visible separation; on the short bar test an XY/Z row rather than two strips. On the circle keep full-width choices in the safe chord. Make Positions a smaller navigation row on 800 without moving the exits. | Makes both zero actions more prominent than the helper and reduces avoidable scrolling. Proposal 4: scroll_area · accept | n10 / n11 / n12 / n13 | Place overflowing choices and the coordinate-g59-2.yaml link in a single vertically scrolling viewport. Keep the title, visible prerequisite and fixed exits clear; use complete-target focus reveal and a trailing overflow cue. | Restores access to the clipped Z and Positions tasks without shrinking hit targets. Checks/uncertainties: Exercise known 1–9 inclusive, particularly G59.1, G59.2 and G59.3, invalid 0/10, fractional, absent and stale. Confirm the inline pair uses foreground value and actual verified mapping. | Compare scope:all and scope:z from their actual callers. Confirm no XY or XZ in Z scope and no new active-8 guard for all scope. Test pure lathe, mixed lathe, XY-only, Z-only and missing mappings. | Check simulated request index:8, configured zero_axes and exact command count; preserve Idle, timestamp, capability, running/starting/requested/paused/suspended/cancelling exclusions, host authorization and pending guards. | At both short sizes, exercise continuous reading and focus reveal by touch, wheel, keyboard, joystick, buttons and encoder. Positions must push coordinate-g59-2.yaml without a request. Preserve Back, Stop, scope and scroll through resize and recovery. | No interactive focus evidence, confirmed reason for the pictured disabled state, or host correlation of coordinate-delivery events is available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/zero-g59-2.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/zero-g59-2.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #zero-g59-2-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-2-0-6). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Reported active system Zeroing changes G59.2 without selecting it. The most useful comparison is between that destination and the reported active system, shown as G54 in the supplied fixture. Compact the readout into one centered horizontal strip and recover space from oversized gaps on square, wide and short landscape layouts. Preserve equal axis buttons, the consequence warning, disabled states, scrolling and fixed Back and Stop controls. On narrow portrait displays, retain the stacked readout and give the action group more of the unused vertical space. Leave the well-fitting round and Universal Small square layouts alone. The 144p layout retains scrolling because shrinking its already small actions would compromise usability. The unpictured short-panel variants receive the same compact readout, while the unpictured Universal Large fallback retains a stacked readout because its fixed sidebar leaves uncertain width. Verify actual readout fit, long observation labels, focus reveal, enabled and unavailable states, observation refresh and combined-axis capabilities. Universal Large needs a separate size-policy review against the requested threshold above 800 × 600, and companion frames are needed to judge rail movement. No behavior or data changes.

### Historical comparison or proposal — astra-screen-design.html #zero-g59-2-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-2-0-0). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Reported active system, G54 Zeroing changes G59.2 without selecting it. The most useful comparison is between that destination and the reported active system, shown as G54 in the supplied fixture. Compact the readout into one centered horizontal strip and recover space from oversized gaps on square, wide and short landscape layouts. Preserve equal axis buttons, the consequence warning, disabled states, scrolling and fixed Back and Stop controls. On narrow portrait displays, retain the stacked readout and give the action group more of the unused vertical space. Leave the well-fitting round and Universal Small square layouts alone. The 144p layout retains scrolling because shrinking its already small actions would compromise usability. The unpictured short-panel variants receive the same compact readout, while the unpictured Universal Large fallback retains a stacked readout because its fixed sidebar leaves uncertain width. Verify actual readout fit, long observation labels, focus reveal, enabled and unavailable states, observation refresh and combined-axis capabilities. Universal Large needs a separate size-policy review against the requested threshold above 800 × 600, and companion frames are needed to judge rail movement. No behavior or data changes.

### Historical comparison or proposal — astra-screen-design.html #zero-g59-2-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-2-0-2). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Reported active system, G54 Zeroing changes G59.2 without selecting it. The most useful comparison is between that destination and the reported active system, shown as G54 in the supplied fixture. Compact the readout into one centered horizontal strip and recover space from oversized gaps on square, wide and short landscape layouts. Preserve equal axis buttons, the consequence warning, disabled states, scrolling and fixed Back and Stop controls. On narrow portrait displays, retain the stacked readout and give the action group more of the unused vertical space. Leave the well-fitting round and Universal Small square layouts alone. The 144p layout retains scrolling because shrinking its already small actions would compromise usability. The unpictured short-panel variants receive the same compact readout, while the unpictured Universal Large fallback retains a stacked readout because its fixed sidebar leaves uncertain width. Verify actual readout fit, long observation labels, focus reveal, enabled and unavailable states, observation refresh and combined-axis capabilities. Universal Large needs a separate size-policy review against the requested threshold above 800 × 600, and companion frames are needed to judge rail movement. No behavior or data changes.

### Historical comparison or proposal — screen-layout-trials.html #saved15
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved15). Historic evidence; reconcile actual current revision before acting.

Zero a named frame: The consequence was small and muted. Use foreground body text so the operator can read which frame changes before choosing axes.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
