# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `laser-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `532fdf971674dd33c75cb80296bfc94d947bf0460bb75bb3ec7ddaa7ec4b6f9f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [G59.1] G59.1
- Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup > [Set G59.1 Z origin…] Zero G59.1 > [Positions] G59.1
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.1] G59.1

Outgoing authored navigation targets (sample): `zero-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+477/−295).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 116. The 800×480 G59.1 layout emphasizes a disabled Select and a large Set G59.1 origin… link above three small dash tiles. The round screen has two readings above Z and unused space below; micro and the bar squeeze three dash cells into one row. Active system: No reading does not reveal whether G59.1 is inactive or the frame is unknown. No relationship tag is visible in the supplied state. A Positions detour from Focus must not show some other frame's coordinates or perform a selection. Proposal 1: tag · accept | n7 | Use explicit null-safe known-integral index tests. Show G59.1 inactive for a different known index, and a small neutral Active unknown tag only when it adds information beyond n6. Avoid duplicate unknown copy and never mark active from a button tap. | Prevents the current target from being mistaken for the applied frame. Proposal 2: label · revise | n14–n21 | Use one concise observation-region message, such as G59.1 inactive or Work positions unavailable, coordinating with n6/n7 to avoid repeated unknown text. Retain wrapping centered primitive text where needed. Show actual position pairs only while the validated active index is 7. | Repeating G59.1 positions require active G59.1 is long for micro and duplicates an inactive tag. label has no automatic centering or explicit wrapping prop. Proposal 3: key_value · accept | n14/n15, n17/n18, n20/n21 | When index 7 is confirmed, bind configured axis pairs directly to the existing validated work_axes text plus reported unit. Use short X/Y/Z labels with work-frame context, foreground values, explicit Stale, No reading or Unit unavailable. Hide truly unconfigured axes, not zero values. | Preserves measurement precision and distinguishes missing data from an inactive frame. Proposal 4: stack · accept | n6–n21 | Place the compact reading group after the active-system observation and before actions. Use equal-width rectangular cells, X/Y then Z on the circle if needed, and balanced vertical spacing. Keep commands separately bounded and retain fixed exits. | Makes inspection immediately useful without enlarging the navigation strip. Proposal 5: menu_link · accept | n10 | Use a normal labeled origin link with the existing icon and activate→push zero-g59-1.yaml, preserving any compact button fallback for fit. | Distinguishes navigation from the actual Select request without removing confirmation. Proposal 6: alert · revise | locked_work_offset / n8 | Show the verified current blocker separately from a generic work-coordinate delivery state unless request identity is available. Keep the full n8 gate and known-active suppression; only n8 requests set_work_offset index 7 without zero_axes. Use compact text on constrained roots and actual denial wording only for reported authorization failure. | The shown alert checks capability only and there is no demonstrated selection-specific response key. A session outcome can relate to zeroing rather than selection. Checks/uncertainties: Test known index 7, different indices 1/8, stale, missing, fractional and invalid offset. Verify mapped work_axes X/Y/Z, zero, negative, long exact values, missing readings or units and mapping removal. | Check all three entry paths: Move active cell, Inspect work systems and Focus→Z origin→Positions. n10 pushes zero-g59-1.yaml without writing; inspect return scope and prevent a Z-only detour from silently broadening a pending operation. | Check Idle, timestamp, excluded jobs, capability, pending, denied and acknowledged without active change. Confirm recovery needs fresh activation. | Compare all sizes with translations, physically focused actions and touch bounds. | No valid work coordinates or inactive-frame render is supplied. key_value's stacked layout aligns to start, so retain centered primitive pairs where required. No history or independent inactive-frame coordinate source is established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/coordinate-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
