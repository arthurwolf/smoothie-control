# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `prusa-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d9646cce8506af616106479e827afee6f94a6c3001e0a878b9ff9f0c085afc8a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [G59.3] G59.3
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.3] G59.3

Outgoing authored navigation targets (sample): `zero-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-3.md](zero-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+96/−71).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+482/−300).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 258. Unlike the preceding Prusa coordinate views, the G59.3 tiles already center their captions and readings. Preserve that feature. At 800×480 they follow two dominant actions, at 360 round X/Y then Z leave room below, and at 256×144 and 640×172 all three cells fit only with very short content. Every example has No reading and dashes, not a verified active G59.3. The origin link must not be confused with selecting the frame. Proposal 1: label · revise | n15 | Retain centered primitive text for n15/n18/n21 with a measured metric or smaller safe role. Use one Work · G59.3 heading and axis letters. Preserve exact mapped work_axes text and reported units under the active-known-9 guard. Display local stale/missing/unit states only for configured axes and one frame-level fallback otherwise. | A label's inner primitive grows across its row and does not inherit centered text alignment from the parent. Metric size also risks hiding signed values on micro. Proposal 2: stack · accept | X position | Move the grouped observations above Select and Set origin, stretching equal peers on rectangles and retaining the centered X/Y then Z composition on round. Use spare circular height for legibility and give disabled Select a visible edge. | Makes inspection first while retaining complete command labels. Proposal 3: tag · revise | n7 | Inspect the selected root and null-safe condition. Use a short outlined G59.3 inactive tag only for another valid integer frame, with n6 reporting stale or No reading by itself. Collapse hidden space; integrate into compact text if necessary. | An additional unknown tag duplicates n6, and the current tag is not visible in the supplied unknown frame. Proposal 4: alert · accept | locked_work_offset | Bind persistent local warning variants to verified command blockers and supported delivery results. Keep already-active distinct, avoid inventing a permission denial from missing work_offset, and preserve n10 even when selection is locked. | Makes the operator's next step clear without changing command eligibility. Proposal 5: scroll_area · accept | Select G59.3 | Use one continuous labeled body viewport for excess content with stable external Back/Home/Stop… positions. | Long reasons remain readable without clipping axis values. Checks/uncertainties: Exercise 8, 9, invalid 10, fractional and missing frames; verify active transitions immediately suppress other-frame coordinates. Test true zero, large signed values, XZ-only, remapped and missing-unit observations. | Keep all seven job exclusions, Idle, timestamp, work_offset capability, host permission, pending and active-9 suppression. Verify a single set_work_offset index 9 without zero_axes, no inferred success and no replay. | Check the separate zero-g59-3.yaml push and return from inspection, direct selection and Positions. Validate focus order, button separation, physical scrolling and resize via touch, wheel, encoder, arrows, joystick and two buttons. | Compare centered digits, chord bounds, translated fallback widths and themed disabled outlines on the four sizes. | Populated values and action outcomes are unseen. The supplied registry does not establish dynamic accessible-value announcements or target-specific delivery correlation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/coordinate-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
